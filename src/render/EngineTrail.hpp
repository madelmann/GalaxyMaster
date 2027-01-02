#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // One spot of light behind a flying ship. Only a picture; the match does not know
    // about it.
    struct EngineGlow
    {
        double mX{ 0.0 };       // From the middle of the ship, in widths of its picture.
        double mY{ 0.0 };       // Downwards.
        double mRadius{ 0.0 };  // In the same unit.
        double mOpacity{ 0.0 }; // 0 to 1.
    };

    // The light of the engines of a ship on this course, from its stern outwards. It
    // flickers with the time; different seeds flicker differently.
    std::vector<EngineGlow> engineTrail( const Vec2& heading, std::uint32_t seed, double seconds );

} // namespace gm
