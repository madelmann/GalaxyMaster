// library includes
#include <array>

// project includes
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        const std::array<ShipDefinition, 4>& shipDefinitions()
        {
            // Type, name, industry to build, price in credits, upkeep in credits per
            // second, speed and sensor range in world units, radius, technology needed, hit
            // points. Armed ships also have a weapon range, damage per shot and seconds
            // between shots. The last value is the building that builds it, a Starport if
            // left out.
            static const std::array<ShipDefinition, 4> definitions{ {
            { ShipType::Scout, "Scout", 400, 100.0, 0.2, 25.0, 67.0, 1.3, Technology::Spaceflight, 40.0 },
            { ShipType::ColonyShip, "Colony Ship", 800, 300.0, 0.2, 12.0, 60.0, 1.6, Technology::Spaceflight, 80.0 },
            { ShipType::Warship, "Warship", 1000, 400.0, 1.0, 18.0, 60.0, 1.5, Technology::Warships, 120.0, 8.0, 10.0, 1.0 },
            { ShipType::Battleship, "Battleship", 3000, 1500.0, 3.0, 9.0, 60.0, 2.5, Technology::HeavyWeapons, 600.0, 9.0, 40.0, 2.0,
              BuildingType::LargeStarport },
            } };
            return definitions;
        }

    } // namespace

    bool buildsShips( BuildingType type )
    {
        return !shipsBuiltAt( type ).empty();
    }

    const ShipDefinition* shipDefinition( ShipType type )
    {
        for( const ShipDefinition& definition : shipDefinitions() )
        {
            if( definition.mType == type )
                return &definition;
        }
        return nullptr;
    }

    std::vector<ShipType> shipsBuiltAt( BuildingType type )
    {
        std::vector<ShipType> types;
        for( const ShipDefinition& definition : shipDefinitions() )
        {
            if( definition.mBuiltAt == type )
                types.push_back( definition.mType );
        }
        return types;
    }

} // namespace gm
