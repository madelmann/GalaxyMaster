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
    void drawGalaxy(const Galaxy& galaxy, const Faction& faction, const Ship& scout, const Camera& camera);
    void drawPlanet(const PlanetMap& map, const Camera& camera);
    void shutdown();

private:
    SDL_Renderer* renderer_{nullptr};
    std::array<SDL_Texture*, 42> planetTiles_{};
    void drawCircle(float x, float y, float radius);
    void drawLine(const Vec2& a, const Vec2& b);
    bool loadPlanetTiles();
};

} // namespace gm
