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
constexpr double kFixedSimulationStep = 1.0 / 60.0;
}

bool Game::initialize(ZoomMode zoomMode) {
    if (!platform_.initialize(world_.camera.screenWidth, world_.camera.screenHeight)) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }
    if (!renderer_.initialize(platform_.window())) return false;

    const MatchSetup matchSetup = prototypeMatchSetup();
    std::string galaxyError;
    if (!worldRules_.initializeMatch(world_, matchSetup, galaxyError)) {
        SDL_Log("%s", galaxyError.c_str());
        return false;
    }

    world_.camera.center = {0.0, 0.0};
    world_.camera.zoomMode = zoomMode;
    running_ = true;
    return true;
}


void Game::executeCommand(const QuitGame&) {
    running_ = false;
}

void Game::executeCommand(const ResetCamera&) {
    world_.camera.center = {0.0, 0.0};
}

void Game::executeCommand(const ToggleColonization&) {
    interface_.buildingPlacementType = std::nullopt;
    interface_.mode = interface_.mode == InterfaceMode::Colonize
                          ? InterfaceMode::None
                          : InterfaceMode::Colonize;
}

void Game::executeCommand(const ToggleBuildingPlacement& command) {
    if (interface_.buildingPlacementType == command.buildingType) {
        interface_.mode = InterfaceMode::None;
        interface_.buildingPlacementType = std::nullopt;
    } else {
        interface_.mode = InterfaceMode::None;
        interface_.buildingPlacementType = command.buildingType;
    }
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
    if (command.controllerId != world_.localFactionId) return;
    world_.selectedShipIds.clear();
    for (auto& [shipId, ship] : world_.ships) {
        if (ship.factionId != command.controllerId) continue;
        const double hitRadius =
            std::max(ship.radius * 1.5, 28.0 / world_.camera.zoom);
        if (std::hypot(command.worldPosition.x - ship.position.x,
                        command.worldPosition.y - ship.position.y) < hitRadius) {
            world_.selectedShipIds.insert(shipId);
            break;
        }
    }
}

void Game::executeCommand(const MoveSelectedShips& command) {
    if (command.controllerId != world_.localFactionId) return;
    for (const std::uint32_t shipId : world_.selectedShipIds) {
        Ship* ship = world_.findShip(shipId);
        if (!ship || ship->factionId != command.controllerId) continue;
        ship->destination = command.destination;
        ship->hasDestination = true;
    }
}

void Game::executeCommand(const PlaceBuilding& command) {
    if (command.controllerId != world_.localFactionId) return;
    if (world_.camera.zoom < kZoomLevel2) return;
    if (worldRules_.placeBuildingAtWorldPosition(
            world_, command.controllerId, command.worldPosition, command.type)) {
        interface_.mode = InterfaceMode::None;
        interface_.buildingPlacementType = std::nullopt;
    }
}

void Game::executeCommand(const ColonizePlanet& command) {
    if (command.controllerId != world_.localFactionId) return;
    if (worldRules_.colonizePlanetAtWorldPosition(
            world_, command.controllerId, command.worldPosition)) {
        interface_.mode = InterfaceMode::None;
        interface_.buildingPlacementType = std::nullopt;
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

        const InputState inputState = platform_.pollInput();
        const InputResult input = processInput(
            world_.camera, bottomPanel_, interface_,
            world_.localFactionId, inputState, deltaSeconds);
        for (const GameCommand& command : input.commands) {
            std::visit([&](const auto& value) {
                executeCommand(value);
            }, command);
        }

        simulationAccumulator += deltaSeconds;
        while (simulationAccumulator >= kFixedSimulationStep) {
            executeCommand(UpdateCameraZoom{kFixedSimulationStep});
            worldRules_.updateEconomy(world_, kFixedSimulationStep);
            for (auto& [shipId, ship] : world_.ships) {
                navigation::updateShip(ship, kFixedSimulationStep);
                (void)shipId;
            }
            simulationAccumulator -= kFixedSimulationStep;
        }

        std::optional<PlacementPreview> placementPreview;
        if (interface_.buildingPlacementType) {
            const Vec2 mouse = platform_.getMouseScreenPosition();
            const Vec2 world = world_.camera.screenToWorld(mouse);
            if (world_.camera.zoom >= kZoomLevel2) {
                placementPreview = worldRules_.previewBuilding(
                    world_, world_.localFactionId, world,
                    *interface_.buildingPlacementType);
            }
        } else if (interface_.mode == InterfaceMode::Colonize) {
            const Vec2 mouse = platform_.getMouseScreenPosition();
            const Vec2 world = world_.camera.screenToWorld(mouse);
            placementPreview =
                worldRules_.previewColonization(world_, world);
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
