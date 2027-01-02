// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "audio/BattleSounds.hpp"
#include "audio/MatchMood.hpp"
#include "audio/Mixer.hpp"
#include "audio/MusicDirector.hpp"
#include "audio/ShipVoices.hpp"
#include "audio/SoundFile.hpp"
#include "audio/SoundLibrary.hpp"
#include "core/Diplomacy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"

namespace gm::test
{
    namespace
    {

        constexpr double kFrameSeconds = 0.1;

        std::filesystem::path soundPath( const char* file )
        {
            return std::filesystem::path( GALAXY_DATA_DIR ) / "Sounds" / file;
        }

        float peak( const std::vector<float>& samples )
        {
            float highest = 0.0F;
            for( const float sample : samples )
                highest = std::max( highest, std::abs( sample ) );
            return highest;
        }

        Sound constantSound( float value, std::size_t frames )
        {
            return { std::vector<float>( 2 * frames, value ), Mixer::kSampleRate };
        }

        void testBattleSounds( TestRunner& runner )
        {
            Camera camera;
            camera.mZoom        = camera.mZoomLevels.back();
            const auto   offset = [ &camera ]( double halves ) { return Vec2{ halves * camera.mScreenWidth * 0.5 / camera.mZoom, 0.0 }; };
            const auto   near   = heardAt( {}, camera );
            const auto   left   = heardAt( offset( -0.8 ), camera );
            const auto   right  = heardAt( offset( 0.8 ), camera );
            const double besideTheView = heardAt( offset( 1.2 ), camera ).mGain;
            runner.check( near.mPan == 0.0F && left.mPan < 0.0F && right.mPan > 0.0F, "sounds come from where they are on the screen" );
            runner.check( besideTheView > 0.0 && besideTheView < near.mGain, "what is just outside the view is quieter" );
            runner.check( heardAt( offset( 3.0 ), camera ).mGain == 0.0F, "what is far outside the view is silent" );
            camera.mZoom = camera.mZoomLevels.front();
            runner.check( heardAt( {}, camera ).mGain < near.mGain, "the galaxy view is quieter" );

            TestMatch  match;
            const Vec2 home = match.homeworld( kPlayer ).mPosition;
            camera.mCenter  = home;
            CombatEvents events;
            events.mShots.push_back( { home, home, kPlayer, kOpponent } );
            events.mShots.push_back( { home, home, kPlayer, kOpponent } );
            events.mDestructions.push_back( { home, 1.0, kOpponent } );
            BattleSounds sounds;
            runner.check( sounds.listen( events, match.mWorld, kPlayer, camera ).size() == 2,
                          "the same sound does not start twice at once" );
            runner.check( sounds.listen( events, match.mWorld, kPlayer, camera ).empty(), "nor shortly afterwards" );
            sounds.update( kEffectGapSeconds );
            runner.check( sounds.listen( events, match.mWorld, kPlayer, camera ).size() == 2, "but again after a moment" );

            const Vec2 hidden = match.homeworld( kOpponent ).mPosition;
            camera.mCenter    = hidden;
            events            = { { { hidden, hidden, kOpponent, kOpponent } }, { { hidden, 1.0, kOpponent } } };
            runner.check( BattleSounds{}.listen( events, match.mWorld, kPlayer, camera ).empty(), "nothing out of sight can be heard" );
        }

        void testFiles( TestRunner& runner )
        {
            std::set<SoundEffect> found;
            for( const SoundEffectFile& file : soundEffectFiles() )
            {
                const std::optional<Sound> sound = decodeSound( readSoundFile( soundPath( file.mFile ) ) );
                runner.check( sound && sound->seconds() > 0.1, std::string( "this sound can be played: " ) + file.mFile );
                // Louder ones would be bent by the mixer even when they play alone.
                runner.check( sound && peak( sound->mSamples ) * file.mGain < 1.6F,
                              std::string( "its gain is not too high: " ) + file.mFile );
                found.insert( file.mEffect );
            }
            runner.check( found.size() == kSoundEffectCount, "every effect has a sound" );
            for( std::size_t i = 0; i < kMusicTrackCount; ++i )
            {
                const MusicFile&                   file  = musicFiles()[ i ];
                const std::vector<std::uint8_t>    bytes = readSoundFile( soundPath( file.mFile ) );
                const std::unique_ptr<MusicStream> music = MusicStream::open( bytes );
                runner.check( static_cast<std::size_t>( file.mTrack ) == i, "the music is in the order of its enumeration" );
                runner.check( music && std::abs( music->seconds() - file.mSeconds ) < 0.01,
                              std::string( "its length is right: " ) + file.mFile );
                runner.check( music && music->sampleRate() == Mixer::kSampleRate, "the mixer does not have to convert the music" );
            }
            runner.check( !decodeSound( { 1, 2, 3 } ) && !MusicStream::open( {} ), "a damaged file is refused" );
        }

