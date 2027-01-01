#pragma once

// library includes
#include <optional>
#include <unordered_map>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "input/KeyBindings.hpp"
#include "render/Camera.hpp"
#include "render/PresentationState.hpp"
#include "ui/BottomPanel.hpp"
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/QuickSelection.hpp"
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
        // Messages at the edge of the screen, in the order of BottomPanel::noticeRects().
        const std::vector<Notice>& mNotices;
        const StoredGroups&        mStoredGroups;
        const PlacementPreview*    mPlacementPreview;
        const ResultView*          mResult; // Null while it is not shown.
        const KeyBindings&         mKeyBindings;
        std::optional<int>         mFrameRate; // None while it is not shown.
    };

} // namespace gm
