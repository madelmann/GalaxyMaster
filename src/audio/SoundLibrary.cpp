// project includes
#include "audio/SoundLibrary.hpp"
#include "world/Ships.hpp"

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

        const char* voiceFolder( ShipType type )
        {
            switch( type )
            {
                case ShipType::Scout: return "scout";
                case ShipType::ColonyShip: return "colony";
                case ShipType::Fighter: return "fighter";
                case ShipType::Battleship: return "battleship";
                case ShipType::Bomber: return "bomber";
                case ShipType::Destroyer: return "destroyer";
            }
            return "";
        }

    } // namespace

    // tools/generate_ship_voices.py speaks the lines and has to match these numbers.
    int lineCount( ShipType type, VoiceOrder order )
    {
        const ShipDefinition* definition = shipDefinition( type );
        switch( order )
        {
            case VoiceOrder::Move: return 5;
            case VoiceOrder::Attack: return definition && definition->isArmed() ? 5 : 0;
            case VoiceOrder::Colonize: return type == ShipType::ColonyShip ? 3 : 0;
        }
        return 0;
    }

    const std::array<MusicFile, kMusicTrackCount>& musicFiles()
    {
        return kMusic;
    }

    std::span<const SoundEffectFile> soundEffectFiles()
    {
        return kEffects;
    }

    int voiceCount( ShipType type )
    {
        // Warships are often in groups of the same type.
        const ShipDefinition* definition = shipDefinition( type );
        return definition && definition->isArmed() ? 3 : 2;
    }

    std::string voiceFile( const VoiceLine& line )
    {
        const char* order = line.mOrder == VoiceOrder::Move ? "move" : ( line.mOrder == VoiceOrder::Attack ? "attack" : "colonize" );
        return std::string( "Voices/" ) + voiceFolder( line.mShipType ) + std::to_string( line.mVoice + 1 ) + "/" + order
               + std::to_string( line.mLine + 1 ) + ".ogg";
    }

    std::vector<VoiceLine> voiceLines()
    {
        std::vector<VoiceLine> lines;
        for( const ShipType type :
             { ShipType::Scout, ShipType::ColonyShip, ShipType::Fighter, ShipType::Battleship, ShipType::Bomber, ShipType::Destroyer } )
        {
            for( const VoiceOrder order : { VoiceOrder::Move, VoiceOrder::Attack, VoiceOrder::Colonize } )
            {
                for( int voice = 0; voice < voiceCount( type ); ++voice )
                {
                    for( int line = 0; line < lineCount( type, order ); ++line )
                        lines.push_back( { type, voice, order, line } );
                }
            }
        }
        return lines;
    }

} // namespace gm
