// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "core/Trade.hpp"
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/ViewLimits.hpp"

namespace gm
{
    namespace
    {

        using diplomacy::Standing;

        constexpr double kInfoSeconds = 8.0;
        // Computer players end and renew their purchases with almost every construction.
        constexpr double kBuyerMemorySeconds = 300.0;
        // Credits that hover around zero must not cause one message after the other.
        constexpr double kShortageMemorySeconds = 20.0;

        std::string wholeCredits( double credits )
        {
            return std::to_string( std::lround( credits ) ) + " Cr";
        }

    } // namespace

    void NoticeLog::add( NoticeType type, const NoticeSubject& subject, const std::string& text )
    {
        // Older news about the same is outdated.
        std::erase_if( mNotices, [ &subject ]( const Notice& notice ) { return notice.mSubject == subject; } );
        // There may not be room for all, so the pressing ones come first.
        const auto position = std::upper_bound( mNotices.begin(), mNotices.end(), type,
                                                []( NoticeType added, const Notice& notice ) { return added < notice.mType; } );
        mNotices.insert( position, { type, subject, text, mNextId, kInfoSeconds } );
        ++mNextId;
    }

    void NoticeLog::catchUp( const WorldState& world, std::uint32_t factionId )
    {
        update( world, factionId, 0.0 );
        mNotices.clear();
    }

    void NoticeLog::dismiss( std::uint32_t noticeId )
    {
        std::erase_if( mNotices, [ noticeId ]( const Notice& notice ) { return notice.mId == noticeId; } );
    }

    void NoticeLog::report( NoticeType type, const NoticeSubject& subject, const std::string& text, double memorySeconds, double price )
    {
        const auto [ condition, isNew ] = mConditions.try_emplace( subject );
        if( isNew || condition->second.mPrice != price )
            add( type, subject, text );
        condition->second = { price, memorySeconds, true };
    }

    void NoticeLog::update( const WorldState& world, std::uint32_t factionId, double deltaSeconds )
    {
        for( Notice& notice : mNotices )
        {
            if( notice.mType == NoticeType::Info )
                notice.mSecondsLeft -= deltaSeconds;
        }
        std::erase_if( mNotices, []( const Notice& notice ) { return notice.mSecondsLeft <= 0.0; } );
        updateDiplomacy( world, factionId );
        updateTrade( world, factionId, deltaSeconds );
        updateView( world, factionId );
    }

    void NoticeLog::updateDiplomacy( const WorldState& world, std::uint32_t factionId )
    {
        for( const DiplomacyRow& row : diplomacyRows( world, factionId ) )
        {
            const std::uint32_t otherId = row.mFactionId;
            const auto          known   = mStandings.find( otherId );
            const Standing      before  = known == mStandings.end() ? Standing::NoContact : known->second;
            const NoticeSubject subject{ NoticeTopic::Diplomacy, otherId };
            const std::uint32_t refusals = row.mRefusal ? row.mRefusal->mCount : 0;
            const bool          declines = refusals > mRefusals[ otherId ];
            mRefusals[ otherId ]         = refusals;
            if( declines )
            {
                const std::optional<double>& price = row.mRefusal->mPrice;
                add( NoticeType::Important, subject, "Declines peace" + ( price ? ": " + peacePriceText( *price ) : "" ) );
            }
            if( before == row.mStanding )
                continue;
            mStandings[ otherId ] = row.mStanding;
            switch( row.mStanding )
            {
                case Standing::NoContact:
                case Standing::Unsettled: break;
                case Standing::WarDeclared:
                    if( diplomacy::attitude( world, otherId, factionId ) == Attitude::Hostile )
                        add( NoticeType::Urgent, subject, "Has declared war on you" );
                    else
                        add( NoticeType::Info, subject, "You have declared war" );
                    break;
                case Standing::War: add( NoticeType::Urgent, subject, "You are at war" ); break;
                case Standing::Neutral:
                    add( NoticeType::Info, subject, before == Standing::War ? "Peace" : "Neutral to each other" );
                    break;
                case Standing::Friendly: add( NoticeType::Info, subject, "You are friends now" ); break;
            }
        }
    }

