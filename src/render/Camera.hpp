#pragma once

#include "world/Types.hpp"

namespace gm {

struct Camera {
    Vec2 center{0.0, 0.0};
    double zoom{0.8};
    int screenWidth{1280};
    int screenHeight{800};

    Vec2 screenToWorld(const Vec2& point) const {
        return {center.x + (point.x - screenWidth * 0.5) / zoom,
                center.y + (point.y - screenHeight * 0.5) / zoom};
    }
    Vec2 worldToScreen(const Vec2& point) const {
        return {(point.x - center.x) * zoom + screenWidth * 0.5,
                (point.y - center.y) * zoom + screenHeight * 0.5};
    }
};

} // namespace gm