        void testMusicStream( TestRunner& runner )
        {
            constexpr double                   kPlace  = 60.0;
            constexpr std::size_t              kFrames = Mixer::kSampleRate;
            const std::vector<std::uint8_t>    bytes   = readSoundFile( soundPath( musicFiles()[ 0 ].mFile ) );
            const std::unique_ptr<MusicStream> music   = MusicStream::open( bytes );
            std::vector<float>                 whole( 2 * kFrames * static_cast<std::size_t>( kPlace + 1.0 ) );
            std::vector<float>                 part( 2 * kFrames );
            music->read( whole.data(), whole.size() / 2 );
            music->seek( kPlace );
            music->read( part.data(), kFrames );
            runner.check( std::equal( part.begin(), part.end(), whole.end() - static_cast<std::ptrdiff_t>( part.size() ) ),
                          "an interrupted piece goes on exactly at its place" );
            music->seek( music->seconds() );
            music->read( part.data(), kFrames );
            runner.check( peak( part ) < 0.05F, "after its end there is silence" );
        }

        void testMixer( TestRunner& runner )
        {
            const Sound        loud  = constantSound( 0.5F, 4000 );
            const Sound        quiet = constantSound( 0.5F, 4000 );
            Mixer              mixer;
            std::vector<float> samples( 2 * 1000 );
            mixer.play( loud, SoundBus::Effects, 1.0F, 1.0F );
            mixer.mix( samples.data(), 1000 );
            runner.check( samples[ 0 ] == 0.0F && samples[ 1 ] == 0.5F, "a sound from the right is only on the right" );
            for( int i = 0; i < 3; ++i )
                mixer.mix( samples.data(), 1000 );
            runner.check( mixer.voiceCount() == 0, "a sound ends by itself" );

            for( std::size_t i = 0; i < Mixer::kMaximumVoices; ++i )
                mixer.play( loud, SoundBus::Effects, 1.0F );
            mixer.mix( samples.data(), 1000 );
            runner.check( peak( samples ) <= 1.0F, "many sounds at once do not exceed the limit" );
            mixer.play( quiet, SoundBus::Effects, 0.1F );
            runner.check( mixer.voiceCount() == Mixer::kMaximumVoices, "there is a limit for sounds at the same time" );

            mixer.stop( SoundBus::Effects );
            for( int i = 0; i < 2; ++i )
                mixer.mix( samples.data(), 1000 );
            runner.check( mixer.voiceCount() == 0, "stopped sounds end quickly" );

            Mixer silent;
            silent.setVolumes( { 1.0F, 1.0F, 0.0F } );
            silent.play( loud, SoundBus::Effects, 1.0F );
            for( int i = 0; i < 3; ++i )
                silent.mix( samples.data(), 1000 );
            runner.check( peak( samples ) < 0.1F, "the volume of the effects applies to them" );
            silent.play( loud, SoundBus::Music, 1.0F );
            silent.mix( samples.data(), 1000 );
            runner.check( peak( samples ) > 0.4F, "but not to music" );
        }

        void testMood( TestRunner& runner )
        {
            MatchMood  mood;
            const auto pass = [ & ]( double seconds, const std::vector<Shot>& shots ) {
                for( double time = 0.0; time < seconds; time += kFrameSeconds )
                {
                    mood.noticeShots( shots, kPlayer );
                    mood.update( kFrameSeconds );
                }
            };
            const std::vector<Shot> battle{ { {}, {}, kPlayer, kOpponent } };
            const std::vector<Shot> raid{ { {}, {}, kOpponent, kPlayer } };
            pass( 1.0, {} );
            runner.check( mood.mood() == MusicMood::Peace, "a match begins in peace" );
            pass( kFightSeconds * 2.0, { { {}, {}, kOpponent, kOpponent + 1 } } );
            runner.check( mood.mood() == MusicMood::Peace, "fights of others do not count" );
            for( int i = 0; i < 5; ++i )
            {
                pass( kFightSeconds * 0.5, battle );
                pass( kFightGapSeconds + 1.0, {} );
            }
            runner.check( mood.mood() == MusicMood::Peace, "short exchanges of fire leave the music alone" );
            pass( kFightSeconds + 1.0, raid );
            runner.check( mood.mood() == MusicMood::Battle, "a longer fight changes it" );
            pass( kMinimumBattleSeconds - 5.0, {} );
            runner.check( mood.mood() == MusicMood::Battle, "battle music does not stop after a moment" );
            pass( 1.0, battle );
            pass( kBattleMemorySeconds - 5.0, {} );
            runner.check( mood.mood() == MusicMood::Battle, "another shot makes it last longer" );
            pass( 10.0, {} );
            runner.check( mood.mood() == MusicMood::Peace, "but it ends after the fight" );
            pass( kFightSeconds * 2.0, battle );
            runner.check( mood.mood() == MusicMood::Peace, "the next fight does not change it back at once" );
            pass( kMinimumPeaceSeconds, battle );
            runner.check( mood.mood() == MusicMood::Battle, "but a lasting one does after a while" );
        }

