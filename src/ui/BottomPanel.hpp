#pragma once

#include "input/GameCommand.hpp"
#include "world/Types.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace gm {

enum class InterfaceAction {
    Colonize,
    PlaceBuilding,
};

enum class InterfaceMode {
    None,
    Colonize,
};

struct UiRect {
    float x{0.0F};
    float y{0.0F};
    float width{0.0F};
    float height{0.0F};
};

struct InterfaceButton {
    InterfaceAction action;
    UiRect rect;
    std::optional<BuildingType> buildingType;
};

struct InterfaceState {
    InterfaceMode mode{InterfaceMode::None};
    std::optional<BuildingType> buildingPlacementType;
    std::optional<InterfaceButton> hoveredButton;
    std::uint32_t selectedPlanetId{0}; // 0 means no selection.
};

// Geometry and hit-testing of the top bar and the bottom panel.
class BottomPanel {
public:
    void layout(int screenWidth, int screenHeight);
    bool containsPoint(float screenX, float screenY) const;
    std::optional<InterfaceButton> hitTest(float screenX, float screenY) const;

    const UiRect& topBarRect() const { return topBarRect_; }
    const UiRect& panelRect() const { return panelRect_; }
    const std::vector<InterfaceButton>& buttons() const { return buttons_; }

private:
    UiRect topBarRect_{};
    UiRect panelRect_{};
    std::vector<InterfaceButton> buttons_;
};

} // namespace gm
