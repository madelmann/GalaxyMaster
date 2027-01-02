// library includes
#include <algorithm>
#include <fstream>
#include <iterator>
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_STDIO
#include <stb_vorbis.c>
// The decoder leaves these names of its own behind.
#undef C
#undef L
#undef R

// project includes
#include "audio/SoundFile.hpp"

namespace gm
{

    MusicStream::MusicStream( stb_vorbis* decoder )
    : mDecoder( decoder )
    {
    }

    void MusicStream::Close::operator()( stb_vorbis* decoder ) const
    {
        stb_vorbis_close( decoder );
    }

    std::unique_ptr<MusicStream> MusicStream::open( const std::vector<std::uint8_t>& file )
    {
        int               error   = 0;
        stb_vorbis* const decoder = stb_vorbis_open_memory( file.data(), static_cast<int>( file.size() ), &error, nullptr );
        if( !decoder )
            return nullptr;
        std::unique_ptr<MusicStream> stream( new MusicStream( decoder ) );
        return stb_vorbis_get_info( decoder ).channels == 2 && stream->seconds() > 0.0 ? std::move( stream ) : nullptr;
    }

    void MusicStream::read( float* samples, std::size_t frames )
    {
        while( frames > 0 )
        {
            const int wanted = static_cast<int>( std::min<std::size_t>( frames, 4096 ) );
            const int got    = stb_vorbis_get_samples_float_interleaved( mDecoder.get(), 2, samples, 2 * wanted );
            if( got <= 0 )
            {
                std::fill_n( samples, 2 * frames, 0.0F );
                return;
            }
            samples += 2 * got;
            frames -= static_cast<std::size_t>( got );
        }
    }

    int MusicStream::sampleRate() const
    {
        return static_cast<int>( stb_vorbis_get_info( mDecoder.get() ).sample_rate );
    }

    double MusicStream::seconds() const
    {
        return static_cast<double>( stb_vorbis_stream_length_in_samples( mDecoder.get() ) ) / sampleRate();
    }

    void MusicStream::seek( double seconds )
    {
        stb_vorbis_seek( mDecoder.get(), static_cast<unsigned int>( std::clamp( seconds, 0.0, this->seconds() ) * sampleRate() ) );
    }

    std::optional<Sound> decodeSound( const std::vector<std::uint8_t>& file )
    {
        int         error   = 0;
        stb_vorbis* decoder = stb_vorbis_open_memory( file.data(), static_cast<int>( file.size() ), &error, nullptr );
        if( !decoder )
            return std::nullopt;
        Sound             sound;
        const std::size_t frames = stb_vorbis_stream_length_in_samples( decoder );
        const bool        isMono = stb_vorbis_get_info( decoder ).channels == 1;
        sound.mSampleRate        = static_cast<int>( stb_vorbis_get_info( decoder ).sample_rate );
        sound.mSamples.resize( 2 * frames );
        std::size_t done = 0;
        while( done < sound.mSamples.size() )
        {
            const int got = stb_vorbis_get_samples_float_interleaved( decoder, 2, sound.mSamples.data() + done,
                                                                      static_cast<int>( sound.mSamples.size() - done ) );
            if( got <= 0 )
                break;
            done += 2 * static_cast<std::size_t>( got );
        }
        stb_vorbis_close( decoder );
        sound.mSamples.resize( done );
        if( sound.mSamples.empty() )
            return std::nullopt;
        // The decoder leaves the other side silent.
        for( std::size_t i = 0; isMono && i < done; i += 2 )
            sound.mSamples[ i + 1 ] = sound.mSamples[ i ];
        return sound;
    }

    std::vector<std::uint8_t> readSoundFile( const std::filesystem::path& path )
    {
        std::ifstream file( path, std::ios::binary );
        return { std::istreambuf_iterator<char>( file ), std::istreambuf_iterator<char>() };
    }

} // namespace gm
