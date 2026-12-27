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
        const int mapSize = planetMapSizeForRadius(planet.radius);
        if (!generatePlanetMap(map, planet.type, mapSeed, mapSize)) {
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

void Game::executeCommand(const QuitGame&) {
    running_ = false;
}

void Game::executeCommand(const ResetCamera&) {
    camera_.center = {0.0, 0.0};
}

void Game::executeCommand(const ToggleColonization&) {
    interface_.mode = interface_.mode == InterfaceMode::Colonize
                          ? InterfaceMode::None
                          : InterfaceMode::Colonize;
}

void Game::executeCommand(const ToggleBuildingPlacement&) {
    interface_.mode = interface_.mode == InterfaceMode::PlaceBuilding
                          ? InterfaceMode::None
                          : InterfaceMode::PlaceBuilding;
}

void Game::executeCommand(const PanCamera& command) {
    camera_.center.x += command.delta.x;
    camera_.center.y += command.delta.y;
}

void Game::executeCommand(const ZoomCameraContinuous& command) {
    const Vec2 before = camera_.screenToWorld(command.anchor);
    camera_.zoom = std::clamp(
        camera_.zoom * command.factor, kMinCameraZoom, kMaxCameraZoom);
    const Vec2 after = camera_.screenToWorld(command.anchor);
    camera_.center += before - after;
    camera_.zoomTransitioning = false;
}

void Game::executeCommand(const ZoomCameraStepped& command) {
    if (camera_.zoomTransitioning) {
        const double zoomDistance =
            camera_.zoomTransitionTarget - camera_.zoomTransitionStart;
        const double progress = zoomDistance == 0.0
                                    ? 1.0
                                    : (camera_.zoom - camera_.zoomTransitionStart) /
                                          zoomDistance;
        if (progress < 0.75) return;
    }

    const int nextLevel = std::clamp(
        camera_.targetZoomLevel + command.direction,
        0,
        static_cast<int>(kCameraZoomLevels.size()) - 1);
    if (nextLevel == camera_.targetZoomLevel) return;

    camera_.zoomAnchorScreen = command.anchor;
    camera_.zoomTransitionStart = camera_.zoom;
    camera_.zoomTransitionTarget =
        kCameraZoomLevels[static_cast<std::size_t>(nextLevel)];
    camera_.zoomTransitionElapsed = 0.0;
    camera_.zoomTransitioning = true;
    camera_.targetZoomLevel = nextLevel;
}

void Game::executeCommand(const UpdateCameraZoom& command) {
    if (!camera_.zoomTransitioning) return;

    constexpr double kZoomTransitionSeconds = 1.0;
    const Vec2 before = camera_.screenToWorld(camera_.zoomAnchorScreen);
    camera_.zoomTransitionElapsed = std::min(
        camera_.zoomTransitionElapsed + command.deltaSeconds,
        kZoomTransitionSeconds);
    const double t = camera_.zoomTransitionElapsed / kZoomTransitionSeconds;
    const double eased = t * t * (3.0 - 2.0 * t);
    camera_.zoom = camera_.zoomTransitionStart +
                   (camera_.zoomTransitionTarget - camera_.zoomTransitionStart) *
                       eased;
    const Vec2 after = camera_.screenToWorld(camera_.zoomAnchorScreen);
    camera_.center += before - after;

    if (camera_.zoomTransitionElapsed >= kZoomTransitionSeconds) {
        camera_.zoom = camera_.zoomTransitionTarget;
        camera_.zoomTransitioning = false;
    }
}

void Game::executeCommand(const SelectShip& command) {
    const double hitRadius =
        std::max(scout_.radius * 1.5, 28.0 / camera_.zoom);
    shipSelected_ =
        std::hypot(command.worldPosition.x - scout_.position.x,
                   command.worldPosition.y - scout_.position.y) < hitRadius;
}

void Game::executeCommand(const MoveShip& command) {
    if (!shipSelected_) return;
    scout_.destination = command.destination;
    scout_.hasDestination = true;
}

void Game::executeCommand(const PlaceBuilding& command) {
    for (const Planet& planet : galaxy_.planets()) {
        const double dx = command.worldPosition.x - planet.position.x;
        const double dy = command.worldPosition.y - planet.position.y;
        if (dx * dx + dy * dy > planet.radius * planet.radius ||
            planet.ownerFactionId != player_.id) {
            continue;
        }

        const auto mapIt = planetMaps_.find(planet.id);
        if (mapIt == planetMaps_.end()) return;
        if (camera_.zoom < kZoomLevel2) return;

        const auto existingIt = surfaceBuildings_.find(planet.id);
        const std::vector<SurfaceBuilding>& existing =
            existingIt == surfaceBuildings_.end()
                ? kNoSurfaceBuildings
                : existingIt->second;
        const std::optional<PlacementPreview> preview =
            placementService_.previewSurfaceBuilding(
                planet, mapIt->second, command.worldPosition, existing);
        if (preview && preview->canPlace) {
            surfaceBuildings_[planet.id].push_back(preview->building);
            interface_.mode = InterfaceMode::None;
        }
        break;
    }
}

void Game::executeCommand(const ColonizePlanet& command) {
    for (const Planet& planet : galaxy_.planets()) {
        const double dx = command.worldPosition.x - planet.position.x;
        const double dy = command.worldPosition.y - planet.position.y;
        if (dx * dx + dy * dy <= planet.radius * planet.radius &&
            planet.ownerFactionId == 0) {
            if (colonizePlanet(planet.id, player_.id)) {
                interface_.mode = InterfaceMode::None;
            }
            break;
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

        int width = 0, height = 0;
        SDL_GetWindowSize(window_, &width, &height);
        camera_.screenWidth = width;
        camera_.screenHeight = height;
        bottomPanel_.layout(width, height);

        const InputResult input = processInput(camera_, bottomPanel_, interface_, deltaSeconds);
        for (const GameCommand& command : input.commands) {
            std::visit([&](const auto& value) {
                executeCommand(value);
            }, command);
        }

        navigation::updateShip(scout_, deltaSeconds);
        discoverPlanets();

        std::optional<PlacementPreview> placementPreview;
        if (interface_.mode == InterfaceMode::PlaceBuilding) {
            float mouseX = 0.0F, mouseY = 0.0F;
            SDL_GetMouseState(&mouseX, &mouseY);
            const Vec2 world = camera_.screenToWorld({mouseX, mouseY});
            for (const Planet& planet : galaxy_.planets()) {
                const double dx = world.x - planet.position.x;
                const double dy = world.y - planet.position.y;
                if (dx * dx + dy * dy > planet.radius * planet.radius ||
                    planet.ownerFactionId != player_.id ||
                    camera_.zoom < kZoomLevel2) {
                    continue;
                }
                const auto mapIt = planetMaps_.find(planet.id);
                if (mapIt == planetMaps_.end()) continue;
                const auto existingIt = surfaceBuildings_.find(planet.id);
                const std::vector<SurfaceBuilding>& existing =
                    existingIt == surfaceBuildings_.end()
                        ? kNoSurfaceBuildings
                        : existingIt->second;
                placementPreview = placementService_.previewSurfaceBuilding(
                    planet, mapIt->second, world, existing);
                if (placementPreview) {
                    placementPreview->planetId =
                        std::optional<std::uint32_t>{planet.id};
                }
                break;
            }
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
                    placementPreview = PlacementPreview{
                        *candidate,
                        placementService_.canPlaceSurfaceBuilding(
                            planet, mapIt->second, *candidate, noExistingBuildings),
                        std::optional<std::uint32_t>{planet.id}};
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
