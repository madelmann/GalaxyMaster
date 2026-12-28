#pragma once

#include "world/Types.hpp"

#include <cstdint>

namespace gm {

struct PlacementPreview {
    SurfaceBuilding building;
    bool canPlace{false};
    std::uint32_t planetId{0};
    BuildingType type{BuildingType::CommandCenter};
};

} // namespace gm
