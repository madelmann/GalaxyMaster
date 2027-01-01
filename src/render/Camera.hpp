#pragma once

// library includes
#include <algorithm>
#include <cmath>
#include <array>

// project includes
#include "world/PlanetMap.hpp"
#include "world/Ships.hpp"
#include "world/Types.hpp"

namespace gm
{

    inline constexpr double kHomeworldDiameterWorldUnits = 2.0 * kHomeworldRadius;
    // Pixels per surface tile at the closest level, where the artwork is unscaled.
    inline constexpr double kZoomLevel1 = ( kMaxPlanetMapSize * kPlanetTileGraphicSize ) / kHomeworldDiameterWorldUnits;
    // Defaults of the settings in data/config.ini.
    inline constexpr double kDefaultLevel2TilePixels   = 16.0;
    inline constexpr double kDefaultLevel3PlanetPixels = 100.0;
    inline constexpr double kMinimumLevel2TilePixels   = 8.0;
    inline constexpr double kMaximumLevel2TilePixels   = 48.0;
    inline constexpr double kMinimumLevel3PlanetPixels = 40.0;
    inline constexpr double kMaximumLevel3PlanetPixels = 200.0;

    // Camera zooms from the farthest level (3, the galaxy) to the closest (1). Level 2
    // is given as pixels per surface tile, level 3 as the homeworld's width in pixels.
    constexpr std::array<double, 3> cameraZoomLevels( double level2TilePixels, double level3PlanetPixels )
    {
        return { std::clamp( level3PlanetPixels, kMinimumLevel3PlanetPixels, kMaximumLevel3PlanetPixels ) / kHomeworldDiameterWorldUnits,
                 std::clamp( level2TilePixels, kMinimumLevel2TilePixels, kMaximumLevel2TilePixels ) * kMaxPlanetMapSize
                 / kHomeworldDiameterWorldUnits,
                 kZoomLevel1 };
    }

    enum class ZoomMode
    {
        Continuous,
        Stepped,
    };

    struct Camera
    {
        static constexpr double kViewHeight = 0.5;

        Vec2 mCenter{ 0.0, 0.0 };
        // Ordered from farthest to closest.
        std::array<double, 3> mZoomLevels{ cameraZoomLevels( kDefaultLevel2TilePixels, kDefaultLevel3PlanetPixels ) };
        double                mZoom{ mZoomLevels[ 0 ] };
        ZoomMode              mZoomMode{ ZoomMode::Stepped };
        int                   mFarthestZoomLevel{ 0 }; // Index into mZoomLevels; the view cannot zoom out beyond it.
        int                   mTargetZoomLevel{ 0 };   // Index into mZoomLevels.
        double                mZoomTransitionStart{ mZoomLevels[ 0 ] };
        double                mZoomTransitionTarget{ mZoomLevels[ 0 ] };
        double                mZoomTransitionElapsed{ 1.0 };
        Vec2                  mZoomAnchorScreen{};
        bool                  mZoomTransitioning{ false };
        int                   mScreenWidth{ 1280 };
        int                   mScreenHeight{ 800 };

        // Buildings can only be placed once surface tiles are fully visible. The
        // tolerance absorbs rounding at the end of a zoom transition.
        bool allowsBuildingPlacement() const
        {
            return mZoom >= mZoomLevels[ 1 ] * ( 1.0 - 1e-9 );
        }
        // The farthest level: planets are images and carry their overview.
        bool showsGalaxy() const
        {
            return mZoom <= mZoomLevels[ 0 ] * ( 1.0 + 1e-9 );
        }

        // The zoom may be between two of them.
        int nearestZoomLevel() const
        {
            const auto distance = [ this ]( double level ) { return std::abs( std::log( level / mZoom ) ); };
            return static_cast<int>( std::ranges::min_element( mZoomLevels, {}, distance ) - mZoomLevels.begin() );
        }

