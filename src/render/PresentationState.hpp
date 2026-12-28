#pragma once

// project includes
#include "render/Camera.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct PresentationState
    {
        Camera mCamera;
        Vec2   mPendingPan{};
    };

} // namespace gm
