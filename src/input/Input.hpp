#pragma once

#include "render/Camera.hpp"
#include "world/Types.hpp"
#include <SDL3/SDL.h>

namespace gm {

struct InputResult {
    bool quit{false};
    bool resetCamera{false};
    bool placeBuildingRequested{false};
    bool colonizePlanetRequested{false};
    Vec2 placementWorldPosition{};
};

InputResult processInput(Camera& camera, Ship& scout, bool& shipSelected,
                         bool& buildingPlacementMode, bool& colonizationMode,
                         double deltaSeconds);

} // namespace gm
