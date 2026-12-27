#include "input/Input.hpp"

#include <algorithm>
#include <cmath>

namespace gm {

InputResult processInput(Camera& camera, Ship& scout, bool& shipSelected, double deltaSeconds) {
    InputResult result;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) result.quit = true;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) result.quit = true;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_HOME) result.resetCamera = true;
        if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const Vec2 before = camera.screenToWorld({mouseX, mouseY});
            camera.zoom = std::clamp(camera.zoom * std::pow(1.12, event.wheel.y),
                                     kMinCameraZoom, kMaxCameraZoom);
            const Vec2 after = camera.screenToWorld({mouseX, mouseY});
            camera.center += before - after;
        }

        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            const Vec2 world = camera.screenToWorld({event.button.x, event.button.y});
            if (event.button.button == SDL_BUTTON_LEFT) {
                const double hitRadius = std::max(scout.radius * 1.5, 28.0 / camera.zoom);
                shipSelected = std::hypot(world.x - scout.position.x, world.y - scout.position.y) < hitRadius;
            } else if (event.button.button == SDL_BUTTON_RIGHT && shipSelected) {
                scout.destination = world;
                scout.hasDestination = true;
            }
        }
    }

    const bool* keys = SDL_GetKeyboardState(nullptr);
    const double cameraSpeed = 520.0 * deltaSeconds / camera.zoom;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) camera.center.x -= cameraSpeed;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) camera.center.x += cameraSpeed;
    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) camera.center.y -= cameraSpeed;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) camera.center.y += cameraSpeed;

    return result;
}

} // namespace gm
