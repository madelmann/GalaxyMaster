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
        factionId                 = factionIdValue;
        homeworldId               = homeworldIdValue;
        updateAccumulatorSeconds_ = 0.0;
        nextBuildingIndex_        = 0;
    }

    void NeutralAI::onPlacementResult( std::uint32_t factionIdValue, BuildingType buildingType, bool succeeded )
    {
        if( !succeeded || factionIdValue != factionId || nextBuildingIndex_ >= kBuildingPlan.size() )
        {
            return;
        }
        if( kBuildingPlan[ nextBuildingIndex_ ] != buildingType )
            return;
        ++nextBuildingIndex_;
    }

    std::vector<GameCommand> NeutralAI::update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds )
    {
        std::vector<GameCommand> commands;
        updateAccumulatorSeconds_ += deltaSeconds;
        if( updateAccumulatorSeconds_ < kUpdateIntervalSeconds )
            return commands;
        updateAccumulatorSeconds_ -= kUpdateIntervalSeconds;

        const Faction* faction = world.findFaction( factionId );
        if( !faction )
            return commands;
        if( !faction->currentResearch )
        {
            for( const TechnologyDefinition& definition : technologyDefinitions() )
            {
                if( !canResearch( *faction, definition.technology ) )
                    continue;
                commands.emplace_back( SelectResearch{ factionId, definition.technology } );
                break;
            }
        }

        if( nextBuildingIndex_ >= kBuildingPlan.size() )
            return commands;

        const BuildingType        buildingType = kBuildingPlan[ nextBuildingIndex_ ];
        const std::optional<Vec2> site         = worldRules.findBuildingSite( world, factionId, homeworldId, buildingType );
        if( site )
        {
            commands.emplace_back( PlaceBuilding{ factionId, homeworldId, *site, buildingType } );
        }
        return commands;
    }

} // namespace gm