        void testMusicDirector( TestRunner& runner )
        {
            const auto lengthOf = []( const MusicChange& change ) {
                return musicFiles()[ static_cast<std::size_t>( *change.mTrack ) ].mSeconds;
            };
            MusicDirector director;
            const auto    menu = director.update( MusicMood::Menu, 0.0 );
            runner.check( menu && menu->mTrack && !director.update( MusicMood::Menu, 60.0 ), "the menu has music" );

            const auto peace = director.update( MusicMood::Peace, kFrameSeconds );
            runner.check( peace && peace->mTrack && peace->mTrack != menu->mTrack, "a match has other music" );
            const double length = lengthOf( *peace );
            runner.check( !director.update( MusicMood::Peace, length * 0.5 ), "the music goes on while nothing changes" );
            const auto battle = director.update( MusicMood::Battle, kFrameSeconds );
            runner.check( battle && battle->mTrack != peace->mTrack && battle->mStartSeconds == 0.0, "a battle has its own piece" );
            const auto resumed = director.update( MusicMood::Peace, kMinimumBattleSeconds );
            runner.check( resumed && resumed->mTrack == peace->mTrack && std::abs( resumed->mStartSeconds - length * 0.5 ) < 1.0,
                          "afterwards the calm piece goes on where it was" );
            runner.check( !director.update( MusicMood::Peace, length * 0.5 ), "a pause follows its end" );
            const auto second = director.update( MusicMood::Peace, kMusicPauseSeconds );
            runner.check( second && second->mTrack != peace->mTrack && second->mStartSeconds == 0.0, "and then the next piece" );
            if( !second )
                return;

            director.update( MusicMood::Peace, lengthOf( *second ) - 5.0 );
            const auto otherBattle = director.update( MusicMood::Battle, kFrameSeconds );
            runner.check( otherBattle->mTrack != battle->mTrack, "the next battle has another piece" );
            runner.check( director.update( MusicMood::Battle, lengthOf( *otherBattle ) ).has_value(),
                          "a long one goes on without a pause" );
            runner.check( director.update( MusicMood::Peace, kFrameSeconds )->mTrack != second->mTrack,
                          "a piece that was almost over does not return" );
            const auto silence = director.update( MusicMood::Silence, kFrameSeconds );
            runner.check( silence && !silence->mTrack && !director.update( MusicMood::Silence, 1000.0 ), "silence stays silent" );
        }

