#include "input/Input.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace gm {
namespace {

constexpr double kContinuousZoomFactorPerWheelUnit = 1.15;

} // namespace

InputResult processInput(Camera& camera, const BottomPanel& bottomPanel,
                         const InterfaceState& interface,
                         std::uint32_t controllerId,
                         const InputState& inputState,
                         double deltaSeconds) {
    InputResult result;
    if (inputState.quitRequested) result.commands.emplace_back(QuitGame{});

    for (const NeutralKeyEvent& keyEvent : inputState.keyEvents) {
        if (keyEvent.key == NeutralKey::Escape) {
            result.commands.emplace_back(QuitGame{});
        } else if (keyEvent.key == NeutralKey::Home) {
            result.commands.emplace_back(ResetCamera{});
        } else if (keyEvent.key == NeutralKey::B && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::CommandCenter});
        } else if (keyEvent.key == NeutralKey::Digit1 && !keyEvent.repeat) {
            result.commands.emplace_back(ToggleColonization{});
        } else if (keyEvent.key == NeutralKey::Digit2 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::DrillingTower});
        } else if (keyEvent.key == NeutralKey::Digit3 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::IronMine});
        } else if (keyEvent.key == NeutralKey::Digit4 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::Barracks});
        } else if (keyEvent.key == NeutralKey::Digit5 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::Repair});
        } else if (keyEvent.key == NeutralKey::Digit6 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::Starport});
        } else if (keyEvent.key == NeutralKey::Digit7 && !keyEvent.repeat) {
            result.commands.emplace_back(
                ToggleBuildingPlacement{BuildingType::Windtrap});
        }
    }

    for (const NeutralMouseWheelEvent& wheel : inputState.mouseWheel) {
        if (camera.zoomMode == ZoomMode::Continuous) {
            const double factor =
                std::pow(kContinuousZoomFactorPerWheelUnit, wheel.y);
            result.commands.emplace_back(
                ZoomCameraContinuous{inputState.mousePosition, factor});
        } else {
            const int direction = wheel.y > 0.0F ? 1 : -1;
            result.commands.emplace_back(
                ZoomCameraStepped{inputState.mousePosition, direction});
        }
    }

    for (const NeutralMouseButtonEvent& buttonEvent : inputState.mouseButtonDown) {
        const Vec2 world =
            camera.screenToWorld({buttonEvent.x, buttonEvent.y});
        if (buttonEvent.button == NeutralMouseButton::Left) {
            const std::optional<InterfaceButton> button =
                bottomPanel.hitTest(buttonEvent.x, buttonEvent.y);
            if (button) {
                if (button->action == InterfaceAction::Colonize) {
                    result.commands.emplace_back(ToggleColonization{});
                } else {
                    if (button && button->buildingType) {
                        result.commands.emplace_back(
                            ToggleBuildingPlacement{*button->buildingType});
                    }
                }
                continue;
            }
            if (interface.mode == InterfaceMode::Colonize) {
                result.commands.emplace_back(ColonizePlanet{controllerId, world});
            } else if (interface.buildingPlacementType) {
                result.commands.emplace_back(
                    PlaceBuilding{controllerId, world, *interface.buildingPlacementType});
            }
        } else if (interface.mode == InterfaceMode::None) {
            result.commands.emplace_back(MoveSelectedShips{controllerId, world});
        }
    }

    Vec2 pan;
    if (inputState.keyA || inputState.keyLeft) pan.x -= 520.0 * deltaSeconds;
    if (inputState.keyD || inputState.keyRight) pan.x += 520.0 * deltaSeconds;
    if (inputState.keyW || inputState.keyUp) pan.y -= 520.0 * deltaSeconds;
    if (inputState.keyS || inputState.keyDownHeld) pan.y += 520.0 * deltaSeconds;
    if (pan.x != 0.0 || pan.y != 0.0) {
        pan.x /= camera.zoom;
        pan.y /= camera.zoom;
        result.commands.emplace_back(PanCamera{pan});
    }
    return result;
}

} // namespace gm
