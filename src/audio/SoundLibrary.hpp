#pragma once

// library includes
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

// project includes
#include "world/Types.hpp"

// The files in data/Sounds and how loud they have to be to fit together.
namespace gm
{

    // Every weapon and every size of explosion has its own.
    enum class SoundEffect
    {
        FighterShot,
        BomberShot,
        DestroyerShot,
        BattleshipShot,
        RocketShot,
        CannonShot,
        CommandCenterShot,
        SmallExplosion,
        LargeExplosion,
        HugeExplosion,
        Victory,
        Defeat,
    };

    inline constexpr std::size_t kSoundEffectCount = static_cast<std::size_t>( SoundEffect::Defeat ) + 1;

    struct SoundEffectFile
    {
        SoundEffect mEffect;
        const char* mFile;
        float       mGain;
    };

    enum class MusicTrack
    {
        SpacedPiano,
        Elegy,
        UnexploredSpace,
        Pioneer2,
        Pleiades,
        Pioneer,
        PlazmaSteel,
        Mars,
        Encounter,
    };

    inline constexpr std::size_t kMusicTrackCount = static_cast<std::size_t>( MusicTrack::Encounter ) + 1;

    struct MusicFile
    {
        MusicTrack  mTrack;
        const char* mFile;
        float       mGain;
        double      mSeconds;
    };

    enum class VoiceOrder
    {
        Move,
        Attack,
        Colonize,
    };

    // What a ship says. All numbers begin with 0.
    struct VoiceLine
    {
        ShipType   mShipType{ ShipType::Scout };
        int        mVoice{ 0 };
        VoiceOrder mOrder{ VoiceOrder::Move };
        int        mLine{ 0 };

        bool operator==( const VoiceLine& ) const = default;
    };

    // How many different lines a type of ship has for an order; none if it cannot get it.
    int lineCount( ShipType type, VoiceOrder order );
    // In the order of MusicTrack.
    const std::array<MusicFile, kMusicTrackCount>& musicFiles();
    // An effect with several files uses them in turn.
    std::span<const SoundEffectFile> soundEffectFiles();
    // How many speakers a type of ship has. All of them know the same lines.
    int         voiceCount( ShipType type );
    std::string voiceFile( const VoiceLine& line );
    // Everything that ships can say, with every speaker.
    std::vector<VoiceLine> voiceLines();

} // namespace gm
