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
            result.commands.emplace_back(ToggleBuildingPlacement{});
        } else if (keyEvent.key == NeutralKey::Digit1 && !keyEvent.repeat) {
            result.commands.emplace_back(ToggleColonization{});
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
            const std::optional<InterfaceAction> action =
                bottomPanel.hitTest(buttonEvent.x, buttonEvent.y);
            if (action) {
                if (*action == InterfaceAction::Colonize) {
                    result.commands.emplace_back(ToggleColonization{});
                } else {
                    result.commands.emplace_back(ToggleBuildingPlacement{});
                }
                continue;
            }
            if (interface.mode == InterfaceMode::Colonize) {
                result.commands.emplace_back(ColonizePlanet{controllerId, world});
            } else if (interface.mode == InterfaceMode::PlaceBuilding) {
                result.commands.emplace_back(PlaceBuilding{controllerId, world});
            } else {
                result.commands.emplace_back(SelectShip{controllerId, world});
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
