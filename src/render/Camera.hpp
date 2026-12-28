#pragma once

// library includes
#include <array>

// project includes
#include "world/PlanetMap.hpp"
#include "world/Types.hpp"

namespace gm
{

    inline constexpr double                kHomeworldDiameterWorldUnits = 2.0 * kHomeworldRadius;
    inline constexpr double                kZoomLevel3                  = 180.0 / kHomeworldDiameterWorldUnits;
    inline constexpr double                kZoomLevel2                  = ( 24.0 * kMaxPlanetMapSize ) / kHomeworldDiameterWorldUnits;
    inline constexpr double                kZoomLevel1 = ( kMaxPlanetMapSize * kPlanetTileGraphicSize ) / kHomeworldDiameterWorldUnits;
    inline constexpr std::array<double, 3> kCameraZoomLevels{ kZoomLevel3, kZoomLevel2, kZoomLevel1 };
    inline constexpr double                kMinCameraZoom = kZoomLevel3;
    inline constexpr double                kMaxCameraZoom = kZoomLevel1;

    enum class ZoomMode
    {
        Continuous,
        Stepped,
    };

    struct Camera
    {
        Vec2     mCenter{ 0.0, 0.0 };
        double   mZoom{ kMinCameraZoom };
        ZoomMode mZoomMode{ ZoomMode::Stepped };
        int      mTargetZoomLevel{ 0 }; // Levels are ordered farthest to closest in kCameraZoomLevels.
        double   mZoomTransitionStart{ kMinCameraZoom };
        double   mZoomTransitionTarget{ kMinCameraZoom };
        double   mZoomTransitionElapsed{ 1.0 };
        Vec2     mZoomAnchorScreen{};
        bool     mZoomTransitioning{ false };
        int      mScreenWidth{ 1280 };
        int      mScreenHeight{ 800 };

        // Buildings can only be placed once surface tiles are fully visible. The
        // tolerance absorbs rounding at the end of a zoom transition.
        bool allowsBuildingPlacement() const
        {
            return mZoom >= kZoomLevel2 * ( 1.0 - 1e-9 );
        }

        Vec2 screenToWorld( const Vec2& point ) const
        {
            return { mCenter.mX + ( point.mX - mScreenWidth * 0.5 ) / mZoom, mCenter.mY + ( point.mY - mScreenHeight * 0.5 ) / mZoom };
        }
        Vec2 worldToScreen( const Vec2& point ) const
        {
            return { ( point.mX - mCenter.mX ) * mZoom + mScreenWidth * 0.5, ( point.mY - mCenter.mY ) * mZoom + mScreenHeight * 0.5 };
        }
    };

} // namespace gm
