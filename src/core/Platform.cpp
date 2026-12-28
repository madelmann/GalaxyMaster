#include "core/Platform.hpp"

namespace gm {

bool Platform::initialize(int width, int height) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    window_ = SDL_CreateWindow(
        "Galaxy Master 0.1", width, height, SDL_WINDOW_RESIZABLE);
    return window_ != nullptr;
}

void Platform::shutdown() {
    if (window_) SDL_DestroyWindow(window_);
    window_ = nullptr;
    SDL_Quit();
}

void Platform::getWindowSize(int& width, int& height) const {
    width = 0;
    height = 0;
    if (window_) SDL_GetWindowSize(window_, &width, &height);
}

Vec2 Platform::getMouseScreenPosition() const {
    float x = 0.0F;
    float y = 0.0F;
    SDL_GetMouseState(&x, &y);
    return {x, y};
}

} // namespace gm
