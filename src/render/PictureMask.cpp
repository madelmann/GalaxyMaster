// library includes
#include <algorithm>

// project includes
#include "render/PictureMask.hpp"

namespace gm
{

    PictureMask::PictureMask( std::span<const std::uint8_t> pixels, std::size_t pitch, int width, int height )
    : mHeight( height )
    , mVisible( static_cast<std::size_t>( width ) * static_cast<std::size_t>( height ) )
    , mWidth( width )
    {
        constexpr std::uint8_t kLowestAlpha = 64;
        for( std::size_t i = 0; i < mVisible.size(); ++i )
        {
            const std::size_t alpha = i / static_cast<std::size_t>( width ) * pitch + i % static_cast<std::size_t>( width ) * 4 + 3;
            mVisible[ i ]           = alpha < pixels.size() && pixels[ alpha ] >= kLowestAlpha;
        }
    }

    bool PictureMask::isVisibleAt( double x, double y ) const
    {
        if( mVisible.empty() || x < 0.0 || y < 0.0 || x >= 1.0 || y >= 1.0 )
            return false;
        const auto column = static_cast<std::size_t>( x * mWidth );
        const auto row    = static_cast<std::size_t>( y * mHeight );
        return mVisible[ std::min( row * static_cast<std::size_t>( mWidth ) + column, mVisible.size() - 1 ) ];
    }

} // namespace gm
