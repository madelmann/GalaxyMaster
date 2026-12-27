#pragma once

#include "render/Camera.hpp"
#include "world/Types.hpp"
#include <SDL3/SDL.h>

namespace gm {

struct InputResult {
    bool quit{false};
    bool resetCamera{false};
};

InputResult processInput(Camera& galaxyCamera, Camera& planetCamera, bool& planetView,
                         Ship& scout, bool& shipSelected, double deltaSeconds);

} // namespace gm
