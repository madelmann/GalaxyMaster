#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

namespace gm
{

    // What the music expresses.
    enum class MusicMood
    {
        Menu,
        Peace,   // Nothing threatens the player.
        Tension, // Enemy warships in sight of a planet, or a war that is about to begin.
        Battle,  // The player's ships are fighting.
        Defence, // Buildings of the player are under fire.
        Silence,
    };

    inline constexpr double kFightSeconds        = 2.0;  // A shorter exchange of fire is no battle yet.
    inline constexpr double kFightGapSeconds     = 5.0;  // Without a shot for longer, a new fight begins.
    inline constexpr double kBattleMemorySeconds = 15.0; // The music goes on after the last shot.
    inline constexpr double kThreatMemorySeconds = 20.0;

    // Derives the mood of a match for one player. It changes upwards quickly and calms down
    // slowly, so that the music does not jump back and forth. The time is that of the player,
    // whatever the speed of the match.
    class MatchMood
    {
     public:
        MusicMood mood() const;
        // Takes in the shots of one step of the match.
        void noticeShots( const std::vector<Shot>& shots, std::uint32_t factionId );
        void update( const WorldState& world, std::uint32_t factionId, double deltaSeconds );

     private:
        // A series of shots without a long pause.
        struct Fight
        {
            double mStart{ -1000.0 };
            double mLastShot{ -1000.0 };
            double mLastBattle{ -1000.0 }; // When it was last long enough to count.

            void addShot( double seconds );
            bool isBattle( double seconds ) const;
        };

        Fight  mBuildings; // Shots at the player's buildings.
        Fight  mFleet;     // All shots by or at the player.
        double mLastThreat{ -1000.0 };
        double mNextLook{ 0.0 }; // For threats, which takes too long for every frame.
        double mSeconds{ 0.0 };
    };

} // namespace gm
