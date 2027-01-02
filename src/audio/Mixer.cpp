// library includes
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

// project includes
#include "audio/Mixer.hpp"

namespace gm
{
    namespace
    {

        // How much closer to the wanted volume each frame gets; about 20 ms for most of the way.
        constexpr float kVolumeStep = 0.001F;
        // Of a sound that is stopped; it is gone after 40 ms.
        constexpr float kEndingStep = 1.0F / ( 0.04F * Mixer::kSampleRate );

        // Leaves normal levels alone and bends the loudest moments, which would crackle otherwise.
        float limited( float sample )
        {
            constexpr float kKnee = 0.8F;
            const float     size  = std::abs( sample );
            if( size <= kKnee )
                return sample;
            return std::copysign( kKnee + ( 1.0F - kKnee ) * std::tanh( ( size - kKnee ) / ( 1.0F - kKnee ) ), sample );
        }

        float& volumeOf( Volumes& volumes, SoundBus bus )
        {
            switch( bus )
            {
                case SoundBus::Music: return volumes.mMusic;
                case SoundBus::Voices: return volumes.mVoices;
                case SoundBus::Effects: break;
            }
            return volumes.mEffects;
        }

    } // namespace

    void Mixer::mix( float* samples, std::size_t frames )
    {
        std::fill_n( samples, 2 * frames, 0.0F );
        // All sounds use the same course of the volume, so each starts from here again.
        const Volumes start    = mVolumes;
        const auto    approach = []( float& volume, float wanted ) { volume += ( wanted - volume ) * kVolumeStep; };

        for( Music& music : mMusic )
        {
            mBuffer.resize( 2 * frames );
            music.mStream->read( mBuffer.data(), frames );
            Volumes volumes = start;
            for( std::size_t i = 0; i < frames; ++i )
            {
                approach( volumes.mMusic, mWantedVolumes.mMusic );
                music.mLevel = std::clamp( music.mLevel + music.mStep, 0.0F, 1.0F );
                // The sine keeps the sum of two pieces about equally loud.
                const float gain = music.mGain * volumes.mMusic * std::sin( music.mLevel * std::numbers::pi_v<float> * 0.5F );
                samples[ 2 * i ] += mBuffer[ 2 * i ] * gain;
                samples[ 2 * i + 1 ] += mBuffer[ 2 * i + 1 ] * gain;
            }
        }
        std::erase_if( mMusic, []( const Music& music ) { return music.mStep < 0.0F && music.mLevel <= 0.0F; } );

        for( Voice& voice : mVoices )
        {
            const std::vector<float>& source  = voice.mSound->mSamples;
            const std::size_t         last    = voice.mSound->frames() - 1;
            Volumes                   volumes = start;
            float&                    volume  = volumeOf( volumes, voice.mBus );
            const float               wanted  = volumeOf( mWantedVolumes, voice.mBus );
            for( std::size_t i = 0; i < frames; ++i )
            {
                approach( volume, wanted );
                const std::size_t frame = static_cast<std::size_t>( voice.mPosition );
                if( frame >= last )
                    break;
                const float share = static_cast<float>( voice.mPosition - static_cast<double>( frame ) );
                const float gain  = volume * voice.mLevel;
                samples[ 2 * i ] += std::lerp( source[ 2 * frame ], source[ 2 * frame + 2 ], share ) * voice.mLeft * gain;
                samples[ 2 * i + 1 ] += std::lerp( source[ 2 * frame + 1 ], source[ 2 * frame + 3 ], share ) * voice.mRight * gain;
                voice.mPosition += voice.mStep;
                if( voice.mIsEnding )
                    voice.mLevel = std::max( voice.mLevel - kEndingStep, 0.0F );
            }
        }
        std::erase_if( mVoices, []( const Voice& voice ) {
            return voice.mLevel <= 0.0F || voice.mPosition >= static_cast<double>( voice.mSound->frames() - 1 );
        } );

        for( std::size_t i = 0; i < frames; ++i )
        {
            approach( mVolumes.mMaster, mWantedVolumes.mMaster );
            approach( mVolumes.mMusic, mWantedVolumes.mMusic );
            approach( mVolumes.mEffects, mWantedVolumes.mEffects );
            approach( mVolumes.mVoices, mWantedVolumes.mVoices );
            samples[ 2 * i ]     = limited( samples[ 2 * i ] * mVolumes.mMaster );
            samples[ 2 * i + 1 ] = limited( samples[ 2 * i + 1 ] * mVolumes.mMaster );
        }
    }

    void Mixer::play( const Sound& sound, SoundBus bus, float gain, float pan, double rate )
    {
        if( sound.frames() < 2 || gain <= 0.0F || rate <= 0.0 )
            return;
        // In the middle both sides play with the full gain.
        const float side = std::clamp( pan, -1.0F, 1.0F );
        const Voice voice{ &sound,
                           bus,
                           gain * std::min( 1.0F - side, 1.0F ),
                           gain * std::min( 1.0F + side, 1.0F ),
                           0.0,
                           rate * sound.mSampleRate / kSampleRate };
        if( mVoices.size() < kMaximumVoices )
        {
            mVoices.push_back( voice );
            return;
        }
        const auto quietest = std::ranges::min_element( mVoices, {}, &Voice::loudness );
        if( quietest->loudness() < voice.loudness() )
            *quietest = voice;
    }

    void Mixer::playMusic( std::unique_ptr<MusicStream> stream, float gain, double fadeSeconds )
    {
        const float step = 1.0F / static_cast<float>( std::max( fadeSeconds, 0.01 ) * kSampleRate );
        for( Music& music : mMusic )
            music.mStep = -step;
        if( stream )
            mMusic.push_back( { std::move( stream ), gain, 0.0F, step } );
    }

    void Mixer::setVolumes( const Volumes& volumes )
    {
        mWantedVolumes = volumes;
    }

    void Mixer::stop( SoundBus bus )
    {
        for( Voice& voice : mVoices )
            voice.mIsEnding = voice.mIsEnding || voice.mBus == bus;
    }

    float Mixer::Voice::loudness() const
    {
        return std::max( mLeft, mRight );
    }

} // namespace gm
