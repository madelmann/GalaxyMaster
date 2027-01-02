#pragma once

// library includes
#include <vector>

// project includes
#include "render/Landscape.hpp"

namespace gm
{

    // The part of a landscape picture that shows the mountain on one tile.
    struct MountainPiece
    {
        int mTileX{ 0 };
        int mTileY{ 0 };
        int mX{ 0 }; // In the landscape picture. All sizes are multiples of kPictureReduction.
        int mY{ 0 };
        int mWidth{ 0 };
        int mHeight{ 0 };
        int mSheetX{ 0 };
        int mSheetY{ 0 };
    };

    // Mountains cut out of a landscape picture, to be drawn again over what stands behind them.
    struct MountainSheet
    {
        LandscapePicture           mPicture; // All pieces, transparent where no mountain is.
        std::vector<MountainPiece> mPieces;  // From back to front.
    };

    // Whether a mountain on this tile stands in front of the building, as seen by the player.
    bool          isInFrontOf( const MountainPiece& piece, const SurfaceBuilding& building );
    MountainSheet mountainSheet( const LandscapePicture& picture, int mapSize );
    // Multiplies the colours by the alpha, so that scaled pieces get no dark borders.
    void premultiply( LandscapePicture& picture );

} // namespace gm
