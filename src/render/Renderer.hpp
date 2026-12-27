#pragma once

#include "render/Camera.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include <SDL3/SDL.h>
#include <array>
#include <string>

namespace gm {

class Renderer {
public:
    bool initialize(SDL_Window* window);
    void draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout,
              const PlanetMap& homeworldMap, const Camera& camera);
    void shutdown();

private:
    SDL_Renderer* renderer_{nullptr};
    std::array<SDL_Texture*, 42> planetTiles_{};
    void drawCircle(float x, float y, float radius);
    void drawDisc(float x, float y, float radius);
    void drawLine(const Vec2& a, const Vec2& b);
    void drawPlanetSurface(const Planet& planet, const PlanetMap& map, const Camera& camera);
    bool loadPlanetTiles();
};

} // namespace gm
