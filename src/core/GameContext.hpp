#pragma once

// library includes
#include <unordered_map>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "render/Camera.hpp"
#include "render/PresentationState.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Galaxy.hpp"
#include "world/PlacementPreview.hpp"
#include "world/PlanetMap.hpp"

namespace gm
{

    struct GameContext
    {
        const WorldState&        world;
        const PresentationState& presentation;
        const BottomPanel&       bottomPanel;
        const InterfaceState&    interface;
        const PlacementPreview*  placementPreview;
    };

} // namespace gm
