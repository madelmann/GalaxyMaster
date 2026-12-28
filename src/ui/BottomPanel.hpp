#pragma once

#include "input/GameCommand.hpp"
#include "world/Types.hpp"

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

struct InterfaceState {
    InterfaceMode mode{InterfaceMode::None};
    std::optional<BuildingType> buildingPlacementType;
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

class BottomPanel {
public:
    void layout(int screenWidth, int screenHeight);
    bool containsPoint(float screenX, float screenY) const;
    std::optional<InterfaceButton> hitTest(float screenX, float screenY) const;

    const UiRect& panelRect() const { return panelRect_; }
    const std::vector<InterfaceButton>& buttons() const { return buttons_; }

private:
    UiRect panelRect_{};
    std::vector<InterfaceButton> buttons_;
};

} // namespace gm
