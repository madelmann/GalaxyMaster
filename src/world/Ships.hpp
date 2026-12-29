#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // Whether this building has a queue for ships.
    bool                  buildsShips( BuildingType type );
    const ShipDefinition* shipDefinition( ShipType type );
    std::vector<ShipType> shipsBuiltAt( BuildingType type );

} // namespace gm
