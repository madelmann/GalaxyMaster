#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <random>
#include <utility>
#include <vector>

// project includes
#include "audio/SoundLibrary.hpp"
#include "core/GameCommand.hpp"
#include "core/WorldState.hpp"

namespace gm
{

    inline constexpr std::size_t kMaxAnswers    = 5;   // Of the ships that get one order.
    inline constexpr double      kAnswerSeconds = 1.9; // All of them have finished by then; the limit is 2 seconds.

    struct VoiceRequest
    {
        VoiceLine mLine;
        float     mGain{ 1.0F };
        float     mPan{ 0.0F }; // From -1 (left) to 1 (right).
    };

    // Lets ships answer the orders of the player. The ships of a group begin shortly after
    // each other and come from different sides, so that they can be told apart. A ship always
    // has the same voice. The lines of a type are shuffled, and each is heard once before any
    // of them is repeated.
    class ShipVoices
    {
     public:
        using LengthOf = std::function<double( const VoiceLine& )>; // In seconds.

        explicit ShipVoices( std::uint32_t seed = 1 );

        // Takes in an order that the rules have accepted. The same order for ships that are
        // still answering it is not answered again, so that fast clicks do not cut them off.
        void answer( const WorldState& world, const GameCommand& command );
        void clear();
        // Whether a new order has replaced answers that may still be playing. They have to
        // end before the next update.
        bool interrupts() const
        {
            return mIsNew && mBusySeconds > 0.0;
        }
        // Returns the lines that have to begin now.
        std::vector<VoiceRequest> update( double deltaSeconds, const LengthOf& lengthOf );

     private:
        struct Answer
        {
            std::uint32_t mShipId{ 0 };
            VoiceRequest  mRequest;
            double        mStartSeconds{ 0.0 }; // From now on.
        };

        void addAnswers( const WorldState& world, VoiceOrder order, const std::vector<std::uint32_t>& shipIds );
        int  nextLine( ShipType type, VoiceOrder order );
        void replaceAnswers( const WorldState& world, VoiceOrder order, const std::vector<std::uint32_t>& shipIds );
        // Spreads the answers over the time and from left to right.
        void schedule( const LengthOf& lengthOf );

        std::vector<Answer>                                         mAnswers;
        double                                                      mBusySeconds{ 0.0 }; // Until the last answer has finished.
        bool                                                        mIsNew{ false };     // Not scheduled yet.
        VoiceOrder                                                  mLastOrder{ VoiceOrder::Move };
        std::vector<std::uint32_t>                                  mLastShipIds;
        std::map<std::pair<ShipType, VoiceOrder>, std::vector<int>> mLines; // Those not heard yet in this round.
        std::minstd_rand                                            mRandom;
    };

} // namespace gm
