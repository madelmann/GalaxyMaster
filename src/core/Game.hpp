#pragma once

// library includes
#include <unordered_map>
#include <vector>

// project includes
#include "ai/NeutralAI.hpp"
#include "core/GameCommand.hpp"
#include "core/GameContext.hpp"
#include "core/MatchSetup.hpp"
#include "core/Platform.hpp"
#include "core/WorldRules.hpp"
#include "core/WorldState.hpp"
#include "input/Input.hpp"
#include "input/ViewCommand.hpp"
#include "render/PresentationState.hpp"
#include "render/Renderer.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Galaxy.hpp"
#include "world/Placement.hpp"
#include "world/PlanetMap.hpp"

namespace gm
{

    class Game
    {
     public:
        bool initialize( ZoomMode zoomMode = ZoomMode::Stepped );
        int  run();
        void shutdown();

     private:
        Platform               platform_;
        Renderer               renderer_;
        WorldState             world_;
        BottomPanel            bottomPanel_;
        InterfaceState         interface_;
        WorldRules             worldRules_;
        std::vector<NeutralAI> neutralAIs_;
        bool                   running_{ false };
        PresentationState      presentation_;

        // Drops a selected building that is gone and derives the construction menu.
        void updateSelection();
        void toggleMode( InterfaceMode mode );

        void executeCommand( const QuitGame& );
        void executeCommand( const ResetCamera& );
        void executeCommand( const JumpToFactionHomeworld& );
        void executeCommand( const CancelAction& );
        void executeCommand( const ToggleColonization& );
        void executeCommand( const ToggleDemolition& );
        void executeCommand( const ToggleResearchWindow& );
        void executeCommand( const ToggleBuildingPlacement& );
        void executeCommand( const PanCamera& );
        void executeCommand( const ZoomCameraContinuous& );
        void executeCommand( const ZoomCameraStepped& );
        void executeCommand( const SelectAt& );
        void executeCommand( const ContextClick& );

        // Hands a command to the rules and updates the interface if it was the local
        // player's. Every change to the match goes through here.
        void submit( const GameCommand& command );
        void updateCameraZoom( double deltaSeconds );
        void selectPlanetAt( const Vec2& worldPosition );
        bool selectShipAt( const Vec2& worldPosition );
    };

} // namespace gm
