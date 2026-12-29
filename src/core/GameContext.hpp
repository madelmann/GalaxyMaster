#pragma once

// library includes
#include <optional>
#include <unordered_map>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "render/Camera.hpp"
#include "render/PresentationState.hpp"
#include "ui/BottomPanel.hpp"
#include "ui/ResultScreen.hpp"
#include "world/Galaxy.hpp"
#include "world/PlacementPreview.hpp"
#include "world/PlanetMap.hpp"

namespace gm
{

    // The window that announces the end of the match.
    struct ResultView
    {
        const ResultScreen&         mScreen;
        std::optional<ResultAction> mHoveredAction;
    };

    struct GameContext
    {
        const WorldState&        mWorld;
        const PresentationState& mPresentation;
        const BottomPanel&       mBottomPanel;
        const InterfaceState&    mInterface;
        const PlacementPreview*  mPlacementPreview;
        const ResultView*        mResult; // Null while it is not shown.
    };

} // namespace gm
