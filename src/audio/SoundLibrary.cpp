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
        { MusicTrack::SpacedPiano, "Music/spaced-piano.ogg", 0.71F, 240.0 },
        { MusicTrack::Elegy, "Music/elegy.ogg", 1.02F, 396.0 },
        { MusicTrack::UnexploredSpace, "Music/unexplored-space.ogg", 0.58F, 310.244 },
        { MusicTrack::Pioneer2, "Music/pioneer2.ogg", 0.45F, 304.0 },
        { MusicTrack::Pleiades, "Music/pleiades.ogg", 0.87F, 200.7 },
        { MusicTrack::Pioneer, "Music/pioneer.ogg", 0.60F, 237.551 },
        { MusicTrack::PlazmaSteel, "Music/plazma-steel.ogg", 0.69F, 118.151 },
        { MusicTrack::Mars, "Music/mars.ogg", 0.82F, 436.957 },
        { MusicTrack::Encounter, "Music/encounter.ogg", 0.79F, 154.521 },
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
