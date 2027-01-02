#pragma once

// library includes
#include <cstddef>
#include <optional>

// project includes
#include "audio/MatchMood.hpp"
#include "audio/SoundLibrary.hpp"

namespace gm
{

    inline constexpr double kMusicPauseSeconds = 15.0; // Between two calm pieces.

    struct MusicChange
    {
        std::optional<MusicTrack> mTrack;               // None for silence.
        double                    mStartSeconds{ 0.0 }; // Where in the piece it begins.
        double                    mFadeSeconds{ 1.0 };
    };

    // Picks the piece of music for each mood. Pieces are played to their end. A battle only
    // interrupts the calm piece, which goes on afterwards where it was.
    class MusicDirector
    {
     public:
        // The first calm piece, so that not every start of the program sounds the same.
        explicit MusicDirector( std::size_t firstCalmPiece = 0 );
        // Returns what has to be played from now on, or nothing if the music just goes on.
        std::optional<MusicChange> update( MusicMood mood, double deltaSeconds );

     private:
        std::size_t              mBattlePiece{ 0 };
        std::size_t              mCalmPiece;
        double                   mCalmSeconds{ 0.0 }; // Where the calm piece was interrupted.
        std::optional<MusicMood> mMood;               // None before the first piece.
        double                   mSeconds{ 0.0 };     // Since the beginning of the piece, also in the pause after it.
    };

} // namespace gm
