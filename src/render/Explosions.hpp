#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

namespace gm
{

    inline constexpr double kExplosionSeconds = 1.4;

    // Only a picture; the match does not know about it.
    struct Explosion
    {
        Vec2          mPosition{};
        double        mRadius{ 1.0 }; // Of what was destroyed, in world units.
        double        mAge{ 0.0 };    // Seconds.
        std::uint32_t mSeed{ 0 };     // Makes explosions look different.
    };

    // Starts an explosion for everything that this faction lost or could see.
    void addExplosions( std::vector<Explosion>& explosions, const std::vector<Destruction>& destructions, const WorldState& world,
                        std::uint32_t factionId );
    // Lets time pass and removes those that are over.
    void updateExplosions( std::vector<Explosion>& explosions, double deltaSeconds );

} // namespace gm
