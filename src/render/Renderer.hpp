#pragma once

#include "render/Camera.hpp"
#include "world/Galaxy.hpp"
#include <SDL3/SDL.h>
#include <string>

namespace gm {

class Renderer {
public:
    bool initialize(SDL_Window* window);
    void draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout, const Camera& camera);
    void shutdown();

private:
    SDL_Renderer* renderer_{nullptr};
    void drawCircle(float x, float y, float radius);
    void drawLine(const Vec2& a, const Vec2& b);
};

} // namespace gm
