// library includes
#include <cmath>
#include <numbers>

// project includes
#include "render/ShipHeading.hpp"

namespace gm
{

    bool isShipPictureCount( int pictureCount )
    {
        return pictureCount == kShipHeadings / 2 || pictureCount == kShipHeadings;
    }

    ShipPicture shipPicture( const Vec2& heading, int pictureCount )
    {
        constexpr double kStep = 2.0 * std::numbers::pi / kShipHeadings;
        const int        turns = static_cast<int>( std::lround( std::atan2( heading.mX, -heading.mY ) / kStep ) );
        const int        index = ( turns + kShipHeadings ) % kShipHeadings;
        const int        each  = kShipHeadings / pictureCount; // Directions that share a picture.
        return { index / each, ( index % each ) * 360.0 / kShipHeadings };
    }

} // namespace gm
