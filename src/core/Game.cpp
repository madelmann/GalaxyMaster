#include "core/Game.hpp"
#include "navigation/Movement.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace gm {

bool Game::initialize() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    window_ = SDL_CreateWindow("Galaxy Master 0.1", camera_.screenWidth, camera_.screenHeight,
                               SDL_WINDOW_RESIZABLE);
    if (!window_) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }
    if (!renderer_.initialize(window_)) return false;

    std::string mapError;
    if (!loadPlanetMap("data/Planets/Planet10.pm", planetMap_, mapError)) {
        SDL_Log("%s", mapError.c_str());
        return false;
    }
    galaxy_.generate(20261227U, 90);

    player_.id = 1;
    player_.name = "Terran Union";
    player_.species = {"Terran", PlanetType::Terran};
    player_.homeworldId = 1;
    player_.discoveredPlanetIds.push_back(player_.homeworldId);

    scout_.id = 1;
    scout_.name = "Scout 01";
    scout_.radius = 1.2;
    scout_.position = {105.0, 40.0};
    scout_.destination = scout_.position;

    camera_.center = {0.0, 0.0};
    discoverPlanets();
    running_ = true;
    return true;
}

void Game::discoverPlanets() {
    for (const Planet& planet : galaxy_.planets()) {
        const double d = navigation::distance(scout_.position, planet.position);
        if (d <= scout_.sensorRange &&
            std::find(player_.discoveredPlanetIds.begin(), player_.discoveredPlanetIds.end(), planet.id) == player_.discoveredPlanetIds.end()) {
            player_.discoveredPlanetIds.push_back(planet.id);
            SDL_Log("Discovered planet %u (%s)", planet.id, planetTypeName(planet.type));
        }
    }
}

int Game::run() {
    using clock = std::chrono::steady_clock;
    auto previous = clock::now();

    while (running_) {
        const auto now = clock::now();
        const double deltaSeconds = std::clamp(std::chrono::duration<double>(now - previous).count(), 0.0, 0.05);
        previous = now;

        const InputResult input = processInput(camera_, scout_, shipSelected_, deltaSeconds);
        if (input.quit) running_ = false;
        if (input.resetCamera) camera_.center = {0.0, 0.0};

        navigation::updateShip(scout_, deltaSeconds);
        discoverPlanets();

        int width = 0, height = 0;
        SDL_GetWindowSize(window_, &width, &height);
        camera_.screenWidth = width;
        camera_.screenHeight = height;
        renderer_.draw(galaxy_, player_, scout_, planetMap_, camera_);
    }
    return 0;
}

void Game::shutdown() {
    renderer_.shutdown();
    if (window_) SDL_DestroyWindow(window_);
    window_ = nullptr;
    SDL_Quit();
}

} // namespace gm
