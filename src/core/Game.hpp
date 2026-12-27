#pragma once

#include "input/Input.hpp"
#include "render/Renderer.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include "world/Placement.hpp"
#include "ui/BottomPanel.hpp"
#include "core/GameContext.hpp"
#include "input/GameCommand.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

class Game {
public:
    bool initialize(ZoomMode zoomMode = ZoomMode::Continuous);
    int run();
    void shutdown();
    bool colonizePlanet(std::uint32_t planetId, std::uint32_t factionId);

private:
    SDL_Window* window_{nullptr};
    Renderer renderer_;
    Galaxy galaxy_;
    Faction player_;
    Ship scout_;
    Camera camera_;
    std::unordered_map<std::uint32_t, PlanetMap> planetMaps_;
    std::unordered_map<std::uint32_t, std::vector<SurfaceBuilding>> surfaceBuildings_;
    BottomPanel bottomPanel_;
    InterfaceState interface_;
    PlacementService placementService_;
    bool shipSelected_{true};
    bool running_{false};

    void discoverPlanets();
    bool placeCommandCenter(std::uint32_t planetId);
    void executeCommand(const QuitGame&);
    void executeCommand(const ResetCamera&);
    void executeCommand(const ToggleColonization&);
    void executeCommand(const ToggleBuildingPlacement&);
    void executeCommand(const PanCamera&);
    void executeCommand(const ZoomCameraContinuous&);
    void executeCommand(const ZoomCameraStepped&);
    void executeCommand(const UpdateCameraZoom&);
    void executeCommand(const SelectShip&);
    void executeCommand(const MoveShip&);
    void executeCommand(const PlaceBuilding&);
    void executeCommand(const ColonizePlanet&);
};

} // namespace gm
