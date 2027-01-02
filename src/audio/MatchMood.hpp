#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // What the music expresses. There are only a few on purpose, because every change of the
    // music makes a match more restless.
    enum class MusicMood
    {
        Menu,
        Peace,
        Battle, // The player's ships or planets have been fighting for a while.
        Silence,
    };

    inline constexpr double kFightSeconds         = 4.0;  // A shorter exchange of fire leaves the music alone.
    inline constexpr double kFightGapSeconds      = 5.0;  // Without a shot for longer, a new fight begins.
    inline constexpr double kBattleMemorySeconds  = 30.0; // The music goes on after the last shot.
    inline constexpr double kMinimumBattleSeconds = 60.0; // Battle music never lasts shorter than this.

    // After a battle the calm music stays at least this long, even if another fight begins.
    inline constexpr double kMinimumPeaceSeconds = 120.0;

    // Derives the mood of a match for one player. The time is that of the player, whatever
    // the speed of the match.
    class MatchMood
    {
     public:
        MusicMood mood() const;
        // Takes in the shots of one step of the match.
        void noticeShots( const std::vector<Shot>& shots, std::uint32_t factionId );
        void update( double deltaSeconds );

     private:
        double mBattleEnd{ -1000.0 };
        double mFightStart{ -1000.0 };
        double mLastShot{ -1000.0 };
        double mSeconds{ 0.0 };
    };

} // namespace gm
