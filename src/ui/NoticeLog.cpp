// library includes
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

// project includes
#include "core/Trade.hpp"
#include "core/WorldRules.hpp"
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/ViewLimits.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        using diplomacy::Standing;

        constexpr double kPassingSeconds = 8.0;
        // Computer players end and renew their purchases with almost every construction.
        constexpr double kBuyerMemorySeconds = 300.0;
        // A fleet at the edge of the sight and a long attack on a planet are reported once.
        constexpr double kFightMemorySeconds = 30.0;
        // Credits that hover around zero must not cause one message after the other.
        constexpr double kShortageMemorySeconds = 20.0;

        // An enemy warship within the sight of the faction's planets.
        struct SeenEnemy
        {
            NoticeSubject mSubject; // With the closest of these planets.
            Vec2          mPosition;
            double        mDistance{ 0.0 }; // From the rim of that planet.
        };

        std::vector<SeenEnemy> seenEnemies( const WorldState& world, std::uint32_t factionId )
        {
            std::vector<SeenEnemy> enemies;
            const Faction*         faction = world.findFaction( factionId );
            if( !faction )
                return enemies;
            for( const auto& [ shipId, ship ] : world.mShips )
            {
                (void)shipId;
                // Others cannot do any harm.
                const ShipDefinition* definition = shipDefinition( ship.mType );
                if( !definition || !definition->isArmed() )
                    continue;
                const Standing standing = diplomacy::standing( world, factionId, ship.mFactionId );
                if( ship.mFactionId == factionId || ( standing != Standing::War && standing != Standing::WarDeclared ) )
                    continue;
                std::optional<SeenEnemy> seen;
                for( const Planet& planet : world.mGalaxy.planets() )
                {
                    const double distance = std::hypot( ship.mPosition.mX - planet.mPosition.mX, ship.mPosition.mY - planet.mPosition.mY );
                    if( planet.mOwnerFactionId != factionId || distance > planetSight( *faction, planet )
                        || ( seen && seen->mDistance <= distance - planet.mRadius ) )
                        continue;
                    seen = { { NoticeTopic::Warships, ship.mFactionId, planet.mId }, ship.mPosition, distance - planet.mRadius };
                }
                if( seen )
                    enemies.push_back( *seen );
            }
            return enemies;
        }

        std::string wholeCredits( double credits )
        {
            return std::to_string( std::lround( credits ) ) + " Cr";
        }

    } // namespace

    bool isAboutTrade( NoticeTopic topic )
    {
        return topic == NoticeTopic::Purchase || topic == NoticeTopic::IndustrySale || topic == NoticeTopic::ResearchSale;
    }

    void NoticeLog::add( NoticeType type, const NoticeSubject& subject, const std::string& text, const std::optional<Vec2>& position )
    {
        // Older news about the same is outdated.
        std::erase_if( mNotices, [ &subject ]( const Notice& notice ) { return notice.mSubject == subject; } );
        // There may not be room for all, so the pressing ones come first.
        const auto place = std::upper_bound( mNotices.begin(), mNotices.end(), type,
                                             []( NoticeType added, const Notice& notice ) { return added < notice.mType; } );
        mNotices.insert( place, { type, subject, text, mNextId, kPassingSeconds, position } );
        ++mNextId;
    }

    void NoticeLog::askToLoad( const std::string& key )
    {
        add( NoticeType::Alert, { NoticeTopic::Loading }, "Press " + key + " again to load" );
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

    void NoticeLog::forgetConditions( double deltaSeconds )
    {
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

    bool NoticeLog::isAskingToLoad() const
    {
        return std::any_of( mNotices.begin(), mNotices.end(), []( const Notice& notice ) {
            return notice.mSubject.mTopic == NoticeTopic::Loading && notice.mType == NoticeType::Alert;
        } );
    }

    void NoticeLog::report( NoticeType type, const NoticeSubject& subject, const std::string& text, double memorySeconds, double price,
                            const std::optional<Vec2>& position )
    {
        const auto [ condition, isNew ] = mConditions.try_emplace( subject );
        if( isNew || condition->second.mPrice != price )
            add( type, subject, text, position );
        condition->second = { price, memorySeconds, true };
    }

    void NoticeLog::reportLoading( const std::string& error )
    {
        add( error.empty() ? NoticeType::Info : NoticeType::Important, { NoticeTopic::Loading },
             error.empty() ? "Quicksave loaded" : error );
    }

    void NoticeLog::reportLosses( const std::vector<Destruction>& destructions, std::uint32_t factionId )
    {
        for( const Destruction& destruction : destructions )
        {
            const BuildingDefinition* definition = destruction.mBuildingType ? buildingDefinition( *destruction.mBuildingType ) : nullptr;
            if( !definition || destruction.mFactionId != factionId )
                continue;
            const NoticeSubject subject{ NoticeTopic::BuildingLoss, 0, destruction.mPlanetId };
            const bool          isShown = std::any_of( mNotices.begin(), mNotices.end(),
                                                       [ &subject ]( const Notice& notice ) { return notice.mSubject == subject; } );
            int&                losses  = mLosses[ destruction.mPlanetId ];
            losses                      = isShown ? losses + 1 : 1;
            add( NoticeType::Alert, subject,
                 losses == 1 ? definition->mName + " destroyed" : std::to_string( losses ) + " buildings destroyed", destruction.mPosition );
        }
    }

    void NoticeLog::reportSaving( const std::string& error )
    {
        add( error.empty() ? NoticeType::Info : NoticeType::Important, { NoticeTopic::Saving }, error.empty() ? "Match saved" : error );
    }

    void NoticeLog::update( const WorldState& world, std::uint32_t factionId, double deltaSeconds )
    {
        for( Notice& notice : mNotices )
        {
            if( notice.mType == NoticeType::Alert || notice.mType == NoticeType::Info )
                notice.mSecondsLeft -= deltaSeconds;
        }
        std::erase_if( mNotices, []( const Notice& notice ) { return notice.mSecondsLeft <= 0.0; } );
        for( auto& [ subject, condition ] : mConditions )
            condition.mHolds = false;
        updateBuildings( world, factionId );
        updateDiplomacy( world, factionId );
        updateShips( world, factionId );
        updateTrade( world, factionId );
        updateView( world, factionId );
        forgetConditions( deltaSeconds );
    }

    void NoticeLog::updateBuildings( const WorldState& world, std::uint32_t factionId )
    {
        std::map<std::uint32_t, double> damages;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto buildingsIt = world.mBuildings.find( planet.mId );
            if( planet.mOwnerFactionId != factionId || buildingsIt == world.mBuildings.end() )
                continue;
            for( const BuildingInstance& building : buildingsIt->second )
            {
                damages[ building.mId ] = building.mDamage;
                const auto known        = mDamages.find( building.mId );
                if( known == mDamages.end() || building.mDamage <= known->second )
                    continue;
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                report( NoticeType::Alert, { NoticeTopic::BuildingAttack, 0, planet.mId },
                        ( definition ? definition->mName : "Building" ) + " under attack", kFightMemorySeconds, 0.0,
                        WorldRules::buildingPosition( world, planet, building ) );
            }
        }
        mDamages = std::move( damages );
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

    void NoticeLog::updateShips( const WorldState& world, std::uint32_t factionId )
    {
        for( const SeenEnemy& enemy : seenEnemies( world, factionId ) )
        {
            report( NoticeType::Alert, enemy.mSubject, "Enemy warships in sight", kFightMemorySeconds );
        }
    }

    void NoticeLog::updateTrade( const WorldState& world, std::uint32_t factionId )
    {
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
    }

    void NoticeLog::updateView( const WorldState& world, std::uint32_t factionId )
    {
        const int level = farthestZoomLevel( world, factionId );
        // Stays until it is clicked, because nothing else points out the new view.
        if( level < mFarthestZoomLevel )
            add( NoticeType::Important, { NoticeTopic::View }, level == 0 ? "Galaxy view open: zoom out" : "Starport ready: zoom out" );
        mFarthestZoomLevel = level;
    }

    std::optional<Vec2> noticePosition( const WorldState& world, std::uint32_t factionId, const Notice& notice )
    {
        const NoticeSubject& subject = notice.mSubject;
        if( subject.mTopic != NoticeTopic::Warships )
            return notice.mPosition;
        std::vector<SeenEnemy> enemies = seenEnemies( world, factionId );
        std::erase_if( enemies, [ &subject ]( const SeenEnemy& enemy ) { return enemy.mSubject != subject; } );
        const auto closest = std::min_element( enemies.begin(), enemies.end(),
                                               []( const SeenEnemy& a, const SeenEnemy& b ) { return a.mDistance < b.mDistance; } );
        if( closest != enemies.end() )
            return closest->mPosition;
        const Planet* planet = world.findPlanet( subject.mPlanetId );
        return planet ? std::optional( planet->mPosition ) : std::nullopt;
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

    bool seesEnemyWarships( const WorldState& world, std::uint32_t factionId )
    {
        return !seenEnemies( world, factionId ).empty();
    }

} // namespace gm
