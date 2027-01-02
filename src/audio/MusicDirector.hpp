#pragma once

// library includes
#include <array>
#include <cstddef>
#include <optional>

// project includes
#include "audio/MatchMood.hpp"
#include "audio/SoundLibrary.hpp"

namespace gm
{

    inline constexpr int kRoundsPerTrack = 2; // Before the next piece of the same mood follows.

    struct MusicChange
    {
        std::optional<MusicTrack> mTrack; // None for silence.
        double                    mFadeSeconds{ 1.0 };
    };

    // Picks the piece of music for each mood. Every mood goes through its own pieces in turn,
    // also after it has been interrupted.
    class MusicDirector
    {
     public:
        // Returns what has to be played from now on, or nothing if the music just goes on.
        std::optional<MusicChange> update( MusicMood mood, double deltaSeconds );

     private:
        std::optional<MusicMood>   mMood;   // None before the first piece.
        std::array<std::size_t, 6> mNext{}; // In the pieces of each mood.
        double                     mSecondsLeft{ 0.0 };
    };

} // namespace gm
