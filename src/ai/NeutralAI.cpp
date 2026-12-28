// library includes
#include <optional>

// project includes
#include "ai/NeutralAI.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    const std::array<BuildingType, 8> NeutralAI::kBuildingPlan{ {
    BuildingType::DrillingTower,
    BuildingType::Laboratory,
    BuildingType::TradingPost,
    BuildingType::Laboratory,
    BuildingType::Windtrap,
    BuildingType::Laboratory,
    BuildingType::IronMine,
    BuildingType::Starport,
    } };

    void NeutralAI::configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue )
    {
        mFactionId                = factionIdValue;
        mHomeworldId              = homeworldIdValue;
        mUpdateAccumulatorSeconds = 0.0;
        mNextBuildingIndex        = 0;
    }

    void NeutralAI::onPlacementResult( std::uint32_t factionIdValue, BuildingType buildingType, bool succeeded )
    {
        if( !succeeded || factionIdValue != mFactionId || mNextBuildingIndex >= kBuildingPlan.size() )
        {
            return;
        }
        if( kBuildingPlan[ mNextBuildingIndex ] != buildingType )
            return;
        ++mNextBuildingIndex;
    }

    std::vector<GameCommand> NeutralAI::update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds )
    {
        std::vector<GameCommand> commands;
        mUpdateAccumulatorSeconds += deltaSeconds;
        if( mUpdateAccumulatorSeconds < kUpdateIntervalSeconds )
            return commands;
        mUpdateAccumulatorSeconds -= kUpdateIntervalSeconds;

        const Faction* faction = world.findFaction( mFactionId );
        if( !faction )
            return commands;
        if( !faction->mCurrentResearch )
        {
            for( const TechnologyDefinition& definition : technologyDefinitions() )
            {
                if( !canResearch( *faction, definition.mTechnology ) )
                    continue;
                commands.emplace_back( SelectResearch{ mFactionId, definition.mTechnology } );
                break;
            }
        }

        if( mNextBuildingIndex >= kBuildingPlan.size() )
            return commands;

        const BuildingType        buildingType = kBuildingPlan[ mNextBuildingIndex ];
        const std::optional<Vec2> site         = worldRules.findBuildingSite( world, mFactionId, mHomeworldId, buildingType );
        if( site )
        {
            commands.emplace_back( PlaceBuilding{ mFactionId, mHomeworldId, *site, buildingType } );
        }
        return commands;
    }

} // namespace gm
