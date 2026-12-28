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
                         double deltaSeconds) {
    InputResult result;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) result.commands.emplace_back(QuitGame{});
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
            result.commands.emplace_back(QuitGame{});
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_HOME) {
            result.commands.emplace_back(ResetCamera{});
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_B && !event.key.repeat) {
            result.commands.emplace_back(ToggleBuildingPlacement{});
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_1 && !event.key.repeat) {
            result.commands.emplace_back(ToggleColonization{});
        }
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            if (event.wheel.y == 0.0F) continue;
            if (camera.zoomMode == ZoomMode::Continuous) {
                float mouseX = 0.0F, mouseY = 0.0F;
                SDL_GetMouseState(&mouseX, &mouseY);
                const Vec2 anchor{mouseX, mouseY};
                const double factor =
                    std::pow(kContinuousZoomFactorPerWheelUnit, event.wheel.y);
                result.commands.emplace_back(
                    ZoomCameraContinuous{anchor, factor});
                continue;
            }
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const int direction = event.wheel.y > 0.0F ? 1 : -1;
            result.commands.emplace_back(
                ZoomCameraStepped{{mouseX, mouseY}, direction});
        }

        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            const Vec2 world = camera.screenToWorld({event.button.x, event.button.y});
            if (event.button.button == SDL_BUTTON_LEFT) {
                const std::optional<InterfaceAction> action =
                    bottomPanel.hitTest(event.button.x, event.button.y);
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
            } else if (event.button.button == SDL_BUTTON_RIGHT &&
                       interface.mode == InterfaceMode::None) {
                result.commands.emplace_back(MoveShip{controllerId, world});
            }
        }
    }

    const bool* keys = SDL_GetKeyboardState(nullptr);
    Vec2 pan;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) pan.x -= 520.0 * deltaSeconds;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) pan.x += 520.0 * deltaSeconds;
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) pan.y -= 520.0 * deltaSeconds;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) pan.y += 520.0 * deltaSeconds;
    if (pan.x != 0.0 || pan.y != 0.0) {
        pan.x /= camera.zoom;
        pan.y /= camera.zoom;
        result.commands.emplace_back(PanCamera{pan});
    }
    return result;
}

} // namespace gm
