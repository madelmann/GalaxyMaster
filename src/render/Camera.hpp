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
        Vec2     center{ 0.0, 0.0 };
        double   zoom{ kMinCameraZoom };
        ZoomMode zoomMode{ ZoomMode::Stepped };
        int      targetZoomLevel{ 0 }; // Levels are ordered farthest to closest in kCameraZoomLevels.
        double   zoomTransitionStart{ kMinCameraZoom };
        double   zoomTransitionTarget{ kMinCameraZoom };
        double   zoomTransitionElapsed{ 1.0 };
        Vec2     zoomAnchorScreen{};
        bool     zoomTransitioning{ false };
        int      screenWidth{ 1280 };
        int      screenHeight{ 800 };

        // Buildings can only be placed once surface tiles are fully visible. The
        // tolerance absorbs rounding at the end of a zoom transition.
        bool allowsBuildingPlacement() const
        {
            return zoom >= kZoomLevel2 * ( 1.0 - 1e-9 );
        }

        Vec2 screenToWorld( const Vec2& point ) const
        {
            return { center.x + ( point.x - screenWidth * 0.5 ) / zoom, center.y + ( point.y - screenHeight * 0.5 ) / zoom };
        }
        Vec2 worldToScreen( const Vec2& point ) const
        {
            return { ( point.x - center.x ) * zoom + screenWidth * 0.5, ( point.y - center.y ) * zoom + screenHeight * 0.5 };
        }
    };

} // namespace gm
