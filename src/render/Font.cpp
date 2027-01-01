// Only this file contains the implementation of the library.
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION

// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stb_truetype.h>
#include <utility>

// project includes
#include "render/Font.hpp"

namespace gm
{
    namespace
    {

        // Latin-1 without its control characters.
        constexpr int kFirstCharacter = 32;
        constexpr int kLastCharacter  = 255;
        constexpr int kGlyphCount     = kLastCharacter - kFirstCharacter + 1;

        // The next character of a UTF-8 text as the index of its glyph. Moves the position on.
        std::size_t nextGlyph( std::string_view text, std::size_t& position )
        {
            const auto byte      = [ & ]( std::size_t index ) { return static_cast<unsigned char>( text[ index ] ); };
            const int  first     = byte( position++ );
            int        character = first;
            if( first >= 0x80 )
            {
                int length = 0;
                while( position < text.size() && ( byte( position ) & 0xC0 ) == 0x80 )
                {
                    character = length == 0 ? ( ( first & 0x1F ) << 6 ) | ( byte( position ) & 0x3F ) : -1;
                    ++length;
                    ++position;
                }
                // Latin-1 ends within the characters of two bytes.
                if( length != 1 || ( first & 0xE0 ) != 0xC0 )
                    character = -1;
            }
            if( character < kFirstCharacter || character > kLastCharacter )
                character = '?';
            return static_cast<std::size_t>( character - kFirstCharacter );
        }

    } // namespace

