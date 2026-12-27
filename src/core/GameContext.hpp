#pragma once

#include "render/Camera.hpp"
#include "ui/BottomPanel.hpp"
#include "ui/PlacementPreview.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

struct GameContext {
    const Galaxy& galaxy;
    const std::unordered_map<std::uint32_t, PlanetMap>& planetMaps;
    const std::unordered_map<std::uint32_t, std::vector<SurfaceBuilding>>& buildings;
    const Faction& localFaction;
    const Ship& scout;
    const Camera& camera;
    const BottomPanel& bottomPanel;
    const InterfaceState& interface;
    const PlacementPreview* placementPreview;
};

} // namespace gm
