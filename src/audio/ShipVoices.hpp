#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <random>
#include <utility>
#include <vector>

// project includes
#include "audio/SoundLibrary.hpp"
#include "core/GameCommand.hpp"
#include "core/WorldState.hpp"

namespace gm
{

    inline constexpr std::size_t kMaxAnswers = 5; // Of the ships that get one order.

    // Lets ships answer the orders of the player, one after the other. A ship always has the
    // same voice. The lines of a type are shuffled, and each is heard once before any of them
    // is repeated.
    class ShipVoices
    {
     public:
        explicit ShipVoices( std::uint32_t seed = 1 );

        // Takes in an order that the rules have accepted. Answers to an earlier order that
        // have not begun yet are dropped.
        void answer( const WorldState& world, const GameCommand& command );
        // The line that began to play last takes this long.
        void begin( double seconds );
        void clear();
        // Returns the line that has to begin now, if any.
        std::optional<VoiceLine> update( double deltaSeconds );

     private:
        struct Answer
        {
            std::uint32_t mShipId{ 0 };
            VoiceLine     mLine;
        };

        void addAnswers( const WorldState& world, VoiceOrder order, const std::vector<std::uint32_t>& shipIds );
        int  nextLine( ShipType type, VoiceOrder order );

        std::deque<Answer>                                          mAnswers;
        std::map<std::pair<ShipType, VoiceOrder>, std::vector<int>> mLines; // Those not heard yet in this round.
        std::minstd_rand                                            mRandom;
        double                                                      mWaitSeconds{ 0.0 };
    };

} // namespace gm
