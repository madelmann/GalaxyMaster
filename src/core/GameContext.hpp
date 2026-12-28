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
        const WorldState&        mWorld;
        const PresentationState& mPresentation;
        const BottomPanel&       mBottomPanel;
        const InterfaceState&    mInterface;
        const PlacementPreview*  mPlacementPreview;
    };

} // namespace gm
