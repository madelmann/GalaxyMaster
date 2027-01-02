#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "render/Landscape.hpp"

namespace gm
{

    // How strongly the liquids of a landscape picture move, on a coarse grid of points. A point
    // only moves if everything around it is open liquid, so that shores stay calm and nothing
    // moves on mountains in front.
    struct LiquidGrid
    {
        static constexpr int kCellHeight = 12; // In pixels of the picture.
        static constexpr int kCellWidth  = 24;

        int                       mColumns{ 0 };
        int                       mRows{ 0 };
        int                       mPictureHeight{ 0 };
        int                       mPictureWidth{ 0 };
        std::vector<std::uint8_t> mStrength; // Empty if nothing moves.
    };

    // Light on a moving liquid, as a series of seamless square pictures that starts over after
    // the last one.
    struct LiquidMotion
    {
        static constexpr int kFrames = 32;
        static constexpr int kSize   = 256;

        float mDrift{ 0.0F };   // How far all pictures move over the ground per second.
        float mExtent{ 0.0F };  // Of one picture on the ground, where a tile has 64 units.
        float mSeconds{ 0.0F }; // Until it starts over.
        float mStrength{ 0.0F };
        // RGBA, white with the brightness as alpha.
        std::vector<std::vector<std::uint8_t>> mPictures;
    };

    LiquidGrid liquidGrid( const LandscapePicture& picture );
    // Without pictures for planets whose liquid stands still.
    LiquidMotion liquidMotion( PlanetType type );

} // namespace gm
