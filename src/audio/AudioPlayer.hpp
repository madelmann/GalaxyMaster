#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

// project includes
#include "audio/BattleSounds.hpp"
#include "audio/Mixer.hpp"
#include "audio/MusicDirector.hpp"
#include "audio/ShipVoices.hpp"
#include "audio/SoundLibrary.hpp"

namespace gm
{

    // Owns the sound card and the loaded files. SDL asks for the next samples in a thread of
    // its own, so the mixer is only touched while the stream is locked. Without a sound
    // card, or with files missing, the game goes on silently.
    class AudioPlayer
    {
     public:
        AudioPlayer()                                = default;
        AudioPlayer( const AudioPlayer& )            = delete;
        AudioPlayer& operator=( const AudioPlayer& ) = delete;
        ~AudioPlayer();

        // The folder is data/Sounds.
        void initialize( const std::filesystem::path& folder );
        void play( const SoundRequest& request );
        // The short melody at the end of a match, as loud as the music.
        void playMelody( SoundEffect melody );
        void playMusic( const MusicChange& change );
        void playVoice( const VoiceRequest& request );
        void setVolumes( const Volumes& volumes );
        void shutdown();
        void stopVoices();
        // How long this line takes, or 0 if it is not loaded.
        double voiceSeconds( const VoiceLine& line ) const;

     private:
        struct LoadedSound
        {
            Sound mSound;
            float mGain{ 1.0F };
        };

        struct LoadedEffect
        {
            std::vector<LoadedSound> mSounds;
            std::size_t              mNext{ 0 };
        };

        static void SDLCALL fillStream( void* player, SDL_AudioStream* stream, int additionalBytes, int totalBytes );

        void load( const std::filesystem::path& folder );
        void play( SoundEffect effect, SoundBus bus, float gain, float pan, double rate );

        std::vector<float>                                      mBuffer; // Only used by SDL's thread.
        std::array<LoadedEffect, kSoundEffectCount>             mEffects;
        Mixer                                                   mMixer;
        std::array<std::vector<std::uint8_t>, kMusicTrackCount> mMusicFiles;        // Still compressed.
        std::map<std::string, Sound>                            mVoices;            // By file.
        SDL_AudioStream*                                        mStream{ nullptr }; // Null without a sound card.
    };

} // namespace gm
