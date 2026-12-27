#pragma once

#include "input/Input.hpp"
#include "render/Renderer.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"

namespace gm {

class Game {
public:
    bool initialize();
    int run();
    void shutdown();

private:
    SDL_Window* window_{nullptr};
    Renderer renderer_;
    Galaxy galaxy_;
    Faction player_;
    Ship scout_;
    Camera camera_;
    Camera planetCamera_;
    PlanetMap planetMap_;
    bool shipSelected_{true};
    bool planetView_{false};
    bool running_{false};

    void discoverPlanets();
};

} // namespace gm
