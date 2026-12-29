#pragma once

// library includes
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "render/Camera.hpp"

namespace gm
{

    // Ships of one faction that are shown as a single one. The first is the one shown.
    struct ShipGroup
    {
        std::vector<const Ship*> mShips;
    };

    // All ships that the local faction can see. Between the galaxy view and level 2,
    // ships whose pictures would overlap form a group; closer up every ship is alone.
    std::vector<ShipGroup> shipGroups( const WorldState& world, const Camera& camera );

} // namespace gm
