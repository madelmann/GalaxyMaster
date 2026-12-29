// library includes
#include <algorithm>
#include <cmath>
#include <optional>

// project includes
#include "ui/DiplomacyWindow.hpp"

namespace gm
{
    namespace
    {

        using diplomacy::Standing;

        constexpr double kInfoSeconds         = 8.0;
        constexpr double kMaximumPeaceCredits = 10000.0;
        constexpr double kPeaceCreditStep     = 100.0;

    } // namespace

    void NoticeLog::add( NoticeType type, std::uint32_t factionId, const std::string& text )
    {
        // Older news about the same faction is outdated.
        std::erase_if( mNotices, [ factionId ]( const Notice& notice ) { return notice.mFactionId == factionId; } );
        mNotices.push_back( { type, factionId, text, mNextId, kInfoSeconds } );
        ++mNextId;
    }

    void NoticeLog::catchUp( const WorldState& world, std::uint32_t factionId )
    {
        for( const DiplomacyRow& row : diplomacyRows( world, factionId ) )
            mStandings[ row.mFactionId ] = row.mStanding;
    }

    void NoticeLog::dismiss( std::uint32_t noticeId )
    {
        std::erase_if( mNotices, [ noticeId ]( const Notice& notice ) { return notice.mId == noticeId; } );
    }

    void NoticeLog::update( const WorldState& world, std::uint32_t factionId, double deltaSeconds )
    {
        for( Notice& notice : mNotices )
        {
            if( notice.mType == NoticeType::Info )
                notice.mSecondsLeft -= deltaSeconds;
        }
        std::erase_if( mNotices, []( const Notice& notice ) { return notice.mSecondsLeft <= 0.0; } );

        for( const DiplomacyRow& row : diplomacyRows( world, factionId ) )
        {
            const std::uint32_t otherId = row.mFactionId;
            const auto          known   = mStandings.find( otherId );
            const Standing      before  = known == mStandings.end() ? Standing::NoContact : known->second;
            if( before == row.mStanding )
                continue;
            mStandings[ otherId ] = row.mStanding;
            switch( row.mStanding )
            {
                case Standing::NoContact:
                case Standing::Unsettled: break;
                case Standing::WarDeclared:
                    if( diplomacy::attitude( world, otherId, factionId ) == Attitude::Hostile )
                        add( NoticeType::Urgent, otherId, "Has declared war on you" );
                    else
                        add( NoticeType::Info, otherId, "You have declared war" );
                    break;
                case Standing::War: add( NoticeType::Urgent, otherId, "You are at war" ); break;
                case Standing::Neutral:
                    add( NoticeType::Info, otherId, before == Standing::War ? "Peace" : "Neutral to each other" );
                    break;
                case Standing::Friendly: add( NoticeType::Info, otherId, "You are friends now" ); break;
            }
        }
    }

    std::vector<DiplomacyRow> diplomacyRows( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<DiplomacyRow> rows;
        for( const Relation& relation : world.mRelations )
        {
            const auto& [ first, second ] = relation.mFactionIds;
            if( first != factionId && second != factionId )
                continue;
            const std::uint32_t otherId = first == factionId ? second : first;
            rows.push_back( { otherId, diplomacy::standing( world, factionId, otherId ),
                              relation.mPeaceOffer && relation.mPeaceOffer->mFactionId == otherId } );
        }
        std::sort( rows.begin(), rows.end(), []( const DiplomacyRow& a, const DiplomacyRow& b ) { return a.mFactionId < b.mFactionId; } );
        return rows;
    }

    std::string factionLabel( const Faction& faction )
    {
        return faction.mIsNeutral ? faction.mName + ", planet " + std::to_string( faction.mHomeworldId ) : faction.mName;
    }

    std::vector<Notice> openDecisions( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<Notice> notices;
        for( const DiplomacyRow& row : diplomacyRows( world, factionId ) )
        {
            if( row.mStanding == Standing::Unsettled && !diplomacy::attitude( world, factionId, row.mFactionId ) )
                notices.push_back( { NoticeType::FirstContact, row.mFactionId, "First contact" } );
            if( !row.mOffersPeace )
                continue;
            const double credits = diplomacy::findRelation( world, factionId, row.mFactionId )->mPeaceOffer->mCredits;
            std::string  text    = "Offers peace";
            if( credits != 0.0 )
                text += ( credits > 0.0 ? ", pays " : ", wants " ) + std::to_string( std::lround( std::abs( credits ) ) ) + " Cr";
            notices.push_back( { NoticeType::PeaceOffer, row.mFactionId, text } );
        }
        return notices;
    }

    double steppedPeaceCredits( double credits, int direction )
    {
        return std::clamp( credits + direction * kPeaceCreditStep, -kMaximumPeaceCredits, kMaximumPeaceCredits );
    }

} // namespace gm
