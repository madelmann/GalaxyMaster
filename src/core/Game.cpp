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
const std::vector<BuildingInstance> kNoBuildings;
constexpr double kFixedSimulationStep = 1.0 / 60.0;
}

bool Game::initialize(ZoomMode zoomMode) {
    if (!platform_.initialize(world_.camera.screenWidth, world_.camera.screenHeight)) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }
    if (!renderer_.initialize(platform_.window())) return false;

    GalaxyGenerationConfig galaxySetup;
    galaxySetup.seed = 20261227U;
    galaxySetup.additionalPlanetsByBiome = {8, 8, 8, 8};
    galaxySetup.halfWidth = 600.0;
    galaxySetup.halfHeight = 350.0;
    galaxySetup.homeworldExclusionRadius = 0.0;
    std::string galaxyError;
    if (!world_.galaxy.generate(galaxySetup, galaxyError)) {
        SDL_Log("%s", galaxyError.c_str());
        return false;
    }
    world_.planetMaps.clear();
    for (const Planet& planet : world_.galaxy.planets()) {
        PlanetMap map;
        const std::uint32_t mapSeed = galaxySetup.seed ^ (planet.id * 0x9E3779B9U);
        const int mapSize = planetMapSizeForRadius(planet.radius);
        if (!generatePlanetMap(map, planet.type, mapSeed, mapSize)) {
            SDL_Log("Could not generate surface map for planet %u.", planet.id);
            return false;
        }
        world_.planetMaps.emplace(planet.id, std::move(map));
    }

    world_.localFaction.id = 1;
    world_.localFaction.name = "Thea Union";
    world_.localFaction.species = {"Thea", PlanetType::Thea};
    world_.localFaction.homeworldId = 1;
    // This prototype milestone exposes the full generated galaxy overview.
    for (const Planet& planet : world_.galaxy.planets()) {
        world_.localFaction.discoveredPlanetIds.push_back(planet.id);
    }

    world_.scout.id = 1;
    world_.scout.factionId = world_.localFaction.id;
    world_.scout.name = "Scout 01";
    world_.scout.radius = 1.2;
    world_.scout.position = {105.0, 40.0};
    world_.scout.destination = world_.scout.position;

    world_.camera.center = {0.0, 0.0};
    world_.camera.zoomMode = zoomMode;
    if (!placeCommandCenter(world_.localFaction.homeworldId)) {
        SDL_Log("Could not place the command centre on the homeworld.");
        return false;
    }
    discoverPlanets();
    running_ = true;
    return true;
}

void Game::discoverPlanets() {
    for (const Planet& planet : world_.galaxy.planets()) {
        const double d = navigation::distance(world_.scout.position, planet.position);
        if (d <= world_.scout.sensorRange &&
            std::find(world_.localFaction.discoveredPlanetIds.begin(), world_.localFaction.discoveredPlanetIds.end(), planet.id) == world_.localFaction.discoveredPlanetIds.end()) {
            world_.localFaction.discoveredPlanetIds.push_back(planet.id);
            SDL_Log("Discovered planet %u (%s)", planet.id, planetTypeName(planet.type));
        }
    }
}

bool Game::placeCommandCenter(std::uint32_t planetId) {
    const Planet* planet = world_.galaxy.findPlanet(planetId);
    auto mapIt = world_.planetMaps.find(planetId);
    if (!planet || mapIt == world_.planetMaps.end()) return false;

    std::vector<BuildingInstance>& existingBuildings = world_.buildings[planetId];
    if (!existingBuildings.empty()) return true;

    const std::optional<SurfaceBuilding> commandCenter =
        placementService_.findCommandCenter(*planet, mapIt->second, existingBuildings);
    if (!commandCenter) return false;
    BuildingInstance instance;
    instance.tileX = commandCenter->tileX;
    instance.tileY = commandCenter->tileY;
    instance.visualWidthTiles = commandCenter->visualWidthTiles;
    instance.visualHeightTiles = commandCenter->visualHeightTiles;
    instance.footprint = commandCenter->footprint;
    instance.id = world_.nextBuildingId++;
    instance.factionId = planet->ownerFactionId;
    instance.type = BuildingType::CommandCenter;
    existingBuildings.push_back(instance);
    return true;
}

bool Game::colonizePlanet(std::uint32_t planetId, std::uint32_t factionId) {
    Planet* planet = world_.galaxy.findPlanet(planetId);
    if (!planet) return false;
    if (planet->ownerFactionId != 0) return false;
    planet->ownerFactionId = factionId;
    world_.buildings[planetId].clear();
    return placeCommandCenter(planetId);
}

