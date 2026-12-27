#include "core/Game.hpp"
#include "navigation/Movement.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
#include <utility>
#include <variant>

namespace gm {

namespace {
const std::vector<SurfaceBuilding> kNoSurfaceBuildings;
}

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
    if (!placeCommandCenter(player_.homeworldId)) {
        SDL_Log("Could not place the command centre on the homeworld.");
        return false;
    }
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

bool Game::placeCommandCenter(std::uint32_t planetId) {
    const Planet* planet = galaxy_.findPlanet(planetId);
    auto mapIt = planetMaps_.find(planetId);
    if (!planet || mapIt == planetMaps_.end()) return false;

    std::vector<SurfaceBuilding>& existingBuildings = surfaceBuildings_[planetId];
    if (!existingBuildings.empty()) return true;

    const std::optional<SurfaceBuilding> commandCenter =
        placementService_.findCommandCenter(*planet, mapIt->second, existingBuildings);
    if (!commandCenter) return false;
    existingBuildings.push_back(*commandCenter);
    return true;
}

bool Game::colonizePlanet(std::uint32_t planetId, std::uint32_t factionId) {
    Planet* planet = galaxy_.findPlanet(planetId);
    if (!planet) return false;
    if (planet->ownerFactionId != 0) return false;
    planet->ownerFactionId = factionId;
    surfaceBuildings_[planetId].clear();
    return placeCommandCenter(planetId);
}

int Game::run() {
    using clock = std::chrono::steady_clock;
    auto previous = clock::now();

    while (running_) {
        const auto now = clock::now();
        const double deltaSeconds = std::clamp(std::chrono::duration<double>(now - previous).count(), 0.0, 0.05);
        previous = now;

        int width = 0, height = 0;
        SDL_GetWindowSize(window_, &width, &height);
        camera_.screenWidth = width;
        camera_.screenHeight = height;
        bottomPanel_.layout(width, height);

        const InputResult input = processInput(camera_, bottomPanel_, interface_, deltaSeconds);
        for (const GameCommand& command : input.commands) {
            std::visit([&](const auto& value) {
                using Command = std::remove_cv_t<std::remove_reference_t<decltype(value)>>;
                if constexpr (std::is_same_v<Command, QuitGame>) {
                    running_ = false;
                } else if constexpr (std::is_same_v<Command, ResetCamera>) {
                    camera_.center = {0.0, 0.0};
                } else if constexpr (std::is_same_v<Command, ToggleColonization>) {
                    interface_.mode = interface_.mode == InterfaceMode::Colonize
                                          ? InterfaceMode::None
                                          : InterfaceMode::Colonize;
                } else if constexpr (std::is_same_v<Command, ToggleBuildingPlacement>) {
                    interface_.mode = interface_.mode == InterfaceMode::PlaceBuilding
                                          ? InterfaceMode::None
                                          : InterfaceMode::PlaceBuilding;
                } else if constexpr (std::is_same_v<Command, SelectShip>) {
                    const double hitRadius =
                        std::max(scout_.radius * 1.5, 28.0 / camera_.zoom);
                    shipSelected_ =
                        std::hypot(value.worldPosition.x - scout_.position.x,
                                   value.worldPosition.y - scout_.position.y) < hitRadius;
                } else if constexpr (std::is_same_v<Command, MoveShip>) {
                    if (shipSelected_) {
                        scout_.destination = value.destination;
                        scout_.hasDestination = true;
                    }
                } else if constexpr (std::is_same_v<Command, PlaceBuilding>) {
                    const Planet* homeworld = galaxy_.findPlanet(player_.homeworldId);
                    const auto mapIt = homeworld
                                           ? planetMaps_.find(homeworld->id)
                                           : planetMaps_.end();
                    if (homeworld && mapIt != planetMaps_.end() &&
                        homeworld->radius * 2.0 * camera_.zoom >= 480.0) {
                        const auto existingIt =
                            surfaceBuildings_.find(player_.homeworldId);
                        const std::vector<SurfaceBuilding>& existing =
                            existingIt == surfaceBuildings_.end()
                                ? kNoSurfaceBuildings
                                : existingIt->second;
                        const std::optional<BuildingPlacementPreview> preview =
                            placementService_.previewSurfaceBuilding(
                                *homeworld, mapIt->second, value.worldPosition, existing);
                        if (preview && preview->canPlace) {
                            surfaceBuildings_[player_.homeworldId].push_back(preview->building);
                        }
                    }
                } else if constexpr (std::is_same_v<Command, ColonizePlanet>) {
                    for (const Planet& planet : galaxy_.planets()) {
                        const double dx =
                            value.worldPosition.x - planet.position.x;
                        const double dy =
                            value.worldPosition.y - planet.position.y;
                        if (dx * dx + dy * dy <= planet.radius * planet.radius &&
                            planet.ownerFactionId == 0) {
                            colonizePlanet(planet.id, player_.id);
                            break;
                        }
                    }
                }
            }, command);
        }

        const Planet* homeworld = galaxy_.findPlanet(player_.homeworldId);
        const auto homeworldMapIt = planetMaps_.find(player_.homeworldId);
        const PlanetMap* homeworldMap = homeworldMapIt == planetMaps_.end()
                                            ? nullptr
                                            : &homeworldMapIt->second;
        navigation::updateShip(scout_, deltaSeconds);
        discoverPlanets();

        std::optional<BuildingPlacementPreview> placementPreview;
        if (interface_.mode == InterfaceMode::PlaceBuilding &&
            homeworld && homeworldMap &&
            homeworld->radius * 2.0 * camera_.zoom >= 480.0) {
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const auto existingIt = surfaceBuildings_.find(player_.homeworldId);
            const std::vector<SurfaceBuilding>& existing =
                existingIt == surfaceBuildings_.end()
                    ? kNoSurfaceBuildings
                    : existingIt->second;
            placementPreview = placementService_.previewSurfaceBuilding(
                *homeworld, *homeworldMap,
                camera_.screenToWorld({mouseX, mouseY}), existing);
            if (placementPreview) placementPreview->planetId = 0;
        } else if (interface_.mode == InterfaceMode::Colonize) {
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const Vec2 world = camera_.screenToWorld({mouseX, mouseY});
            for (const Planet& planet : galaxy_.planets()) {
                const double dx = world.x - planet.position.x;
                const double dy = world.y - planet.position.y;
                if (dx * dx + dy * dy > planet.radius * planet.radius ||
                    planet.ownerFactionId != 0) {
                    continue;
                }
                const auto mapIt = planetMaps_.find(planet.id);
                if (mapIt == planetMaps_.end()) continue;
                std::vector<SurfaceBuilding> noExistingBuildings;
                const std::optional<SurfaceBuilding> candidate =
                    placementService_.findCommandCenter(
                        planet, mapIt->second, noExistingBuildings);
                if (candidate) {
                    placementPreview = BuildingPlacementPreview{
                        *candidate,
                        placementService_.canPlaceSurfaceBuilding(
                            planet, mapIt->second, *candidate, noExistingBuildings),
                        planet.id};
                }
                break;
            }
        }
        const GameContext context{
            galaxy_,
            planetMaps_,
            surfaceBuildings_,
            player_,
            scout_,
            camera_,
            bottomPanel_,
            interface_,
            placementPreview ? &*placementPreview : nullptr};
        renderer_.draw(context);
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
