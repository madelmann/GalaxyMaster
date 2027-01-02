// project includes
#include "audio/SoundLibrary.hpp"

namespace gm
{
    namespace
    {

        // The files are about equally loud among themselves, except for Kenney's explosion.
        constexpr std::array<SoundEffectFile, 14> kEffects{ {
        { SoundEffect::FighterShot, "Effects/laser_light.ogg", 0.96F },
        { SoundEffect::BomberShot, "Effects/plasma_shot.ogg", 1.60F },
        { SoundEffect::DestroyerShot, "Effects/laser_rapid.ogg", 1.04F },
        { SoundEffect::BattleshipShot, "Effects/laser_heavy.ogg", 1.60F },
        { SoundEffect::RocketShot, "Effects/missile_launch.ogg", 1.20F },
        { SoundEffect::CannonShot, "Effects/railgun.ogg", 1.60F },
        { SoundEffect::CommandCenterShot, "Effects/laser.ogg", 1.20F },
        { SoundEffect::SmallExplosion, "Effects/explosion_small.ogg", 2.08F },
        { SoundEffect::SmallExplosion, "Effects/enemy_destroy.ogg", 0.56F },
        { SoundEffect::LargeExplosion, "Effects/explosion_medium.ogg", 2.40F },
        { SoundEffect::LargeExplosion, "Effects/explosion.ogg", 2.08F },
        { SoundEffect::HugeExplosion, "Effects/explosion.ogg", 2.72F },
        { SoundEffect::Victory, "Effects/victory.ogg", 1.28F },
        { SoundEffect::Defeat, "Effects/defeat.ogg", 0.96F },
        } };

        // Calm music ends up a little quieter than fights.
        constexpr std::array<MusicFile, kMusicTrackCount> kMusic{ {
        { MusicTrack::HangarBay, "Music/hangar-bay.ogg", 1.20F, 75.789 },
        { MusicTrack::CouncilOfMaps, "Music/council-of-maps.ogg", 1.20F, 87.273 },
        { MusicTrack::StoneByStone, "Music/stone-by-stone.ogg", 0.96F, 66.667 },
        { MusicTrack::LowOrbit, "Music/low-orbit.ogg", 0.85F, 81.356 },
        { MusicTrack::HullBreach, "Music/hull-breach.ogg", 0.96F, 77.241 },
        { MusicTrack::HiveMother, "Music/hive-mother.ogg", 0.96F, 85.217 },
        { MusicTrack::HoldTheWall, "Music/hold-the-wall.ogg", 1.07F, 77.143 },
        { MusicTrack::TheLastWave, "Music/the-last-wave.ogg", 1.07F, 69.677 },
        } };

    } // namespace

    const std::array<MusicFile, kMusicTrackCount>& musicFiles()
    {
        return kMusic;
    }

    std::span<const SoundEffectFile> soundEffectFiles()
    {
        return kEffects;
    }

} // namespace gm
