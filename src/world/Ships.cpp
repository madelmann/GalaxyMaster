// library includes
#include <array>

// project includes
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        const std::array<ShipDefinition, 3>& shipDefinitions()
        {
            // Type, name, industry to build, speed and sensor range in world units,
            // radius, technology needed, hit points. Armed ships also have a weapon
            // range, damage per shot and seconds between shots.
            static const std::array<ShipDefinition, 3> definitions{ {
            { ShipType::Scout, "Scout", 400, 25.0, 67.0, 8.0, Technology::Spaceflight, 40.0 },
            { ShipType::ColonyShip, "Colony Ship", 800, 12.0, 60.0, 10.0, Technology::Spaceflight, 80.0 },
            { ShipType::Warship, "Warship", 1000, 18.0, 60.0, 9.0, Technology::Warships, 120.0, 30.0, 10.0, 1.0 },
            } };
            return definitions;
        }

    } // namespace

    const ShipDefinition* shipDefinition( ShipType type )
    {
        for( const ShipDefinition& definition : shipDefinitions() )
        {
            if( definition.mType == type )
                return &definition;
        }
        return nullptr;
    }

} // namespace gm
