#include "ui/BottomPanel.hpp"

#include <utility>

namespace gm {
namespace {

constexpr float kInterfaceHeight = 150.0F;
constexpr float kColonizeButtonX = 180.0F;
constexpr float kDrillingTowerButtonX = 270.0F;
constexpr float kIronMineButtonX = 360.0F;
constexpr float kBarracksButtonX = 450.0F;
constexpr float kRepairButtonX = 540.0F;
constexpr float kStarportButtonX = 630.0F;
constexpr float kWindtrapButtonX = 720.0F;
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
         {kColonizeButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::CommandCenter},
        {InterfaceAction::PlaceBuilding,
         {kDrillingTowerButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::DrillingTower},
        {InterfaceAction::PlaceBuilding,
         {kIronMineButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::IronMine},
        {InterfaceAction::PlaceBuilding,
         {kBarracksButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::Barracks},
        {InterfaceAction::PlaceBuilding,
         {kRepairButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::Repair},
        {InterfaceAction::PlaceBuilding,
         {kStarportButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::Starport},
        {InterfaceAction::PlaceBuilding,
         {kWindtrapButtonX, panelY + 35.0F, kButtonSize, kButtonSize},
         BuildingType::Windtrap},
    };
}

bool BottomPanel::containsPoint(float screenX, float screenY) const {
    return contains(panelRect_, screenX, screenY);
}

std::optional<InterfaceButton> BottomPanel::hitTest(float screenX, float screenY) const {
    if (!contains(panelRect_, screenX, screenY)) return std::nullopt;
    for (const InterfaceButton& button : buttons_) {
        if (contains(button.rect, screenX, screenY)) return button;
    }
    return std::nullopt;
}

} // namespace gm
