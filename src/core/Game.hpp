#pragma once

#include "input/Input.hpp"
#include "render/Renderer.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

class Game {
public:
    bool initialize(ZoomMode zoomMode = ZoomMode::Continuous);
    int run();
    void shutdown();

private:
    SDL_Window* window_{nullptr};
    Renderer renderer_;
    Galaxy galaxy_;
    Faction player_;
    Ship scout_;
    Camera camera_;
    std::unordered_map<std::uint32_t, PlanetMap> planetMaps_;
    std::vector<SurfaceBuilding> surfaceBuildings_;
    bool shipSelected_{true};
    bool buildingPlacementMode_{false};
    bool running_{false};

    void discoverPlanets();
};

} // namespace gm
