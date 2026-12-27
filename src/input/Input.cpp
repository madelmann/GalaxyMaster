#include "input/Input.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

namespace gm {
namespace {

constexpr double kZoomTransitionSeconds = 1.0;
constexpr double kZoomInputUnlockProgress = 0.75;
constexpr double kContinuousZoomFactorPerWheelUnit = 1.15;

void advanceZoomTransition(Camera& camera, double deltaSeconds) {
    if (!camera.zoomTransitioning) return;

    const Vec2 before = camera.screenToWorld(camera.zoomAnchorScreen);
    camera.zoomTransitionElapsed = std::min(
        camera.zoomTransitionElapsed + deltaSeconds, kZoomTransitionSeconds);
    const double t = camera.zoomTransitionElapsed / kZoomTransitionSeconds;
    const double eased = t * t * (3.0 - 2.0 * t);
    camera.zoom = camera.zoomTransitionStart +
                  (camera.zoomTransitionTarget - camera.zoomTransitionStart) * eased;
    const Vec2 after = camera.screenToWorld(camera.zoomAnchorScreen);
    camera.center += before - after;

    if (camera.zoomTransitionElapsed >= kZoomTransitionSeconds) {
        camera.zoom = camera.zoomTransitionTarget;
        camera.zoomTransitioning = false;
    }
}

} // namespace

InputResult processInput(Camera& camera, const BottomPanel& bottomPanel,
                         const InterfaceState& interface,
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
                const Vec2 before = camera.screenToWorld(anchor);
                camera.zoom = std::clamp(
                    camera.zoom * std::pow(kContinuousZoomFactorPerWheelUnit, event.wheel.y),
                    kMinCameraZoom, kMaxCameraZoom);
                const Vec2 after = camera.screenToWorld(anchor);
                camera.center += before - after;
                camera.zoomTransitioning = false;
                continue;
            }
            if (camera.zoomTransitioning) {
                const double zoomDistance = camera.zoomTransitionTarget - camera.zoomTransitionStart;
                const double progress = zoomDistance == 0.0
                                            ? 1.0
                                            : (camera.zoom - camera.zoomTransitionStart) / zoomDistance;
                if (progress < kZoomInputUnlockProgress) continue;
            }
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const int direction = event.wheel.y > 0.0F ? 1 : -1;
            const int nextLevel = std::clamp(camera.targetZoomLevel + direction,
                                             0, static_cast<int>(kCameraZoomLevels.size()) - 1);
            if (nextLevel != camera.targetZoomLevel) {
                camera.zoomAnchorScreen = {mouseX, mouseY};
                camera.zoomTransitionStart = camera.zoom;
                camera.zoomTransitionTarget = kCameraZoomLevels[static_cast<std::size_t>(nextLevel)];
                camera.zoomTransitionElapsed = 0.0;
                camera.zoomTransitioning = true;
                camera.targetZoomLevel = nextLevel;
            }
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
                    result.commands.emplace_back(ColonizePlanet{world});
                } else if (interface.mode == InterfaceMode::PlaceBuilding) {
                    result.commands.emplace_back(PlaceBuilding{world});
                } else {
                    result.commands.emplace_back(SelectShip{world});
                }
            } else if (event.button.button == SDL_BUTTON_RIGHT &&
                       interface.mode == InterfaceMode::None) {
                result.commands.emplace_back(MoveShip{world});
            }
        }
    }

    const bool* keys = SDL_GetKeyboardState(nullptr);
    const double cameraSpeed = 520.0 * deltaSeconds / camera.zoom;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) camera.center.x -= cameraSpeed;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) camera.center.x += cameraSpeed;
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) camera.center.y -= cameraSpeed;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) camera.center.y += cameraSpeed;

    advanceZoomTransition(camera, deltaSeconds);

    return result;
}

} // namespace gm
