// library includes
#include <algorithm>
#include <optional>
#include <utility>

// project includes
#include "audio/AudioPlayer.hpp"

namespace gm
{
    namespace
    {

        // Keeps SDL's thread out of the mixer for a moment.
        class StreamLock
        {
         public:
            explicit StreamLock( SDL_AudioStream* stream )
            : mStream( stream )
            {
                SDL_LockAudioStream( mStream );
            }
            StreamLock( const StreamLock& )            = delete;
            StreamLock& operator=( const StreamLock& ) = delete;
            ~StreamLock()
            {
                SDL_UnlockAudioStream( mStream );
            }

         private:
            SDL_AudioStream* mStream;
        };

    } // namespace

    AudioPlayer::~AudioPlayer()
    {
        shutdown();
    }

    void SDLCALL AudioPlayer::fillStream( void* player, SDL_AudioStream* stream, int additionalBytes, int )
    {
        constexpr std::size_t kFrameBytes = 2 * sizeof( float );
        constexpr std::size_t kMaxFrames  = 1024;

        AudioPlayer& self   = *static_cast<AudioPlayer*>( player );
        std::size_t  frames = ( static_cast<std::size_t>( std::max( additionalBytes, 0 ) ) + kFrameBytes - 1 ) / kFrameBytes;
        self.mBuffer.resize( 2 * kMaxFrames );
        while( frames > 0 )
        {
            const std::size_t part = std::min( frames, kMaxFrames );
            self.mMixer.mix( self.mBuffer.data(), part );
            SDL_PutAudioStreamData( stream, self.mBuffer.data(), static_cast<int>( part * kFrameBytes ) );
            frames -= part;
        }
    }

    void AudioPlayer::initialize( const std::filesystem::path& folder )
    {
        if( !SDL_InitSubSystem( SDL_INIT_AUDIO ) )
        {
            SDL_Log( "No sound: %s", SDL_GetError() );
            return;
        }
        const SDL_AudioSpec spec{ SDL_AUDIO_F32, 2, Mixer::kSampleRate };
        mStream = SDL_OpenAudioDeviceStream( SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &AudioPlayer::fillStream, this );
        if( !mStream )
        {
            SDL_Log( "No sound: %s", SDL_GetError() );
            SDL_QuitSubSystem( SDL_INIT_AUDIO );
            return;
        }
        load( folder );
        // The stream is silent until then.
        SDL_ResumeAudioStreamDevice( mStream );
    }

    void AudioPlayer::load( const std::filesystem::path& folder )
    {
        for( const SoundEffectFile& file : soundEffectFiles() )
        {
            std::optional<Sound> sound = decodeSound( readSoundFile( folder / file.mFile ) );
            if( sound )
                mEffects[ static_cast<std::size_t>( file.mEffect ) ].mSounds.push_back( { std::move( *sound ), file.mGain } );
            else
                SDL_Log( "Sound not loaded: %s", file.mFile );
        }
        for( const MusicFile& file : musicFiles() )
        {
            std::vector<std::uint8_t>& music = mMusicFiles[ static_cast<std::size_t>( file.mTrack ) ];
            music                            = readSoundFile( folder / file.mFile );
            if( music.empty() )
                SDL_Log( "Music not loaded: %s", file.mFile );
        }
        for( const VoiceLine& line : voiceLines() )
        {
            const std::string    file  = voiceFile( line );
            std::optional<Sound> sound = decodeSound( readSoundFile( folder / file ) );
            if( sound )
                mVoices.emplace( file, std::move( *sound ) );
            else
                SDL_Log( "Voice not loaded: %s", file.c_str() );
        }
    }

    void AudioPlayer::play( const SoundRequest& request )
    {
        play( request.mEffect, SoundBus::Effects, request.mGain, request.mPan, request.mRate );
    }

    void AudioPlayer::play( SoundEffect effect, SoundBus bus, float gain, float pan, double rate )
    {
        LoadedEffect& loaded = mEffects[ static_cast<std::size_t>( effect ) ];
        if( !mStream || loaded.mSounds.empty() )
            return;
        const LoadedSound& sound = loaded.mSounds[ loaded.mNext ];
        loaded.mNext             = ( loaded.mNext + 1 ) % loaded.mSounds.size();
        const StreamLock lock( mStream );
        mMixer.play( sound.mSound, bus, gain * sound.mGain, pan, rate );
    }

    void AudioPlayer::playMelody( SoundEffect melody )
    {
        play( melody, SoundBus::Music, 1.0F, 0.0F, 1.0 );
    }

    void AudioPlayer::playMusic( const MusicChange& change )
    {
        if( !mStream )
            return;
        std::unique_ptr<MusicStream> music;
        float                        gain = 0.0F;
        if( change.mTrack )
        {
            const std::size_t index = static_cast<std::size_t>( *change.mTrack );
            music                   = MusicStream::open( mMusicFiles[ index ] );
            gain                    = musicFiles()[ index ].mGain;
            if( music && change.mStartSeconds > 0.0 )
                music->seek( change.mStartSeconds );
        }
        const StreamLock lock( mStream );
        mMixer.playMusic( std::move( music ), gain, change.mFadeSeconds );
    }

    void AudioPlayer::playVoice( const VoiceRequest& request )
    {
        const auto it = mVoices.find( voiceFile( request.mLine ) );
        if( !mStream || it == mVoices.end() )
            return;
        const StreamLock lock( mStream );
        mMixer.play( it->second, SoundBus::Voices, request.mGain, request.mPan );
    }

    void AudioPlayer::setVolumes( const Volumes& volumes )
    {
        if( !mStream )
            return;
        const StreamLock lock( mStream );
        mMixer.setVolumes( volumes );
    }

    void AudioPlayer::shutdown()
    {
        if( !mStream )
            return;
        // Ends SDL's thread before the mixer and the files are gone.
        SDL_DestroyAudioStream( mStream );
        mStream = nullptr;
        SDL_QuitSubSystem( SDL_INIT_AUDIO );
    }

    void AudioPlayer::stopVoices()
    {
        if( !mStream )
            return;
        const StreamLock lock( mStream );
        mMixer.stop( SoundBus::Voices );
    }

    double AudioPlayer::voiceSeconds( const VoiceLine& line ) const
    {
        const auto it = mVoices.find( voiceFile( line ) );
        return it == mVoices.end() ? 0.0 : it->second.seconds();
    }

} // namespace gm
