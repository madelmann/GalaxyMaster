#include "ui/BottomPanel.hpp"

#include <utility>

namespace gm {
namespace {

constexpr float kInterfaceHeight = 150.0F;
constexpr float kColonizeButtonX = 180.0F;
constexpr float kBuildingButtonX = 270.0F;
constexpr float kButtonSize = 80.0F;

bool contains(const UiRect& rect, float x, float y) {
    return x >= rect.x && x < rect.x + rect.width &&
           y >= rect.y && y < rect.y + rect.height;
}

} // namespace

void BottomPanel::layout(int screenWidth, int screenHeight) {
    const float panelY = static_cast<float>(screenHeight) - kInterfaceHeight;
    panelRect_ = {0.0F, panelY, static_cast<float>(screenWidth), kInterfaceHeight};
    buttons_ = {
        {InterfaceAction::Colonize,
         {kColonizeButtonX, panelY + 35.0F, kButtonSize, kButtonSize}},
        {InterfaceAction::PlaceBuilding,
         {kBuildingButtonX, panelY + 35.0F, kButtonSize, kButtonSize}},
    };
}

std::optional<InterfaceAction> BottomPanel::hitTest(float screenX, float screenY) const {
    if (!contains(panelRect_, screenX, screenY)) return std::nullopt;
    for (const InterfaceButton& button : buttons_) {
        if (contains(button.rect, screenX, screenY)) return button.action;
    }
    return std::nullopt;
}

} // namespace gm