        void testShipVoices( TestRunner& runner )
        {
            TestMatch  match;
            ShipVoices voices;
            const auto lengthOf = []( const VoiceLine& ) { return 1.0; };
            const Vec2 place{ 5000.0, 5000.0 };
            const auto add  = [ & ]( std::uint32_t factionId, ShipType type ) { return match.addShip( factionId, type, place ); };
            const auto hear = [ & ] {
                std::vector<VoiceLine> lines;
                // Long enough for all of them and for the next order.
                for( double time = 0.0; time < 3.0; time += kFrameSeconds )
                {
                    for( const VoiceRequest& request : voices.update( kFrameSeconds, lengthOf ) )
                        lines.push_back( request.mLine );
                }
                return lines;
            };
            const auto order = [ & ]( const GameCommand& command ) {
                voices.answer( match.mWorld, command );
                return hear();
            };
            const std::uint32_t scout = add( kPlayer, ShipType::Scout );

            std::set<int> lines;
            int           voice       = -1;
            bool          isSameVoice = true;
            for( int i = 0; i < lineCount( ShipType::Scout, VoiceOrder::Move ); ++i )
            {
                const std::vector<VoiceLine> heard = order( MoveShips{ kPlayer, { scout }, place } );
                runner.check( heard.size() == 1 && heard[ 0 ].mShipType == ShipType::Scout && heard[ 0 ].mOrder == VoiceOrder::Move,
                              "a single ship answers once" );
                if( heard.empty() )
                    return;
                lines.insert( heard[ 0 ].mLine );
                isSameVoice = isSameVoice && ( voice < 0 || voice == heard[ 0 ].mVoice );
                voice       = heard[ 0 ].mVoice;
            }
            runner.check( static_cast<int>( lines.size() ) == lineCount( ShipType::Scout, VoiceOrder::Move ),
                          "every line is heard before one is repeated" );
            runner.check( isSameVoice, "a ship keeps its voice" );

            std::vector<std::uint32_t> fighters;
            for( const std::size_t answers : { 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3 } )
            {
                fighters.push_back( add( kPlayer, ShipType::Fighter ) );
                runner.check( order( MoveShips{ kPlayer, fighters, place } ).size() == answers,
                              "one ship answers alone, two of a group, and three from six ships on" );
            }
            runner.check( order( AttackPlanet{ kPlayer, { fighters[ 0 ], scout }, match.homeworld( kOpponent ).mId } ).size() == 1,
                          "ships that do not follow the order do not count" );
            const std::vector<VoiceLine> wing = order( MoveShips{ kPlayer, fighters, place } );
            runner.check( std::ranges::adjacent_find( wing, {}, &VoiceLine::mVoice ) == wing.end(), "the speakers take turns" );
            std::vector<std::uint32_t> fleet = fighters;
            fleet.push_back( add( kPlayer, ShipType::Battleship ) );
            fleet.push_back( scout );
            const std::vector<VoiceLine> answers = order( MoveShips{ kPlayer, fleet, place } );
            const auto                   hasType = []( const std::vector<VoiceLine>& heard, ShipType type ) {
                return std::ranges::find( heard, type, &VoiceLine::mShipType ) != heard.end();
            };
            runner.check( answers.size() == answerCount( fleet.size() ), "a mixed group has as many answers" );
            runner.check( hasType( answers, ShipType::Fighter ) && hasType( answers, ShipType::Scout ), "every type of a group is heard" );
            runner.check( answers.front().mShipType == ShipType::Battleship, "the most valuable ship leads" );
            const std::vector<VoiceLine> attack = order( AttackPlanet{ kPlayer, fleet, match.homeworld( kOpponent ).mId } );
            runner.check( attack.size() == 3 && !hasType( attack, ShipType::Scout )
                          && std::ranges::all_of( attack, []( const VoiceLine& line ) { return line.mOrder == VoiceOrder::Attack; } ),
                          "only armed ships answer an attack" );

            runner.check( order( MoveShips{ kPlayer, { add( kOpponent, ShipType::Fighter ) }, place } ).empty(),
                          "ships of others are silent" );

            const std::uint32_t colony = add( kPlayer, ShipType::ColonyShip );
            voices.answer( match.mWorld, MoveShips{ kPlayer, { scout, colony }, place } );
            const std::vector<VoiceLine> settlers = order( ColonizePlanet{ kPlayer, colony, 1 } );
            runner.check( settlers.size() == 2 && settlers[ 0 ].mOrder == VoiceOrder::Colonize && settlers[ 1 ].mShipType == ShipType::Scout,
                          "the colony ship answers first, and only once" );

            voices.answer( match.mWorld, MoveShips{ kPlayer, fighters, place } );
            runner.check( !voices.interrupts(), "nobody is interrupted after the others have finished" );
            const std::vector<VoiceRequest> first = voices.update( 0.0, lengthOf );
            runner.check( first.size() == 1 && first[ 0 ].mPan == 0.0F, "one ship leads" );
            const std::vector<VoiceRequest> others = voices.update( kAnswerOffsetSeconds, lengthOf );
            runner.check( others.size() == 1 && others[ 0 ].mGain < first[ 0 ].mGain && others[ 0 ].mPan != 0.0F,
                          "the others follow right away, but in the background" );
            voices.answer( match.mWorld, MoveShips{ kPlayer, fighters, place } );
            runner.check( !voices.interrupts(), "the same order is not answered twice at the same time" );
            voices.answer( match.mWorld, MoveShips{ kPlayer, { scout }, place } );
            runner.check( voices.interrupts(), "another order interrupts the answers" );
            const std::vector<VoiceRequest> next = voices.update( 0.0, lengthOf );
            runner.check( next.size() == 1 && next[ 0 ].mLine.mShipType == ShipType::Scout && hear().empty(), "and replaces them" );
        }

