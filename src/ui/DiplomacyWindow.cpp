// library includes
#include <algorithm>

// project includes
#include "ui/DiplomacyWindow.hpp"

namespace gm
{
    namespace
    {

        constexpr double kMaximumPeaceCredits = 10000.0;
        constexpr double kPeaceCreditStep     = 100.0;

    } // namespace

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

    double steppedPeaceCredits( double credits, int direction )
    {
        return std::clamp( credits + direction * kPeaceCreditStep, -kMaximumPeaceCredits, kMaximumPeaceCredits );
    }

} // namespace gm
