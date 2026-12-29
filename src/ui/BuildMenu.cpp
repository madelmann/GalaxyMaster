// library includes
#include <algorithm>
#include <array>
#include <iterator>

// project includes
#include "ui/BuildMenu.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm
{
    namespace
    {

        // From basic needs to space travel and defence, each improved building next to its
        // basic version. Barracks return if there are ever ground units.
        constexpr std::array<BuildingType, 14> kBuildingOrder{
            BuildingType::Windtrap,    BuildingType::FusionReactor, BuildingType::DrillingTower, BuildingType::IronMine,
            BuildingType::Refinery,    BuildingType::TradingPost,   BuildingType::Laboratory,    BuildingType::ResearchCentre,
            BuildingType::Starport,    BuildingType::LargeStarport, BuildingType::Repair,        BuildingType::ShieldGenerator,
            BuildingType::CannonTower, BuildingType::RocketTower,
        };

    } // namespace

    std::vector<BuildingType> availableBuildings( const Faction& faction )
    {
        std::vector<BuildingType> types;
        std::copy_if( kBuildingOrder.begin(), kBuildingOrder.end(), std::back_inserter( types ), [ &faction ]( BuildingType type ) {
            const BuildingDefinition* definition = buildingDefinition( type );
            return definition && isUnlocked( faction, *definition );
        } );
        return types;
    }

    std::vector<ShipType> availableShips( const Faction& faction, BuildingType starport )
    {
        std::vector<ShipType> types = shipsBuiltAt( starport );
        std::erase_if( types, [ &faction ]( ShipType type ) {
            const ShipDefinition* definition = shipDefinition( type );
            return !definition || !isUnlocked( faction, *definition );
        } );
        return types;
    }

} // namespace gm
