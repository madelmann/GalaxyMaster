#pragma once

// library includes
#include <cstdint>

// project includes
#include "core/WorldState.hpp"

namespace gm
{

    // A rectangle of the world.
    struct ViewArea
    {
        Vec2 mCenter{};
        Vec2 mHalfExtent{};
    };

    // The view opens step by step with the progress of a faction. The rules of the game know
    // nothing about it.

    // How far the faction's player can zoom out, as an index into Camera::mZoomLevels: only the
    // closest level at first, the second one with a map of the galaxy, and the galaxy view
    // once Deep Space Reconnaissance is researched too.
    int farthestZoomLevel( const WorldState& world, std::uint32_t factionId );
    // Whether the faction has a map of the galaxy: it has a finished Starport of either
    // size, or it has already discovered other planets with ships of an earlier one.
    // Without it there is no minimap, and the camera stays at the homeworld.
    bool hasGalaxyMap( const WorldState& world, std::uint32_t factionId );
    // The part of the galaxy that the minimap shows and the camera can reach: all of it with
    // the galaxy view, before that a part of the same shape around the homeworld. Near the
    // galaxy's edge that part is moved inwards, so that it has the same size for everyone.
    ViewArea viewArea( const WorldState& world, std::uint32_t factionId );

} // namespace gm
