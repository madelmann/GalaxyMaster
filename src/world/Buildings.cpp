// library includes
#include <array>
#include <utility>
#include <vector>

// project includes
#include "world/Buildings.hpp"

namespace gm
{
    namespace
    {

        SurfaceBuilding smallBuilding( float visualWidth, float visualHeight, float pivotX, float pivotY,
                                       std::vector<TileOffset> footprint );

        const std::array<BuildingDefinition, 13>& buildingDefinitions()
        {
            // Type, name, industry to build, {industry, research, credits} per second,
            // energy supplied, energy used, upkeep in credits per second, geometry,
            // technology needed (none if left out), hit points, and
            // the weapon's range, damage per shot and seconds between shots, hit points
            // repaired per second, and the price in credits.
            static const std::array<BuildingDefinition, 13> definitions{ {
            { BuildingType::CommandCenter,
              "Command Centre",
              400,
              { 10.0, 1.0, 2.0 },
              0,
              0,
              0.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              std::nullopt,
              600.0,
              8.0,
              3.0,
              2.0 },
            { BuildingType::DrillingTower,
              "Drilling Tower",
              100,
              { 1.0, 0.0, 0.0 },
              0,
              1,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              std::nullopt,
              100.0 },
            { BuildingType::IronMine,
              "Iron Mine",
              250,
              { 3.0, 0.0, 0.0 },
              0,
              2,
              0.25,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              Technology::Mining,
              150.0 },
            { BuildingType::Barracks,
              "Barracks",
              200,
              {},
              0,
              1,
              0.5,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              std::nullopt,
              200.0 },
            { BuildingType::Repair,
              "Repair Station",
              180,
              {},
              0,
              2,
              0.5,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } } ),
              Technology::Warships,
              200.0,
              0.0,
              0.0,
              0.0,
              4.0 },
            { BuildingType::Starport,
              "Starport",
              1500,
              {},
              0,
              3,
              1.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              Technology::Spaceflight,
              400.0 },
            { BuildingType::Windtrap,
              "Windtrap",
              100,
              {},
              5,
              0,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              std::nullopt,
              100.0 },
            { BuildingType::Laboratory,
              "Laboratory",
              200,
              { 0.0, 2.0, 0.0 },
              0,
              2,
              0.5,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } } ),
              std::nullopt,
              150.0 },
            { BuildingType::TradingPost,
              "Trading Post",
              150,
              { 0.0, 0.0, 1.0 },
              0,
              1,
              0.0,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              std::nullopt,
              150.0 },
            { BuildingType::RocketTower,
              "Rocket Tower",
              300,
              {},
              0,
              1,
              0.5,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              Technology::Rocketry,
              200.0,
              9.5,
              10.0,
              1.0 },
            { BuildingType::Refinery,
              "Refinery",
              700,
              { 8.0, 0.0, 0.0 },
              0,
              6,
              1.0,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } } ),
              Technology::HeavyIndustry,
              300.0,
              0.0,
              0.0,
              0.0,
              0.0,
              800.0 },
            { BuildingType::FusionReactor,
              "Fusion Reactor",
              800,
              {},
              25,
              0,
              1.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              Technology::HeavyIndustry,
              300.0,
              0.0,
              0.0,
              0.0,
              0.0,
              1000.0 },
            { BuildingType::ResearchCentre,
              "Research Centre",
              700,
              { 0.0, 8.0, 0.0 },
              0,
              6,
              2.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              Technology::AdvancedScience,
              300.0,
              0.0,
              0.0,
              0.0,
              0.0,
              1000.0 },
            } };
            return definitions;
        }

        SurfaceBuilding smallBuilding( float visualWidth, float visualHeight, float pivotX, float pivotY, std::vector<TileOffset> footprint )
        {
            SurfaceBuilding building;
            building.mVisualWidthTiles        = visualWidth;
            building.mVisualHeightTiles       = visualHeight;
            building.mVisualPivotOffsetXTiles = pivotX;
            building.mVisualPivotOffsetYTiles = pivotY;
            building.mFootprint               = std::move( footprint );
            return building;
        }

    } // namespace

    const BuildingDefinition* buildingDefinition( BuildingType type )
    {
        for( const BuildingDefinition& definition : buildingDefinitions() )
        {
            if( definition.mType == type )
                return &definition;
        }
        return nullptr;
    }

} // namespace gm
