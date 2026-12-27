#pragma once

#include "input/GameCommand.hpp"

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
    PlaceBuilding,
};

struct InterfaceState {
    InterfaceMode mode{InterfaceMode::None};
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
};

class BottomPanel {
public:
    void layout(int screenWidth, int screenHeight);
    std::optional<InterfaceAction> hitTest(float screenX, float screenY) const;

    const UiRect& panelRect() const { return panelRect_; }
    const std::vector<InterfaceButton>& buttons() const { return buttons_; }

private:
    UiRect panelRect_{};
    std::vector<InterfaceButton> buttons_;
};

} // namespace gm