    const Font::Atlas* Font::atlas( SDL_Renderer* renderer, int pixelSize )
    {
        if( const auto it = mAtlases.find( pixelSize ); it != mAtlases.end() )
            return it->second.mTexture ? &it->second : nullptr;

        // Also remembers a failure, so that it is not tried again for every text.
        Atlas& result = mAtlases[ pixelSize ];
        if( mFile.empty() )
            return nullptr;

        // Finer steps sideways keep the spacing of the letters even.
        constexpr int                             kOversampling = 2;
        constexpr int                             kPadding      = 1;
        std::array<stbtt_packedchar, kGlyphCount> packed{};
        std::vector<unsigned char>                coverage;
        int                                       side = 128;
        for( ;; side *= 2 )
        {
            constexpr int kMaximumSide = 4096;
            if( side > kMaximumSide )
            {
                SDL_Log( "The font does not fit into a texture at %d pixels", pixelSize );
                return nullptr;
            }
            coverage.assign( static_cast<std::size_t>( side ) * static_cast<std::size_t>( side ), 0 );
            stbtt_pack_context packing;
            if( !stbtt_PackBegin( &packing, coverage.data(), side, side, 0, kPadding, nullptr ) )
                return nullptr;
            stbtt_PackSetOversampling( &packing, kOversampling, 1 );
            const bool isPacked = stbtt_PackFontRange( &packing, mFile.data(), 0, STBTT_POINT_SIZE( static_cast<float>( pixelSize ) ),
                                                       kFirstCharacter, kGlyphCount, packed.data() )
                                  != 0;
            stbtt_PackEnd( &packing );
            if( isPacked )
                break;
        }

        std::vector<Uint8> pixels;
        pixels.reserve( coverage.size() * 4 );
        for( const unsigned char alpha : coverage )
            pixels.insert( pixels.end(), { 255, 255, 255, alpha } );
        SDL_Texture* const texture = SDL_CreateTexture( renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, side, side );
        if( !texture )
        {
            SDL_Log( "Could not create a font texture: %s", SDL_GetError() );
            return nullptr;
        }
        SDL_UpdateTexture( texture, nullptr, pixels.data(), side * 4 );
        SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_BLEND );
        SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_LINEAR );

        for( int i = 0; i < kGlyphCount; ++i )
        {
            float              x = 0.0F;
            float              y = 0.0F;
            stbtt_aligned_quad quad;
            stbtt_GetPackedQuad( packed.data(), side, side, i, &x, &y, &quad, 0 );
            result.mGlyphs.push_back(
            { { quad.s0, quad.t0, quad.s1 - quad.s0, quad.t1 - quad.t0 }, { quad.x0, quad.y0, quad.x1 - quad.x0, quad.y1 - quad.y0 } } );
        }
        result.mTexture = texture;
        return &result;
    }

    float Font::capHeight( float size ) const
    {
        return mCapHeight * size;
    }

    void Font::draw( SDL_Renderer* renderer, float x, float baseline, std::string_view text, float size, float scale, SDL_Color color )
    {
        const int    pixelSize = std::max( static_cast<int>( std::lround( size * scale ) ), 1 );
        const Atlas* glyphs    = atlas( renderer, pixelSize );
        if( !glyphs || text.empty() )
            return;

        // Whole pixels of the screen keep the horizontal strokes sharp.
        float       pen  = std::round( x * scale );
        const float line = std::round( baseline * scale );

        const SDL_FColor        tint{ static_cast<float>( color.r ) / 255.0F, static_cast<float>( color.g ) / 255.0F,
                               static_cast<float>( color.b ) / 255.0F, static_cast<float>( color.a ) / 255.0F };
        std::vector<SDL_Vertex> vertices;
        std::vector<int>        indices;
        for( std::size_t position = 0; position < text.size(); )
        {
            const std::size_t index = nextGlyph( text, position );
            const Glyph&      glyph = glyphs->mGlyphs[ index ];
            const int         first = static_cast<int>( vertices.size() );
            for( const auto& [ right, down ] : { std::pair{ 0.0F, 0.0F }, { 1.0F, 0.0F }, { 1.0F, 1.0F }, { 0.0F, 1.0F } } )
            {
                const SDL_FPoint point{ ( pen + glyph.mTarget.x + right * glyph.mTarget.w ) / scale,
                                        ( line + glyph.mTarget.y + down * glyph.mTarget.h ) / scale };
                vertices.push_back(
                { point, tint, { glyph.mSource.x + right * glyph.mSource.w, glyph.mSource.y + down * glyph.mSource.h } } );
            }
            indices.insert( indices.end(), { first, first + 1, first + 2, first, first + 2, first + 3 } );
            pen += mAdvances[ index ] * size * scale;
        }
        SDL_RenderGeometry( renderer, glyphs->mTexture, vertices.data(), static_cast<int>( vertices.size() ), indices.data(),
                            static_cast<int>( indices.size() ) );
    }

    bool Font::load( const std::string& path )
    {
        unload();
        std::size_t length = 0;
        void* const data   = SDL_LoadFile( path.c_str(), &length );
        if( !data )
        {
            SDL_Log( "Could not load font %s: %s", path.c_str(), SDL_GetError() );
            return false;
        }
        const auto* const bytes = static_cast<const unsigned char*>( data );
        mFile.assign( bytes, bytes + length );
        SDL_free( data );

        stbtt_fontinfo info;
        if( !stbtt_InitFont( &info, mFile.data(), stbtt_GetFontOffsetForIndex( mFile.data(), 0 ) ) )
        {
            SDL_Log( "Could not read font %s", path.c_str() );
            unload();
            return false;
        }
        const float scale = stbtt_ScaleForMappingEmToPixels( &info, 1.0F );
        for( int character = kFirstCharacter; character <= kLastCharacter; ++character )
        {
            int advance = 0;
            stbtt_GetCodepointHMetrics( &info, character, &advance, nullptr );
            mAdvances.push_back( static_cast<float>( advance ) * scale );
        }
        int left   = 0;
        int bottom = 0;
        int right  = 0;
        int top    = 0;
        stbtt_GetCodepointBox( &info, 'H', &left, &bottom, &right, &top );
        mCapHeight = static_cast<float>( top ) * scale;
        return true;
    }

    void Font::unload()
    {
        for( const auto& [ pixelSize, glyphs ] : mAtlases )
        {
            (void)pixelSize;
            if( glyphs.mTexture )
                SDL_DestroyTexture( glyphs.mTexture );
        }
        mAdvances.clear();
        mAtlases.clear();
        mCapHeight = 0.0F;
        mFile.clear();
    }

    float Font::width( std::string_view text, float size ) const
    {
        float total = 0.0F;
        for( std::size_t position = 0; position < text.size(); )
        {
            const std::size_t index = nextGlyph( text, position );
            total += index < mAdvances.size() ? mAdvances[ index ] * size : 0.0F;
        }
        return total;
    }

} // namespace gm
