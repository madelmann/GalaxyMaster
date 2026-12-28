#pragma once

#include "world/Types.hpp"
#include "world/PlanetMap.hpp"
#include "world/PlacementPreview.hpp"

#include <optional>
#include <vector>

namespace gm {

class PlacementService {
public:
    bool canPlaceSurfaceBuilding(
        const Planet& planet,
        const PlanetMap& map,
        const SurfaceBuilding& building,
        const std::vector<BuildingInstance>& existingBuildings) const;

    std::optional<SurfaceBuilding> findCommandCenter(
        const Planet& planet,
        const PlanetMap& map,
        const std::vector<BuildingInstance>& existingBuildings) const;

    std::optional<PlacementPreview> previewSurfaceBuilding(
        const Planet& planet,
        const PlanetMap& map,
        const Vec2& worldPosition,
        const std::vector<BuildingInstance>& existingBuildings) const;
};

} // namespace gm
