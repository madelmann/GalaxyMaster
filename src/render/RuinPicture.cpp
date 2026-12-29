// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// project includes
#include "render/RuinPicture.hpp"

namespace gm
{
    namespace
    {

        // The same number between 0 and 1 for the same place.
        float noiseAt( int x, int y, std::uint32_t seed )
        {
            std::uint32_t value = static_cast<std::uint32_t>( x ) * 73856093U ^ static_cast<std::uint32_t>( y ) * 19349663U ^ seed;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            return static_cast<float>( ( value ^ ( value >> 16U ) ) & 0xFFFFU ) / 65535.0F;
        }

        // Changes gradually over this many pixels.
        float smoothNoise( float x, float y, float size, std::uint32_t seed )
        {
            const float column = std::floor( x / size );
            const float row    = std::floor( y / size );
            const float shareX = x / size - column;
            const float shareY = y / size - row;
            const int   left   = static_cast<int>( column );
            const int   top    = static_cast<int>( row );
            return std::lerp( std::lerp( noiseAt( left, top, seed ), noiseAt( left + 1, top, seed ), shareX ),
                              std::lerp( noiseAt( left, top + 1, seed ), noiseAt( left + 1, top + 1, seed ), shareX ), shareY );
        }

        constexpr int kBlockSize = 3; // Broken edges are as coarse as the pictures.

        // What happens to a small square of the picture.
        struct Block
        {
            bool  mIsGone{ false };
            bool  mIsBurnt{ false };
            bool  mIsPile{ false }; // Rubble lies here where the building is gone.
            float mLight{ 1.0F };
            float mRubbleLight{ 1.0F };
        };

        Block blockAt( int column, int row, float width, float height )
        {
            const float x     = static_cast<float>( column * kBlockSize );
            const float y     = static_cast<float>( row * kBlockSize );
            const float rough = noiseAt( column, row, 7 );

            // The higher, the less is left standing.
            const float raised = 1.0F - y / height;
            const float solid  = 0.62F * smoothNoise( x, y, width * 0.14F, 1 ) + 0.38F * smoothNoise( x, 0.0F, width * 0.09F, 2 )
                                + 0.06F * rough;
            // Pieces of the fallen part lie in front.
            const float middle = std::abs( x / width - 0.5F ) * 2.0F;
            const float pile   = 0.2F * ( 1.0F - middle * middle ) * ( 0.4F + smoothNoise( x, 0.0F, width * 0.08F, 3 ) );

            Block block;
            block.mIsGone      = solid < raised * 1.25F - 0.22F;
            block.mIsBurnt     = solid < raised * 1.25F - 0.10F;
            block.mIsPile      = raised < pile && rough > 0.25F;
            block.mRubbleLight = ( 0.4F + 0.35F * smoothNoise( x, y, width * 0.1F, 4 ) ) * ( 0.85F + 0.3F * rough );
            block.mLight       = block.mIsBurnt ? 0.28F * ( 0.85F + 0.3F * rough ) : block.mRubbleLight;
            return block;
        }

    } // namespace

    void ruinPicture( std::span<std::uint8_t> pixels, std::size_t pitch, int width, int height, int levels )
    {
        const int          columns = width / kBlockSize + 1;
        std::vector<Block> blocks;
        for( int row = 0; row <= height / kBlockSize; ++row )
        {
            for( int column = 0; column < columns; ++column )
                blocks.push_back( blockAt( column, row, static_cast<float>( width ), static_cast<float>( height ) ) );
        }

        const std::vector<std::uint8_t> source( pixels.begin(), pixels.end() );
        std::size_t                     firstRow = 0;
        for( int level = 0; level < levels; ++level )
        {
            const int levelWidth  = width >> level;
            const int levelHeight = height >> level;
            for( int y = 0; y < levelHeight; ++y )
            {
                for( int x = 0; x < levelWidth; ++x )
                {
                    // Every size decides by the place in the full one, so that all look alike.
                    const int    half   = ( 1 << level ) / 2;
                    const Block& block  = blocks[ static_cast<std::size_t>( ( ( y << level ) + half ) / kBlockSize * columns
                                                                            + ( ( x << level ) + half ) / kBlockSize ) ];
                    const auto   offset = [ & ]( int row ) {
                        return ( firstRow + static_cast<std::size_t>( row ) ) * pitch + static_cast<std::size_t>( x ) * 4;
                    };
                    const std::size_t target = offset( y );
                    std::size_t       from   = target;
                    float             light  = block.mLight;
                    if( block.mIsGone || source[ target + 3 ] == 0 )
                    {
                        from  = offset( std::max( y - levelHeight / 3, 0 ) );
                        light = block.mRubbleLight;
                        if( !block.mIsPile || source[ from + 3 ] == 0 )
                        {
                            pixels[ target + 3 ] = 0;
                            continue;
                        }
                    }

                    const std::array<float, 3> color{ static_cast<float>( source[ from ] ), static_cast<float>( source[ from + 1 ] ),
                                                      static_cast<float>( source[ from + 2 ] ) };
                    const float                grey = color[ 0 ] * 0.3F + color[ 1 ] * 0.59F + color[ 2 ] * 0.11F;
                    // Ash is slightly warm.
                    constexpr std::array<float, 3> kTint{ 1.08F, 0.98F, 0.88F };
                    for( std::size_t channel = 0; channel < 3; ++channel )
                    {
                        const float value          = ( grey * 0.6F + color[ channel ] * 0.4F ) * light * kTint[ channel ];
                        pixels[ target + channel ] = static_cast<std::uint8_t>( std::clamp( value, 0.0F, 255.0F ) );
                    }
                    pixels[ target + 3 ] = source[ from + 3 ];
                }
            }
            firstRow += static_cast<std::size_t>( levelHeight );
        }
    }

} // namespace gm
