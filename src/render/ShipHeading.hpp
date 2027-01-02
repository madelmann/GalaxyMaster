#pragma once

// project includes
#include "world/Types.hpp"

namespace gm
{

    // How many directions a ship is shown in.
    inline constexpr int kShipHeadings = 16;

    // The picture that shows a ship on a course.
    struct ShipPicture
    {
        int    mPicture{ 0 };
        double mTurnDegrees{ 0.0 }; // Clockwise, for a direction without a picture of its own.
    };

    // Whether a sheet of this many pictures covers all directions, by turning some if needed.
    bool isShipPictureCount( int pictureCount );
    // The sheet's pictures go clockwise from up, evenly spread over the full circle. A
    // direction between two of them is the one before it, turned.
    ShipPicture shipPicture( const Vec2& heading, int pictureCount );

} // namespace gm
