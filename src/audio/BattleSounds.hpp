#pragma once

// library includes
#include <array>
#include <cstdint>
#include <random>
#include <vector>

// project includes
#include "audio/SoundLibrary.hpp"
#include "core/WorldState.hpp"
#include "render/Camera.hpp"
#include "world/Types.hpp"

namespace gm
{

    inline constexpr double kEffectGapSeconds = 0.05; // Between two of the same sounds.

    struct SoundRequest
    {
        SoundEffect mEffect{ SoundEffect::FighterShot };
        float       mGain{ 1.0F };
        float       mPan{ 0.0F }; // From -1 (left) to 1 (right).
        double      mRate{ 1.0 }; // How fast and high it plays.
    };

    // Decides what the player hears of the shots and explosions: only what he can see, in or
    // close to the view, and quieter from far away.
    class BattleSounds
    {
     public:
        // The sounds for one step of the match.
        std::vector<SoundRequest> listen( const CombatEvents& events, const WorldState& world, std::uint32_t factionId,
                                          const Camera& camera );
        void                      update( double deltaSeconds );

     private:
        // Adds the sound unless the same one has just begun, because many at once only get loud.
        void request( std::vector<SoundRequest>& requests, SoundEffect effect, const Vec2& position, const Camera& camera );

        std::minstd_rand                      mRandom; // Only makes sounds vary; the match does not use it.
        std::array<double, kSoundEffectCount> mWaitSeconds{};
    };

    SoundEffect explosionSound( const Destruction& destruction );
    // How loud and on which side something at this position is, for the middle of the screen.
    // No gain means that it is too far outside the view.
    SoundRequest heardAt( const Vec2& position, const Camera& camera );
    SoundEffect  shotSound( const Shot& shot );

} // namespace gm
