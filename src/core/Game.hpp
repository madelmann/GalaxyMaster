#pragma once

#include "input/Input.hpp"
#include "render/Renderer.hpp"
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include "world/Placement.hpp"
#include "ui/BottomPanel.hpp"
#include "core/GameContext.hpp"
#include "core/WorldState.hpp"
#include "core/Platform.hpp"
#include "input/GameCommand.hpp"
#include "ai/NeutralAI.hpp"
#include "core/MatchSetup.hpp"
#include "core/WorldRules.hpp"
#include "render/PresentationState.hpp"

#include <unordered_map>
#include <vector>

namespace gm {

class Game {
public:
    bool initialize(ZoomMode zoomMode = ZoomMode::Stepped);
    int run();
    void shutdown();

private:
    Platform platform_;
    Renderer renderer_;
    WorldState world_;
    BottomPanel bottomPanel_;
    InterfaceState interface_;
    WorldRules worldRules_;
    std::vector<NeutralAI> neutralAIs_;
    bool running_{false};
    PresentationState presentation_;

    void toggleMode(InterfaceMode mode);

    void executeCommand(const QuitGame&);
    void executeCommand(const ResetCamera&);
    void executeCommand(const JumpToFactionHomeworld&);
    void executeCommand(const CancelAction&);
    void executeCommand(const ToggleColonization&);
    void executeCommand(const ToggleDemolition&);
    void executeCommand(const ToggleResearchWindow&);
    void executeCommand(const ToggleBuildingPlacement&);
    void executeCommand(const PanCamera&);
    void executeCommand(const ZoomCameraContinuous&);
    void executeCommand(const ZoomCameraStepped&);
    void executeCommand(const UpdateCameraZoom&);
    void executeCommand(const SelectPlanet&);
    void executeCommand(const SelectShip&);
    void executeCommand(const MoveSelectedShips&);
    void executeCommand(const ContextClick&);
    void executeCommand(const PlaceBuilding&);
    void executeCommand(const CancelConstruction&);
    void executeCommand(const DemolishBuilding&);
    void executeCommand(const SelectResearch&);
    void executeCommand(const ColonizePlanet&);
};

} // namespace gm
