#pragma once

// library includes
#include <array>
#include <cstdint>
#include <vector>

// project includes
#include "world/PlanetMap.hpp"

namespace gm
{

    // A seamless ground texture, 1024 by 1024 pixels with three bytes each.
    struct GroundTexture
    {
        static constexpr int kSize = 1024;

        std::vector<std::uint8_t> mPixels;
    };

    // The textures of one biome.
    struct LandscapeTextures
    {
        GroundTexture mCover;
        GroundTexture mGround;
        GroundTexture mLiquid;
        GroundTexture mRock;
    };

    struct LandscapePicture
    {
        int                       mWidth{ 0 };
        int                       mHeight{ 0 };
        std::vector<std::uint8_t> mPixels; // RGBA
        // For each pixel of a whole planet the tile whose mountain it shows, as
        // y * map size + x + 1, or 0.
        std::vector<std::uint16_t> mMountainTiles;
        // For each pixel of a whole planet how much open liquid it shows, without ice floes.
        std::vector<std::uint8_t> mLiquid;
    };

    // File names without extension: cover, ground, liquid, rock. The liquid is empty for Thea.
    std::array<const char*, 4> landscapeTextureNames( PlanetType type );
    // Draws a whole planet as seen in the isometric view, with a tile edge of 64 units. The
    // planet's centre is in the middle of the picture. The number of threads does not change it.
    LandscapePicture     renderLandscape( const PlanetMap& map, PlanetType type, const LandscapeTextures& textures, std::uint32_t seed,
                                          int threads );
    inline constexpr int kPictureReduction = 4;
    // A copy of a quarter of the width, for views from farther away.
    LandscapePicture reducedPicture( const LandscapePicture& picture );

} // namespace gm
