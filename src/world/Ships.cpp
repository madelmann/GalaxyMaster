// library includes
#include <array>

// project includes
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        const std::array<ShipDefinition, 2>& shipDefinitions()
        {
            // Type, name, industry to build, speed and sensor range in world units,
            // radius, technology needed (none if left out).
            static const std::array<ShipDefinition, 2> definitions{ {
            { ShipType::Scout, "Scout", 400, 25.0, 67.0, 8.0, Technology::Spaceflight },
            { ShipType::ColonyShip, "Colony Ship", 800, 12.0, 60.0, 10.0, Technology::Spaceflight },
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
