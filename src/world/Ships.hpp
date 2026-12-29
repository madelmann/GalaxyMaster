#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // A ship's damage is multiplied by this against the type it is strong against.
    inline constexpr double kCounterFactor = 3.0;

    // Whether this building has a queue for ships.
    bool                  buildsShips( BuildingType type );
    const ShipDefinition* shipDefinition( ShipType type );
    std::vector<ShipType> shipsBuiltAt( BuildingType type );
    // Damage of one shot at a ship of this type.
    double shotDamage( const ShipDefinition& shooter, ShipType target );

} // namespace gm
