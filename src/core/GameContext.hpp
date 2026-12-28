#pragma once

#include "render/Camera.hpp"
#include "ui/BottomPanel.hpp"
#include "world/PlacementPreview.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include "core/WorldState.hpp"
#include "render/PresentationState.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

struct GameContext {
    const WorldState& world;
    const PresentationState& presentation;
    const BottomPanel& bottomPanel;
    const InterfaceState& interface;
    const PlacementPreview* placementPreview;
};

} // namespace gm
