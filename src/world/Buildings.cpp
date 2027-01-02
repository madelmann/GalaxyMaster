// library includes
#include <array>
#include <optional>
#include <utility>
#include <vector>

// project includes
#include "world/Buildings.hpp"

namespace gm
{
    namespace
    {

        SurfaceBuilding smallBuilding( float visualWidth, float visualHeight, float pivotX, float pivotY, std::vector<TileOffset> footprint,
                                       std::optional<SiteKind> matchingSite = std::nullopt );

        const std::array<BuildingDefinition, 16>& buildingDefinitions()
        {
            // Type, name, industry to build, {industry, research, credits} per second,
            // energy supplied, energy used, upkeep in credits per second, geometry,
            // size of the picture in the technical and the alien style, technology needed
            // (none if left out), hit points, and the weapon's range, damage per shot and seconds between shots, hit points
            // repaired per second, the price in credits, the share of the damage
            // that a shield keeps off, and the hit points per second for ships only.
            static const std::array<BuildingDefinition, 16> definitions{ {
            { BuildingType::CommandCenter,
              "Command Centre",
              400,
              { 10.0, 1.0, 2.0 },
              0,
              0,
              0.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              { 1.0F, 1.0F },
              std::nullopt,
              600.0,
              8.0,
              3.0,
              2.0,
              0.0,
              0.0,
              0.0,
              0.5 },
            { BuildingType::DrillingTower,
              "Drilling Tower",
              100,
              { 1.0, 0.0, 0.0 },
              0,
              1,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } }, SiteKind::OreVein ),
              { 1.0F, 1.0F },
              std::nullopt,
              100.0 },
            { BuildingType::IronMine,
              "Iron Mine",
              250,
              { 3.0, 0.0, 0.0 },
              0,
              2,
              0.25,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } }, SiteKind::OreVein ),
              { 1.35F, 1.0F },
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
              { 1.0F, 1.0F },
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
              { 1.0F, 1.0F },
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
              6,
              1.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              { 1.0F, 1.0F },
              Technology::Spaceflight,
              400.0 },
            { BuildingType::Windtrap,
              "Windtrap",
              100,
              {},
              5,
              0,
              0.1,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } }, SiteKind::PowerSource ),
              { 1.0F, 1.0F },
              std::nullopt,
              100.0 },
            { BuildingType::Laboratory,
              "Laboratory",
              200,
              { 0.0, 2.0, 0.0 },
              0,
              2,
              0.5,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } },
                             SiteKind::CrystalField ),
              { 1.0F, 1.0F },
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
              { 1.0F, 1.0F },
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
              { 0.75F, 0.85F },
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
              14,
              1.0,
              smallBuilding( 3.0F, 2.0F, 0.0F, -0.5F, { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 } },
                             SiteKind::OreVein ),
              { 1.0F, 1.0F },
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
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } },
                             SiteKind::PowerSource ),
              { 1.0F, 1.0F },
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
              14,
              2.0,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } },
                             SiteKind::CrystalField ),
              { 1.0F, 1.0F },
              Technology::AdvancedScience,
              300.0,
              0.0,
              0.0,
              0.0,
              0.0,
              1000.0 },
            { BuildingType::LargeStarport,
              "Large Starport",
              2500,
              {},
              0,
              12,
              1.5,
              smallBuilding( 3.0F, 3.0F, 0.0F, 0.0F,
                             { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } } ),
              { 1.0F, 1.0F },
              Technology::HeavyWeapons,
              500.0,
              0.0,
              0.0,
              0.0,
              0.0,
              1000.0 },
            { BuildingType::CannonTower,
              "Cannon Tower",
              600,
              {},
              0,
              6,
              1.0,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              { 1.0F, 1.0F },
              Technology::HeavyWeapons,
              400.0,
              7.5,
              40.0,
              2.0,
              0.0,
              500.0 },
            { BuildingType::ShieldGenerator,
              "Shield Generator",
              800,
              {},
              0,
              18,
              1.5,
              smallBuilding( 2.0F, 2.0F, -0.5F, -0.5F, { { -1, -1 }, { 0, -1 }, { -1, 0 }, { 0, 0 } } ),
              { 1.0F, 1.0F },
              Technology::HeavyWeapons,
              300.0,
              0.0,
              0.0,
              0.0,
              0.0,
              800.0,
              0.4 },
            } };
            return definitions;
        }

        SurfaceBuilding smallBuilding( float visualWidth, float visualHeight, float pivotX, float pivotY, std::vector<TileOffset> footprint,
                                       std::optional<SiteKind> matchingSite )
        {
            SurfaceBuilding building;
            building.mVisualWidthTiles        = visualWidth;
            building.mVisualHeightTiles       = visualHeight;
            building.mVisualPivotOffsetXTiles = pivotX;
            building.mVisualPivotOffsetYTiles = pivotY;
            building.mFootprint               = std::move( footprint );
            building.mMatchingSite            = matchingSite;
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

    bool canReplace( BuildingType newer, BuildingType older )
    {
        switch( newer )
        {
            case BuildingType::FusionReactor: return older == BuildingType::Windtrap;
            case BuildingType::IronMine: return older == BuildingType::DrillingTower;
            case BuildingType::Refinery: return older == BuildingType::DrillingTower || older == BuildingType::IronMine;
            case BuildingType::ResearchCentre: return older == BuildingType::Laboratory;
            default: return false;
        }
    }

    float pictureScale( const BuildingDefinition& building, PlanetType species )
    {
        const bool isAlien = species == PlanetType::Desert || species == PlanetType::Ice;
        return isAlien ? building.mPictureScale.mAlien : building.mPictureScale.mTechnical;
    }

} // namespace gm
