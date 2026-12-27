#pragma once

#include "world/Types.hpp"

namespace gm::navigation {
void updateShip(Ship& ship, double deltaSeconds);
double distance(const Vec2& a, const Vec2& b);
} // namespace gm::navigation
