#include "ui/BottomPanel.hpp"

#include <array>

namespace gm {
namespace {

constexpr float kInterfaceHeight = 150.0F;
constexpr float kTopBarHeight = 23.0F;
constexpr float kFirstButtonX = 160.0F;
constexpr float kButtonSpacing = 88.0F;
constexpr float kButtonOffsetY = 38.0F;
constexpr float kButtonSize = 80.0F;

constexpr std::array<BuildingType, 6> kBuildMenu{
    BuildingType::Windtrap,      BuildingType::DrillingTower,
    BuildingType::IronMine,      BuildingType::Barracks,
    BuildingType::Repair,        BuildingType::Starport,
};

bool contains(const UiRect& rect, float x, float y) {
    return x >= rect.x && x < rect.x + rect.width &&
           y >= rect.y && y < rect.y + rect.height;
}

} // namespace

void BottomPanel::layout(int screenWidth, int screenHeight) {
    const float panelY = static_cast<float>(screenHeight) - kInterfaceHeight;
    panelRect_ = {0.0F, panelY, static_cast<float>(screenWidth), kInterfaceHeight};
    topBarRect_ = {0.0F, 0.0F, static_cast<float>(screenWidth), kTopBarHeight};

    buttons_.clear();
    const auto addButton = [&](InterfaceAction action, BuildingType type) {
        const float x = kFirstButtonX +
                        kButtonSpacing * static_cast<float>(buttons_.size());
        buttons_.push_back(
            {action, {x, panelY + kButtonOffsetY, kButtonSize, kButtonSize}, type});
    };
    addButton(InterfaceAction::Colonize, BuildingType::CommandCenter);
    for (BuildingType type : kBuildMenu) {
        addButton(InterfaceAction::PlaceBuilding, type);
    }
}

bool BottomPanel::containsPoint(float screenX, float screenY) const {
    return contains(panelRect_, screenX, screenY) ||
           contains(topBarRect_, screenX, screenY);
}

std::optional<InterfaceButton> BottomPanel::hitTest(float screenX, float screenY) const {
    if (!contains(panelRect_, screenX, screenY)) return std::nullopt;
    for (const InterfaceButton& button : buttons_) {
        if (contains(button.rect, screenX, screenY)) return button;
    }
    return std::nullopt;
}

} // namespace gm
