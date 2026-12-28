#pragma once

#include "world/Types.hpp"

#include <cstdint>
#include <optional>

namespace gm {

struct PlacementPreview {
    SurfaceBuilding building;
    bool canPlace{false};
    std::optional<std::uint32_t> planetId;
    BuildingType type{BuildingType::CommandCenter};
};

} // namespace gm
