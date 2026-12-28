#pragma once

// project includes
#include "render/Camera.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct PresentationState
    {
        Camera camera;
        Vec2   pendingPan{};
    };

} // namespace gm