        // With the real lengths, for groups of every size and type.
        void testVoiceTimes( TestRunner& runner )
        {
            constexpr double              kStep = 0.01;
            std::map<std::string, double> lengths;
            for( const VoiceLine& line : voiceLines() )
                lengths[ voiceFile( line ) ] = decodeSound( readSoundFile( soundPath( voiceFile( line ).c_str() ) ) )->seconds();
            const auto lengthOf = [ & ]( const VoiceLine& line ) { return lengths.at( voiceFile( line ) ); };

            TestMatch  match;
            ShipVoices voices;
            double     latest = 0.0;
            for( const ShipType type :
                 { ShipType::Scout, ShipType::ColonyShip, ShipType::Fighter, ShipType::Battleship, ShipType::Bomber, ShipType::Destroyer } )
            {
                std::vector<std::uint32_t> group;
                while( group.size() < 6 )
                {
                    group.push_back( match.addShip( kPlayer, type, {} ) );
                    for( int round = 0; round < 10; ++round )
                    {
                        voices.answer( match.mWorld, round % 2 == 0 ? GameCommand{ MoveShips{ kPlayer, group, {} } }
                                                                    : GameCommand{ AttackPlanet{ kPlayer, group, 1 } } );
                        for( int i = 0; i < 300; ++i )
                        {
                            for( const VoiceRequest& request : voices.update( i == 0 ? 0.0 : kStep, lengthOf ) )
                                latest = std::max( latest, i * kStep + lengthOf( request.mLine ) );
                        }
                    }
                }
            }
            runner.check( latest > 0.5 && latest < 1.5, "all answers have finished in time" );
        }

        void testVoiceFiles( TestRunner& runner )
        {
            std::size_t files = 0;
            for( const auto& entry : std::filesystem::recursive_directory_iterator( soundPath( "Voices" ) ) )
                files += entry.is_regular_file() ? 1 : 0;
            runner.check( files == voiceLines().size(), "the game knows every spoken line" );
            for( const VoiceLine& line : voiceLines() )
            {
                const std::string          file  = voiceFile( line );
                const std::optional<Sound> sound = decodeSound( readSoundFile( soundPath( file.c_str() ) ) );
                runner.check( sound && sound->seconds() > 0.3 && sound->seconds() < 2.5, "this line is short and can be played: " + file );
                runner.check( sound && sound->mSamples[ 5000 ] == sound->mSamples[ 5001 ], "a voice comes from the middle: " + file );
            }
        }

        void testShots( TestRunner& runner )
        {
            TestMatch           match;
            const Vec2          place{ 5000.0, 5000.0 };
            const std::uint32_t own   = match.addShip( kPlayer, ShipType::Fighter, place );
            const std::uint32_t rival = match.addShip( kOpponent, ShipType::Scout, place + Vec2{ 4.0, 0.0 } );
            const CombatEvents  first = match.mRules.updateCombat( match.mWorld, 0.01 );
            const auto          shot  = std::ranges::find( first.mShots, kPlayer, &Shot::mFactionId );
            runner.check( shot != first.mShots.end() && shot->mTargetFactionId == kOpponent && !shot->mBuildingType
                          && shot->mShipType == ShipType::Fighter,
                          "the combat tells who fired at whom" );
            const auto again = match.mRules.updateCombat( match.mWorld, 0.01 ).mShots;
            runner.check( std::ranges::find( again, kPlayer, &Shot::mFactionId ) == again.end(), "a reloading ship does not fire" );
            runner.check( match.mWorld.findShip( own ) && match.mWorld.findShip( rival ), "both are still there" );

            // All weapons of the game sound different.
            std::set<SoundEffect> sounds;
            int                   weapons = 0;
            for( const ShipType type :
                 { ShipType::Scout, ShipType::ColonyShip, ShipType::Fighter, ShipType::Battleship, ShipType::Bomber, ShipType::Destroyer } )
            {
                if( !shipDefinition( type )->isArmed() )
                    continue;
                sounds.insert( shotSound( { .mShipType = type } ) );
                ++weapons;
            }
            for( int i = 0; i <= static_cast<int>( BuildingType::ShieldGenerator ); ++i )
            {
                const BuildingType        type       = static_cast<BuildingType>( i );
                const BuildingDefinition* definition = buildingDefinition( type );
                if( !definition || definition->mWeaponRange <= 0.0 )
                    continue;
                sounds.insert( shotSound( { .mBuildingType = type } ) );
                ++weapons;
            }
            runner.check( static_cast<int>( sounds.size() ) == weapons, "every weapon has a sound of its own" );
        }

    } // namespace

    void testAudio( TestRunner& runner )
    {
        testBattleSounds( runner );
        testFiles( runner );
        testMixer( runner );
        testMood( runner );
        testMusicDirector( runner );
        testMusicStream( runner );
        testShipVoices( runner );
        testShots( runner );
        testVoiceFiles( runner );
        testVoiceTimes( runner );
    }

} // namespace gm::test
