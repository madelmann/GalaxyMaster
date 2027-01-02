#pragma once

// library includes
#include <cstddef>
#include <memory>
#include <vector>

// project includes
#include "audio/SoundFile.hpp"

namespace gm
{

    // Which volume applies to a sound.
    enum class SoundBus
    {
        Effects,
        Music, // Also for the short melodies at the end of a match.
        Voices,
    };

    // How loud everything is, from 0 to 1.
    struct Volumes
    {
        float mMaster{ 1.0F };
        float mMusic{ 1.0F };
        float mEffects{ 1.0F };
        float mVoices{ 1.0F };
    };

    // Adds up all sounds that play at the same time. It knows nothing about the sound card.
    // The music fades from one piece to the next.
    class Mixer
    {
     public:
        static constexpr std::size_t kMaximumVoices = 32;
        static constexpr int         kSampleRate    = 44100; // That of the music.

        // Fills the buffer with the next moment, left and right in turn.
        void        mix( float* samples, std::size_t frames );
        std::size_t musicCount() const // More than one while it fades.
        {
            return mMusic.size();
        }
        // Pan goes from -1 (left) to 1 (right), and a rate of 2 plays twice as fast and high.
        // The sound has to outlive the mixer. If too many play already, it replaces the most
        // quiet one, or is left out if it is that itself.
        void play( const Sound& sound, SoundBus bus, float gain, float pan = 0.0F, double rate = 1.0 );
        // Replaces the music that plays now. Null only ends it.
        void playMusic( std::unique_ptr<MusicStream> stream, float gain, double fadeSeconds );
        void setVolumes( const Volumes& volumes );
        // Ends all sounds of this kind quickly, but without a click. Not for the music itself.
        void        stop( SoundBus bus );
        std::size_t voiceCount() const
        {
            return mVoices.size();
        }

     private:
        struct Music
        {
            std::unique_ptr<MusicStream> mStream;
            float                        mGain{ 1.0F };
            float                        mLevel{ 0.0F }; // Of the fade, from 0 to 1.
            float                        mStep{ 0.0F };  // Its change per frame.
        };

        struct Voice
        {
            const Sound* mSound{ nullptr };
            SoundBus     mBus{ SoundBus::Effects };
            float        mLeft{ 1.0F };
            float        mRight{ 1.0F };
            double       mPosition{ 0.0 }; // In frames of the sound.
            double       mStep{ 1.0 };
            float        mLevel{ 1.0F };
            bool         mIsEnding{ false };

            float loudness() const;
        };

        std::vector<float> mBuffer; // For one piece of music.
        std::vector<Music> mMusic;
        std::vector<Voice> mVoices;
        Volumes            mVolumes; // As they are now; they follow the wanted ones without a crackle.
        Volumes            mWantedVolumes;
    };

} // namespace gm
