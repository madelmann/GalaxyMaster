// library includes
#include <algorithm>
#include <limits>

// project includes
#include "render/MountainSheet.hpp"

namespace gm
{

    bool isInFrontOf( const MountainPiece& piece, const SurfaceBuilding& building )
    {
        const auto stands = [ & ]( const TileOffset& offset ) {
            return building.mTileX + offset.mX == piece.mTileX && building.mTileY + offset.mY == piece.mTileY;
        };
        const float middle = static_cast<float>( building.mTileX + building.mTileY ) + building.mVisualPivotOffsetXTiles
                             + building.mVisualPivotOffsetYTiles;
        return static_cast<float>( piece.mTileX + piece.mTileY ) > middle && std::ranges::none_of( building.mFootprint, stands );
    }

    MountainSheet mountainSheet( const LandscapePicture& picture, int mapSize )
    {
        constexpr int kSheetWidth = 2048;
        constexpr int kUnit       = kPictureReduction;
        constexpr int kPadding    = 2 * kUnit; // Pieces overlap, so that no gap shows between them.

        struct Bounds
        {
            int mLeft{ std::numeric_limits<int>::max() };
            int mTop{ std::numeric_limits<int>::max() };
            int mRight{ -1 };
            int mBottom{ -1 };
        };
        std::vector<Bounds> bounds( static_cast<std::size_t>( mapSize ) * static_cast<std::size_t>( mapSize ) );
        const auto          tileAt = [ &picture ]( int x, int y ) {
            return static_cast<int>( picture.mMountainTiles[ static_cast<std::size_t>( y * picture.mWidth + x ) ] ) - 1;
        };
        for( int y = 0; y < picture.mHeight; ++y )
        {
            for( int x = 0; x < picture.mWidth; ++x )
            {
                if( tileAt( x, y ) < 0 )
                    continue;
                Bounds& tile = bounds[ static_cast<std::size_t>( tileAt( x, y ) ) ];
                tile.mLeft   = std::min( tile.mLeft, x );
                tile.mTop    = std::min( tile.mTop, y );
                tile.mRight  = std::max( tile.mRight, x );
                tile.mBottom = std::max( tile.mBottom, y );
            }
        }

        MountainSheet sheet;
        for( int tile = 0; tile < mapSize * mapSize; ++tile )
        {
            const Bounds& area = bounds[ static_cast<std::size_t>( tile ) ];
            if( area.mRight < 0 )
                continue;
            const int left   = std::max( area.mLeft - kPadding, 0 ) / kUnit * kUnit;
            const int top    = std::max( area.mTop - kPadding, 0 ) / kUnit * kUnit;
            const int right  = std::min( area.mRight + 1 + kPadding, picture.mWidth ) / kUnit * kUnit;
            const int bottom = std::min( area.mBottom + 1 + kPadding, picture.mHeight ) / kUnit * kUnit;
            sheet.mPieces.push_back( { tile % mapSize, tile / mapSize, left, top, right - left, bottom - top, 0, 0 } );
        }
        std::ranges::stable_sort( sheet.mPieces, {}, []( const MountainPiece& piece ) { return piece.mTileX + piece.mTileY; } );

        // Row by row.
        int x         = 0;
        int y         = 0;
        int rowHeight = 0;
        for( MountainPiece& piece : sheet.mPieces )
        {
            if( x + piece.mWidth > kSheetWidth )
            {
                x = 0;
                y += rowHeight;
                rowHeight = 0;
            }
            piece.mSheetX = x;
            piece.mSheetY = y;
            x += piece.mWidth;
            rowHeight = std::max( rowHeight, piece.mHeight );
        }
        if( sheet.mPieces.empty() )
            return sheet;
        sheet.mPicture.mWidth  = kSheetWidth;
        sheet.mPicture.mHeight = y + rowHeight;
        sheet.mPicture.mPixels.resize( static_cast<std::size_t>( sheet.mPicture.mWidth )
                                       * static_cast<std::size_t>( sheet.mPicture.mHeight ) * 4 );
        for( const MountainPiece& piece : sheet.mPieces )
        {
            // The outermost pixels stay empty, so that neighbours in the sheet do not mix.
            for( int row = kUnit; row < piece.mHeight - kUnit; ++row )
            {
                for( int column = kUnit; column < piece.mWidth - kUnit; ++column )
                {
                    const int tile = tileAt( piece.mX + column, piece.mY + row );
                    // What is even farther in front belongs to the piece as well.
                    if( tile < 0 || tile % mapSize + tile / mapSize < piece.mTileX + piece.mTileY )
                        continue;
                    const auto from = static_cast<std::size_t>( ( piece.mY + row ) * picture.mWidth + piece.mX + column ) * 4;
                    const auto to   = static_cast<std::size_t>( ( piece.mSheetY + row ) * kSheetWidth + piece.mSheetX + column ) * 4;
                    std::copy_n( picture.mPixels.begin() + static_cast<std::ptrdiff_t>( from ), 4,
                                 sheet.mPicture.mPixels.begin() + static_cast<std::ptrdiff_t>( to ) );
                }
            }
        }
        return sheet;
    }

    void premultiply( LandscapePicture& picture )
    {
        for( std::size_t pixel = 0; pixel + 3 < picture.mPixels.size(); pixel += 4 )
        {
            for( std::size_t c = 0; c < 3; ++c )
                picture.mPixels[ pixel + c ] = static_cast<std::uint8_t>( picture.mPixels[ pixel + c ] * picture.mPixels[ pixel + 3 ]
                                                                          / 255 );
        }
    }

} // namespace gm
