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

        const std::array<BuildingDefinition, 9>& buildingDefinitions()
        {
            // Type, name, industry to build, {industry, research, credits} per second,
            // energy supplied, energy used, upkeep in credits per second, geometry,
            // technology needed (none if left out).
            static const std::array<BuildingDefinition, 9> definitions{ {
            { BuildingType::CommandCenter,
              "Command Centre",
              400,
              { 10.0, 1.0, 2.0 },
              0,
              0,
              0.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ) },
            { BuildingType::DrillingTower,
              "Drilling Tower",
              100,
              { 1.0, 0.0, 0.0 },
              0,
              1,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ) },
            { BuildingType::IronMine,
              "Iron Mine",
              250,
              { 3.0, 0.0, 0.0 },
              0,
              2,
              0.25,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              Technology::Mining },
            { BuildingType::Barracks,
              "Barracks",
              200,
              {},
              0,
              1,
              0.5,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ) },
            { BuildingType::Repair,
              "Repair Facility",
              180,
              {},
              0,
              2,
              0.5,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } } ) },
            { BuildingType::Starport,
              "Starport",
              1500,
              {},
              0,
              3,
              1.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              Technology::Spaceflight },
            { BuildingType::Windtrap,
              "Windtrap",
              100,
              {},
              5,
              0,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ) },
            { BuildingType::Laboratory,
              "Laboratory",
              200,
              { 0.0, 2.0, 0.0 },
              0,
              2,
              0.5,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } } ) },
            { BuildingType::TradingPost,
              "Trading Post",
              150,
              { 0.0, 0.0, 1.0 },
              0,
              1,
              0.0,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ) },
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
