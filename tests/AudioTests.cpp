// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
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

        void testLoop( TestRunner& runner )
        {
            const std::vector<std::uint8_t>    bytes  = readSoundFile( soundPath( musicFiles()[ 2 ].mFile ) );
            const std::unique_ptr<MusicStream> music  = MusicStream::open( bytes );
            const std::size_t                  frames = static_cast<std::size_t>( std::llround( music->seconds() * music->sampleRate() ) );
            std::vector<float>                 first( 2 * frames );
            std::vector<float>                 second( 2 * 48000 );
            music->read( first.data(), frames );
            music->read( second.data(), second.size() / 2 );
            runner.check( std::equal( second.begin(), second.end(), first.begin() ), "the music starts again without a gap" );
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
            TestMatch match;
            match.setRelation( kPlayer, kOpponent, Attitude::Neutral );
            MatchMood  mood;
            const Vec2 home = match.homeworld( kPlayer ).mPosition;
            const auto pass = [ & ]( double seconds, const std::vector<Shot>& shots ) {
                for( double time = 0.0; time < seconds; time += kFrameSeconds )
                {
                    mood.noticeShots( shots, kPlayer );
                    mood.update( match.mWorld, kPlayer, kFrameSeconds );
                }
            };
            const std::vector<Shot> battle{ { home, home, kPlayer, kOpponent } };
            const std::vector<Shot> raid{ { home, home, kOpponent, kPlayer, true } };
            pass( 1.0, {} );
            runner.check( mood.mood() == MusicMood::Peace, "a match begins in peace" );
            pass( kFightSeconds * 0.5, battle );
            runner.check( mood.mood() == MusicMood::Peace, "a few shots are no battle" );
            pass( kFightSeconds, battle );
            runner.check( mood.mood() == MusicMood::Battle, "a longer fight is one" );
            pass( kFightSeconds + 1.0, raid );
            runner.check( mood.mood() == MusicMood::Defence, "attacked buildings count more" );
            pass( kBattleMemorySeconds * 0.5, {} );
            runner.check( mood.mood() == MusicMood::Defence, "the music outlasts the last shot" );
            pass( kBattleMemorySeconds, {} );
            runner.check( mood.mood() == MusicMood::Peace, "but not for long" );
            pass( kFightSeconds * 2.0, { { home, home, kOpponent, match.neutralFaction() } } );
            runner.check( mood.mood() == MusicMood::Peace, "fights of others do not count" );

            match.setRelation( kPlayer, kOpponent, Attitude::Hostile );
            match.addShip( kOpponent, ShipType::Scout, home );
            pass( 1.0, {} );
            runner.check( mood.mood() == MusicMood::Peace, "an unarmed enemy is no threat" );
            match.addShip( kOpponent, ShipType::Fighter, home );
            pass( 1.0, {} );
            runner.check( mood.mood() == MusicMood::Tension, "an enemy warship at home is one" );
        }

        void testMusicDirector( TestRunner& runner )
        {
            MusicDirector director;
            const auto    menu = director.update( MusicMood::Menu, 0.0 );
            runner.check( menu && menu->mTrack, "the menu has music" );
            runner.check( !director.update( MusicMood::Menu, 10000.0 ), "a single piece goes on without a break" );

            const auto peace = director.update( MusicMood::Peace, kFrameSeconds );
            runner.check( peace && peace->mTrack != menu->mTrack, "a match has other music" );
            runner.check( !director.update( MusicMood::Peace, kFrameSeconds ), "the music goes on while nothing changes" );
            const double length = musicFiles()[ static_cast<std::size_t>( *peace->mTrack ) ].mSeconds;
            runner.check( !director.update( MusicMood::Peace, length ), "a piece is repeated" );
            const auto second = director.update( MusicMood::Peace, length );
            runner.check( second && second->mTrack != peace->mTrack, "but another one follows after that" );

            const auto battle = director.update( MusicMood::Battle, kFrameSeconds );
            const auto calm   = director.update( MusicMood::Peace, kFrameSeconds );
            runner.check( battle && calm && battle->mFadeSeconds < calm->mFadeSeconds, "a battle begins faster than it ends" );
            const auto silence = director.update( MusicMood::Silence, kFrameSeconds );
            runner.check( silence && !silence->mTrack && !director.update( MusicMood::Silence, 1000.0 ), "silence stays silent" );
        }

        void testShots( TestRunner& runner )
        {
            TestMatch           match;
            const Vec2          place{ 5000.0, 5000.0 };
            const std::uint32_t own   = match.addShip( kPlayer, ShipType::Fighter, place );
            const std::uint32_t rival = match.addShip( kOpponent, ShipType::Scout, place + Vec2{ 4.0, 0.0 } );
            const CombatEvents  first = match.mRules.updateCombat( match.mWorld, 0.01 );
            const auto          shot  = std::ranges::find( first.mShots, kPlayer, &Shot::mFactionId );
            runner.check( shot != first.mShots.end() && shot->mTargetFactionId == kOpponent && !shot->mHitsBuilding && !shot->mBuildingType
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
        testLoop( runner );
        testMixer( runner );
        testMood( runner );
        testMusicDirector( runner );
        testShots( runner );
    }

} // namespace gm::test
