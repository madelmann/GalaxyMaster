#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm::navigation
{
    // Moves a ship towards its destination without overlapping any of the others.
    // Idle ships of its own faction step aside; it steers around all the rest,
    // and stops where it is if it finds no way for a while.
    void updateShip( Ship& ship, double deltaSeconds, const std::vector<Ship*>& others = {} );
} // namespace gm::navigation