        // Whether the pointer moved far enough between two points of the world for a
        // drag. Anything less is a click.
        bool isDragged( const Vec2& from, const Vec2& to ) const
        {
            constexpr double kMinimumPixels = 6.0;
            return std::hypot( to.mX - from.mX, to.mY - from.mY ) * mZoom >= kMinimumPixels;
        }
        // Ships are drawn about as wide as the space they take up, but keep a readable
        // size when zoomed out, where the pictures of a group overlap. Between the two
        // farthest levels they grow evenly with the planets.
        double shipScreenSize( const Ship& ship ) const
        {
            constexpr double      kRegularRadius = 1.6;
            const ShipDefinition* definition     = shipDefinition( ship.mType );
            const double          picture        = definition ? definition->mPictureScale : 1.0;
            // Large ships stay larger than the others at every zoom.
            const double scale  = std::max( ship.mRadius / kRegularRadius, 1.0 );
            const auto   sizeAt = [ &ship, picture, scale ]( double zoom ) {
                return picture * std::clamp( 2.0 * ship.mRadius * zoom, 24.0 * scale, 96.0 * scale );
            };
            if( mZoom >= mZoomLevels[ 1 ] )
                return sizeAt( mZoom );
            const double range = mZoomLevels[ 1 ] - mZoomLevels[ 0 ];
            const double share = range > 0.0 ? std::clamp( ( mZoom - mZoomLevels[ 0 ] ) / range, 0.0, 1.0 ) : 1.0;
            return std::lerp( sizeAt( mZoomLevels[ 0 ] ), sizeAt( mZoomLevels[ 1 ] ), share );
        }

        // Moves the camera so that the view does not reach beyond this area, such as the
        // galaxy. The covered pixels are hidden by the interface. An area smaller than the
        // view is centred in it.
        void keepInside( const Vec2& areaCenter, const Vec2& halfExtent, double, double )
        {
            mCenter.mX = std::clamp( mCenter.mX, areaCenter.mX - halfExtent.mX, areaCenter.mX + halfExtent.mX );
            mCenter.mY = std::clamp( mCenter.mY, areaCenter.mY - halfExtent.mY, areaCenter.mY + halfExtent.mY );
        }

        // Moves the camera so that its centre is no farther than this from the point.
        void keepNear( const Vec2& point, double distance )
        {
            const Vec2   offset = mCenter - point;
            const double length = std::hypot( offset.mX, offset.mY );
            if( length > distance )
                mCenter = point + offset * ( distance / length );
        }
        // Closes the levels beyond this one. A view that is farther away moves in at once.
        void limitZoom( int farthestLevel )
        {
            mFarthestZoomLevel   = farthestLevel;
            mTargetZoomLevel     = std::max( mTargetZoomLevel, farthestLevel );
            const double minimum = mZoomLevels[ static_cast<std::size_t>( farthestLevel ) ];
            if( mZoom >= minimum )
                return;
            mZoom              = minimum;
            mZoomTransitioning = false;
        }

        // The view looks at the galaxy from an angle: turned by 45 degrees and half as high.
        // A circle becomes an ellipse that keeps its width. The world itself stays flat.
        static Vec2 flattened( const Vec2& offset )
        {
            constexpr double kTurn = 0.70710678118654752;
            return { ( offset.mX - offset.mY ) * kTurn, ( offset.mX + offset.mY ) * kTurn * kViewHeight };
        }
        static Vec2 unflattened( const Vec2& offset )
        {
            constexpr double kTurn = 0.70710678118654752;
            const double     depth = offset.mY / kViewHeight;
            return { ( offset.mX + depth ) * kTurn, ( depth - offset.mX ) * kTurn };
        }

        Vec2 screenToWorld( const Vec2& point ) const
        {
            return mCenter + unflattened( Vec2{ point.mX - mScreenWidth * 0.5, point.mY - mScreenHeight * 0.5 } * ( 1.0 / mZoom ) );
        }
        Vec2 worldToScreen( const Vec2& point ) const
        {
            return flattened( point - mCenter ) * mZoom + Vec2{ mScreenWidth * 0.5, mScreenHeight * 0.5 };
        }
    };

} // namespace gm
