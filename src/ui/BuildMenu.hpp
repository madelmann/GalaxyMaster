#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

// What a faction is offered for construction, in the order of the buttons. Whatever
// still needs a technology is left out.
namespace gm
{

    std::vector<BuildingType> availableBuildings( const Faction& faction );
    std::vector<ShipType>     availableShips( const Faction& faction, BuildingType starport );

} // namespace gm