    void NoticeLog::updateTrade( const WorldState& world, std::uint32_t factionId, double deltaSeconds )
    {
        for( auto& [ subject, condition ] : mConditions )
            condition.mHolds = false;

        bool       lacksCredits = false;
        const auto check        = [ & ]( const auto& routes, const std::vector<trade::RouteState>& states, NoticeTopic saleTopic,
                                  const std::string& goods, const auto& sellingPlanetId ) {
            for( std::size_t i = 0; i < states.size(); ++i )
            {
                const auto& route = routes[ i ];
                if( !trade::isValid( world, route ) )
                    continue;
                if( route.mSellerFactionId == factionId )
                    report( NoticeType::Info, { saleTopic, route.mBuyerFactionId }, "Buys " + goods + " from you", kBuyerMemorySeconds );
                if( route.mBuyerFactionId != factionId )
                    continue;
                lacksCredits       = lacksCredits || states[ i ].mLimit == trade::RouteLimit::Credits;
                const double price = trade::askingPrice( world, route );
                if( price > route.mAcceptedPrice )
                    report( NoticeType::Important, { NoticeTopic::Purchase, route.mSellerFactionId, sellingPlanetId( route ) },
                                   "Paused: " + goods + " now " + wholeCredits( price ), 0.0, price );
            }
        };
        check( world.mTradeRoutes, trade::routeStates( world ), NoticeTopic::IndustrySale, "industry",
               []( const TradeRoute& route ) { return route.mSellerPlanetId; } );
        check( world.mResearchRoutes, trade::researchRouteStates( world ), NoticeTopic::ResearchSale, "research",
               []( const ResearchRoute& ) { return std::uint32_t{ 0 }; } );
        if( lacksCredits )
            report( NoticeType::Important, { NoticeTopic::Purchase }, "Too few credits for purchases", kShortageMemorySeconds );

        for( auto it = mConditions.begin(); it != mConditions.end(); )
        {
            Condition& condition = it->second;
            condition.mSecondsLeft -= condition.mHolds ? 0.0 : deltaSeconds;
            if( condition.mHolds || condition.mSecondsLeft > 0.0 )
            {
                ++it;
                continue;
            }
            std::erase_if(
            mNotices, [ &it ]( const Notice& notice ) { return notice.mType == NoticeType::Important && notice.mSubject == it->first; } );
            it = mConditions.erase( it );
        }
    }

    void NoticeLog::updateView( const WorldState& world, std::uint32_t factionId )
    {
        const int level = farthestZoomLevel( world, factionId );
        // Stays until it is clicked, because nothing else points out the new view.
        if( level < mFarthestZoomLevel )
            add( NoticeType::Important, { NoticeTopic::View }, level == 0 ? "Galaxy view open: zoom out" : "Starport ready: zoom out" );
        mFarthestZoomLevel = level;
    }

    std::vector<Notice> openDecisions( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<Notice> notices;
        for( const DiplomacyRow& row : diplomacyRows( world, factionId ) )
        {
            const NoticeSubject subject{ NoticeTopic::Diplomacy, row.mFactionId };
            if( row.mStanding == Standing::Unsettled && !diplomacy::attitude( world, factionId, row.mFactionId ) )
                notices.push_back( { NoticeType::FirstContact, subject, "First contact" } );
            if( !row.mOffersPeace )
                continue;
            const double credits = diplomacy::findRelation( world, factionId, row.mFactionId )->mPeaceOffer->mCredits;
            std::string  text    = "Offers peace";
            if( credits != 0.0 )
                text += ( credits > 0.0 ? ", pays " : ", wants " ) + wholeCredits( std::abs( credits ) );
            notices.push_back( { NoticeType::PeaceOffer, subject, text } );
        }
        return notices;
    }

} // namespace gm
