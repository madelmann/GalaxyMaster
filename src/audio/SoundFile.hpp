#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>

struct stb_vorbis;

namespace gm
{

    // A short sound, completely decoded.
    struct Sound
    {
        std::vector<float> mSamples; // Left and right in turn.
        int                mSampleRate{ 0 };

        std::size_t frames() const
        {
            return mSamples.size() / 2;
        }
        double seconds() const
        {
            return mSampleRate > 0 ? static_cast<double>( frames() ) / mSampleRate : 0.0;
        }
    };

    // Plays an Ogg Vorbis file once. It decodes only what is needed next, because
    // the music would take more than a hundred megabytes otherwise.
    class MusicStream
    {
     public:
        // The file has to outlive the stream. Null if it is not stereo or cannot be read.
        static std::unique_ptr<MusicStream> open( const std::vector<std::uint8_t>& file );
        // Fills the whole buffer with left and right in turn, with silence after the end.
        void   read( float* samples, std::size_t frames );
        int    sampleRate() const;
        double seconds() const;
        void   seek( double seconds );

     private:
        struct Close
        {
            void operator()( stb_vorbis* decoder ) const;
        };

        explicit MusicStream( stb_vorbis* decoder );

        std::unique_ptr<stb_vorbis, Close> mDecoder;
    };

    // Decodes a whole Ogg Vorbis file; mono becomes the same on both sides.
    std::optional<Sound> decodeSound( const std::vector<std::uint8_t>& file );
    // Empty if the file cannot be read.
    std::vector<std::uint8_t> readSoundFile( const std::filesystem::path& path );

} // namespace gm
