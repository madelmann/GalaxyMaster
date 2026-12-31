#pragma once

// library includes
#include <vector>

// project includes
#include "render/Camera.hpp"
#include "render/Explosions.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct PresentationState
    {
        Camera                 mCamera;
        std::vector<Explosion> mExplosions;
        Vec2                   mPendingPan{};
    };

} // namespace gm
