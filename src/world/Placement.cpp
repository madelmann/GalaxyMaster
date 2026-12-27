#include "world/Placement.hpp"

#include <vector>

namespace gm {

bool PlacementService::canPlaceSurfaceBuilding(
    const Planet& planet,
    const PlanetMap& map,
    const SurfaceBuilding& building,
    const std::vector<SurfaceBuilding>& existingBuildings) const {
    return gm::canPlaceSurfaceBuilding(planet, map, building, existingBuildings);
}

std::optional<SurfaceBuilding> PlacementService::findCommandCenter(
    const Planet& planet,
    const PlanetMap& map,
    const std::vector<SurfaceBuilding>& existingBuildings) const {
    SurfaceBuilding candidate;
    if (!gm::findSurfaceBuildingPlacement(planet, map, candidate, existingBuildings)) {
        return std::nullopt;
    }
    return candidate;
}

std::optional<BuildingPlacementPreview> PlacementService::previewSurfaceBuilding(
    const Planet& planet,
    const PlanetMap& map,
    const Vec2& worldPosition,
    const std::vector<SurfaceBuilding>& existingBuildings) const {
    SurfaceBuilding candidate;
    int tileX = 0;
    int tileY = 0;
    if (!gm::planetMapCoordinatesAtWorldPosition(
            planet, map, worldPosition, tileX, tileY)) {
        return std::nullopt;
    }
    candidate.tileX = tileX;
    candidate.tileY = tileY;
    return BuildingPlacementPreview{
        candidate,
        gm::canPlaceSurfaceBuilding(planet, map, candidate, existingBuildings),
        0};
}

} // namespace gm
