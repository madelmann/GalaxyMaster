// library includes
#include <span>

// project includes
#include "audio/MusicDirector.hpp"

namespace gm
{
    namespace
    {

        constexpr double kQuickFadeSeconds = 1.5; // When something happens.
        constexpr double kCalmFadeSeconds  = 5.0; // When it is over, and between two pieces.

        std::span<const MusicTrack> tracksFor( MusicMood mood )
        {
            static constexpr std::array kMenu{ MusicTrack::HangarBay };
            static constexpr std::array kPeace{ MusicTrack::CouncilOfMaps, MusicTrack::StoneByStone, MusicTrack::HangarBay };
            static constexpr std::array kTension{ MusicTrack::LowOrbit };
            static constexpr std::array kBattle{ MusicTrack::HullBreach, MusicTrack::HiveMother };
            static constexpr std::array kDefence{ MusicTrack::HoldTheWall, MusicTrack::TheLastWave };
            switch( mood )
            {
                case MusicMood::Menu: return kMenu;
                case MusicMood::Peace: return kPeace;
                case MusicMood::Tension: return kTension;
                case MusicMood::Battle: return kBattle;
                case MusicMood::Defence: return kDefence;
                case MusicMood::Silence: break;
            }
            return {};
        }

    } // namespace

    std::optional<MusicChange> MusicDirector::update( MusicMood mood, double deltaSeconds )
    {
        const std::span<const MusicTrack> tracks      = tracksFor( mood );
        const bool                        moodChanges = mood != mMood;
        mSecondsLeft -= deltaSeconds;
        // A single piece simply goes on without a seam.
        if( !moodChanges && ( tracks.size() < 2 || mSecondsLeft > 0.0 ) )
            return std::nullopt;

        // The moods of a match are in the order of their excitement.
        const bool   isUrgent = moodChanges && ( mood == MusicMood::Silence || ( mMood && mood > *mMood ) );
        const double fade     = isUrgent ? kQuickFadeSeconds : kCalmFadeSeconds;
        mMood                 = mood;
        if( tracks.empty() )
            return MusicChange{ std::nullopt, fade };
        std::size_t&     next  = mNext[ static_cast<std::size_t>( mood ) ];
        const MusicTrack track = tracks[ next ];
        next                   = ( next + 1 ) % tracks.size();
        // The next piece fades in while this one ends.
        mSecondsLeft = kRoundsPerTrack * musicFiles()[ static_cast<std::size_t>( track ) ].mSeconds - kCalmFadeSeconds;
        return MusicChange{ track, fade };
    }

} // namespace gm
