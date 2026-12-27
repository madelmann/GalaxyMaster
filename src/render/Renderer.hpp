#pragma once

#include "render/Camera.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include <SDL3/SDL.h>
#include <array>
#include <string>
#include <vector>

namespace gm {

class Renderer {
public:
    bool initialize(SDL_Window* window);
    void draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout,
              const PlanetMap& homeworldMap, const std::vector<SurfaceBuilding>& buildings,
              const BuildingPlacementPreview* placementPreview, const Camera& camera);
    void shutdown();

private:
    SDL_Renderer* renderer_{nullptr};
    std::array<SDL_Texture*, 42> planetTiles_{};
    std::array<SDL_Texture*, 5> planetImages_{};
    std::array<float, 5> planetImageAspect_{};
    SDL_Texture* farPlanetImage_{nullptr};
    SDL_Texture* commandCenterImage_{nullptr};
    void drawCircle(float x, float y, float radius);
    void drawLine(const Vec2& a, const Vec2& b);
    void drawPlanetSurface(const Planet& planet, const PlanetMap& map, const Camera& camera,
                           float opacity);
    bool loadPlanetTiles();
    bool loadPlanetImages();
    bool loadBuildingImage();
};

} // namespace gm
