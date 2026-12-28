#pragma once

#include "render/Camera.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include "world/Types.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

struct WorldState {
    Galaxy galaxy;
    Faction localFaction;
    Ship scout;
    Camera camera;
    std::unordered_map<std::uint32_t, PlanetMap> planetMaps;
    std::unordered_map<std::uint32_t, std::vector<BuildingInstance>> buildings;
    std::uint32_t nextBuildingId{1};

    Planet* findPlanet(std::uint32_t planetId);
    const Planet* findPlanet(std::uint32_t planetId) const;
};

} // namespace gm