void Game::executeCommand(const QuitGame&) {
    running_ = false;
}

void Game::executeCommand(const ResetCamera&) {
    world_.camera.center = {0.0, 0.0};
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
    world_.camera.center.x += command.delta.x;
    world_.camera.center.y += command.delta.y;
}

void Game::executeCommand(const ZoomCameraContinuous& command) {
    const Vec2 before = world_.camera.screenToWorld(command.anchor);
    world_.camera.zoom = std::clamp(
        world_.camera.zoom * command.factor, kMinCameraZoom, kMaxCameraZoom);
    const Vec2 after = world_.camera.screenToWorld(command.anchor);
    world_.camera.center += before - after;
    world_.camera.zoomTransitioning = false;
}

void Game::executeCommand(const ZoomCameraStepped& command) {
    if (world_.camera.zoomTransitioning) {
        const double zoomDistance =
            world_.camera.zoomTransitionTarget - world_.camera.zoomTransitionStart;
        const double progress = zoomDistance == 0.0
                                    ? 1.0
                                    : (world_.camera.zoom - world_.camera.zoomTransitionStart) /
                                          zoomDistance;
        if (progress < 0.75) return;
    }

    const int nextLevel = std::clamp(
        world_.camera.targetZoomLevel + command.direction,
        0,
        static_cast<int>(kCameraZoomLevels.size()) - 1);
    if (nextLevel == world_.camera.targetZoomLevel) return;

    world_.camera.zoomAnchorScreen = command.anchor;
    world_.camera.zoomTransitionStart = world_.camera.zoom;
    world_.camera.zoomTransitionTarget =
        kCameraZoomLevels[static_cast<std::size_t>(nextLevel)];
    world_.camera.zoomTransitionElapsed = 0.0;
    world_.camera.zoomTransitioning = true;
    world_.camera.targetZoomLevel = nextLevel;
}

void Game::executeCommand(const UpdateCameraZoom& command) {
    if (!world_.camera.zoomTransitioning) return;

    constexpr double kZoomTransitionSeconds = 1.0;
    const Vec2 before = world_.camera.screenToWorld(world_.camera.zoomAnchorScreen);
    world_.camera.zoomTransitionElapsed = std::min(
        world_.camera.zoomTransitionElapsed + command.deltaSeconds,
        kZoomTransitionSeconds);
    const double t = world_.camera.zoomTransitionElapsed / kZoomTransitionSeconds;
    const double eased = t * t * (3.0 - 2.0 * t);
    world_.camera.zoom = world_.camera.zoomTransitionStart +
                   (world_.camera.zoomTransitionTarget - world_.camera.zoomTransitionStart) *
                       eased;
    const Vec2 after = world_.camera.screenToWorld(world_.camera.zoomAnchorScreen);
    world_.camera.center += before - after;

    if (world_.camera.zoomTransitionElapsed >= kZoomTransitionSeconds) {
        world_.camera.zoom = world_.camera.zoomTransitionTarget;
        world_.camera.zoomTransitioning = false;
    }
}

void Game::executeCommand(const SelectShip& command) {
    if (command.controllerId != world_.localFaction.id) return;
    const double hitRadius =
        std::max(world_.scout.radius * 1.5, 28.0 / world_.camera.zoom);
    shipSelected_ =
        std::hypot(command.worldPosition.x - world_.scout.position.x,
                   command.worldPosition.y - world_.scout.position.y) < hitRadius;
}

void Game::executeCommand(const MoveShip& command) {
    if (command.controllerId != world_.localFaction.id) return;
    if (world_.scout.factionId != command.controllerId) return;
    if (!shipSelected_) return;
    world_.scout.destination = command.destination;
    world_.scout.hasDestination = true;
}

