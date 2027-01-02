#pragma once

// library includes
#include <array>
#include <cstddef>
#include <span>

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

    // In the order of MusicTrack.
    const std::array<MusicFile, kMusicTrackCount>& musicFiles();
    // An effect with several files uses them in turn.
    std::span<const SoundEffectFile> soundEffectFiles();

} // namespace gm
