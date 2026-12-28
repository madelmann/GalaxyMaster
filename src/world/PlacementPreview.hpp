#pragma once

// library includes
#include <cstdint>

// project includes
#include "world/Types.hpp"

namespace gm
{

    struct PlacementPreview
    {
        SurfaceBuilding building;
        bool            canPlace{ false };
        std::uint32_t   planetId{ 0 };
        BuildingType    type{ BuildingType::CommandCenter };
    };

} // namespace gm
