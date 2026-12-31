#pragma once

// library includes
#include <cstdint>

// project includes
#include "world/Types.hpp"

namespace gm
{

    struct PlacementPreview
    {
        SurfaceBuilding mBuilding;
        bool            mCanPlace{ false };
        std::uint32_t   mPlanetId{ 0 };
        BuildingType    mType{ BuildingType::CommandCenter };
    };

} // namespace gm