void Game::executeCommand(const PlaceBuilding& command) {
    if (command.controllerId != world_.localFaction.id) return;
    for (const Planet& planet : world_.galaxy.planets()) {
        const double dx = command.worldPosition.x - planet.position.x;
        const double dy = command.worldPosition.y - planet.position.y;
        if (dx * dx + dy * dy > planet.radius * planet.radius ||
            planet.ownerFactionId != world_.localFaction.id) {
            continue;
        }

        const auto mapIt = world_.planetMaps.find(planet.id);
        if (mapIt == world_.planetMaps.end()) return;
        if (world_.camera.zoom < kZoomLevel2) return;

        const auto existingIt = world_.buildings.find(planet.id);
        const std::vector<BuildingInstance>& existing =
            existingIt == world_.buildings.end()
                ? kNoBuildings
                : existingIt->second;
        const std::optional<PlacementPreview> preview =
            placementService_.previewSurfaceBuilding(
                planet, mapIt->second, command.worldPosition, existing);
        if (preview && preview->canPlace) {
            BuildingInstance instance;
            instance.tileX = preview->building.tileX;
            instance.tileY = preview->building.tileY;
            instance.visualWidthTiles = preview->building.visualWidthTiles;
            instance.visualHeightTiles = preview->building.visualHeightTiles;
            instance.footprint = preview->building.footprint;
            instance.id = world_.nextBuildingId++;
            instance.factionId = world_.localFaction.id;
            instance.type = BuildingType::CommandCenter;
            world_.buildings[planet.id].push_back(instance);
            interface_.mode = InterfaceMode::None;
        }
        break;
    }
}

void Game::executeCommand(const ColonizePlanet& command) {
    if (command.controllerId != world_.localFaction.id) return;
    for (const Planet& planet : world_.galaxy.planets()) {
        const double dx = command.worldPosition.x - planet.position.x;
        const double dy = command.worldPosition.y - planet.position.y;
        if (dx * dx + dy * dy <= planet.radius * planet.radius &&
            planet.ownerFactionId == 0) {
            if (colonizePlanet(planet.id, world_.localFaction.id)) {
                interface_.mode = InterfaceMode::None;
            }
            break;
        }
    }
}

int Game::run() {
    using clock = std::chrono::steady_clock;
    auto previous = clock::now();
    double simulationAccumulator = 0.0;

    while (running_) {
        const auto now = clock::now();
        const double deltaSeconds = std::clamp(std::chrono::duration<double>(now - previous).count(), 0.0, 0.05);
        previous = now;

        int width = 0, height = 0;
        platform_.getWindowSize(width, height);
        world_.camera.screenWidth = width;
        world_.camera.screenHeight = height;
        bottomPanel_.layout(width, height);

        const InputResult input = processInput(
            world_.camera, bottomPanel_, interface_,
            world_.localFaction.id, deltaSeconds);
        for (const GameCommand& command : input.commands) {
            std::visit([&](const auto& value) {
                executeCommand(value);
            }, command);
        }

        simulationAccumulator += deltaSeconds;
        while (simulationAccumulator >= kFixedSimulationStep) {
            executeCommand(UpdateCameraZoom{kFixedSimulationStep});
            navigation::updateShip(world_.scout, kFixedSimulationStep);
            discoverPlanets();
            simulationAccumulator -= kFixedSimulationStep;
        }

        std::optional<PlacementPreview> placementPreview;
        if (interface_.mode == InterfaceMode::PlaceBuilding) {
            const Vec2 mouse = platform_.getMouseScreenPosition();
            const Vec2 world = world_.camera.screenToWorld(mouse);
            for (const Planet& planet : world_.galaxy.planets()) {
                const double dx = world.x - planet.position.x;
                const double dy = world.y - planet.position.y;
                if (dx * dx + dy * dy > planet.radius * planet.radius ||
                    planet.ownerFactionId != world_.localFaction.id ||
                    world_.camera.zoom < kZoomLevel2) {
                    continue;
                }
                const auto mapIt = world_.planetMaps.find(planet.id);
                if (mapIt == world_.planetMaps.end()) continue;
                const auto existingIt = world_.buildings.find(planet.id);
                const std::vector<BuildingInstance>& existing =
                    existingIt == world_.buildings.end()
                        ? kNoBuildings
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
            const Vec2 mouse = platform_.getMouseScreenPosition();
            const Vec2 world = world_.camera.screenToWorld(mouse);
            for (const Planet& planet : world_.galaxy.planets()) {
                const double dx = world.x - planet.position.x;
                const double dy = world.y - planet.position.y;
                if (dx * dx + dy * dy > planet.radius * planet.radius ||
                    planet.ownerFactionId != 0) {
                    continue;
                }
                const auto mapIt = world_.planetMaps.find(planet.id);
                if (mapIt == world_.planetMaps.end()) continue;
                std::vector<BuildingInstance> noExistingBuildings;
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
            world_,
            bottomPanel_,
            interface_,
            placementPreview ? &*placementPreview : nullptr};
        renderer_.draw(context);
    }
    return 0;
}

void Game::shutdown() {
    renderer_.shutdown();
    platform_.shutdown();
}

} // namespace gm
