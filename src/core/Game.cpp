#include "core/Game.hpp"
#include "navigation/Movement.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
#include <utility>

namespace gm {

bool Game::initialize(ZoomMode zoomMode) {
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

    GalaxyGenerationConfig galaxySetup;
    galaxySetup.seed = 20261227U;
    galaxySetup.additionalPlanetsByBiome = {8, 8, 8, 8};
    galaxySetup.halfWidth = 600.0;
    galaxySetup.halfHeight = 350.0;
    galaxySetup.homeworldExclusionRadius = 0.0;
    std::string galaxyError;
    if (!galaxy_.generate(galaxySetup, galaxyError)) {
        SDL_Log("%s", galaxyError.c_str());
        return false;
    }
    planetMaps_.clear();
    for (const Planet& planet : galaxy_.planets()) {
        PlanetMap map;
        const std::uint32_t mapSeed = galaxySetup.seed ^ (planet.id * 0x9E3779B9U);
        if (!generatePlanetMap(map, planet.type, mapSeed)) {
            SDL_Log("Could not generate surface map for planet %u.", planet.id);
            return false;
        }
        planetMaps_.emplace(planet.id, std::move(map));
    }

    player_.id = 1;
    player_.name = "Thea Union";
    player_.species = {"Thea", PlanetType::Thea};
    player_.homeworldId = 1;
    // This prototype milestone exposes the full generated galaxy overview.
    for (const Planet& planet : galaxy_.planets()) {
        player_.discoveredPlanetIds.push_back(planet.id);
    }

    scout_.id = 1;
    scout_.name = "Scout 01";
    scout_.radius = 1.2;
    scout_.position = {105.0, 40.0};
    scout_.destination = scout_.position;

    camera_.center = {0.0, 0.0};
    camera_.zoomMode = zoomMode;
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

        const InputResult input = processInput(camera_, scout_, shipSelected_,
                                               buildingPlacementMode_, deltaSeconds);
        if (input.quit) running_ = false;
        if (input.resetCamera) camera_.center = {0.0, 0.0};

        const Planet* homeworld = galaxy_.findPlanet(player_.homeworldId);
        const auto homeworldMapIt = planetMaps_.find(player_.homeworldId);
        const PlanetMap* homeworldMap = homeworldMapIt == planetMaps_.end()
                                            ? nullptr
                                            : &homeworldMapIt->second;
        constexpr double kBuildingPlacementMinPlanetDiameter = 480.0;
        const auto canPlaceBuilding = [&](const SurfaceBuilding& building) {
            if (!homeworld || !homeworldMap || homeworld->radius * 2.0 * camera_.zoom <
                                  kBuildingPlacementMinPlanetDiameter) return false;
            if (building.footprint.empty()) return false;

            for (const TileOffset& offset : building.footprint) {
                const int tileX = building.tileX + offset.x;
                const int tileY = building.tileY + offset.y;
                if (!planetMapTileIsWithinPlanet(*homeworld, *homeworldMap, tileX, tileY) ||
                    !homeworldMap->at(tileX, tileY).passable) return false;
            }

            return std::none_of(surfaceBuildings_.begin(), surfaceBuildings_.end(),
                                [&](const SurfaceBuilding& placed) {
                                    return std::any_of(building.footprint.begin(), building.footprint.end(),
                                                       [&](const TileOffset& candidateOffset) {
                                        const int candidateX = building.tileX + candidateOffset.x;
                                        const int candidateY = building.tileY + candidateOffset.y;
                                        return std::any_of(placed.footprint.begin(), placed.footprint.end(),
                                                           [&](const TileOffset& placedOffset) {
                                            return candidateX == placed.tileX + placedOffset.x &&
                                                   candidateY == placed.tileY + placedOffset.y;
                                        });
                                    });
                                });
        };

        if (input.placeBuildingRequested && buildingPlacementMode_) {
            SurfaceBuilding building;
            if (homeworld && homeworldMap &&
                planetMapCoordinatesAtWorldPosition(*homeworld, *homeworldMap,
                                                    input.placementWorldPosition,
                                                    building.tileX, building.tileY) &&
                canPlaceBuilding(building)) {
                surfaceBuildings_.push_back(building);
            }
        }

        navigation::updateShip(scout_, deltaSeconds);
        discoverPlanets();

        int width = 0, height = 0;
        SDL_GetWindowSize(window_, &width, &height);
        camera_.screenWidth = width;
        camera_.screenHeight = height;

        std::optional<BuildingPlacementPreview> placementPreview;
        if (buildingPlacementMode_ && homeworld && homeworldMap) {
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            SurfaceBuilding candidate;
            if (planetMapCoordinatesAtWorldPosition(*homeworld, *homeworldMap,
                                                    camera_.screenToWorld({mouseX, mouseY}),
                                                    candidate.tileX, candidate.tileY)) {
                placementPreview = BuildingPlacementPreview{candidate, canPlaceBuilding(candidate)};
            }
        }
        renderer_.draw(galaxy_, player_, scout_, planetMaps_, surfaceBuildings_,
                       placementPreview ? &*placementPreview : nullptr, camera_);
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
