#pragma once

// library includes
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
#include "ui/StartScreen.hpp"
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
        enum class Screen
        {
            Start,
            Match, // The simulation only runs on this screen.
        };

        Platform               platform_;
        Renderer               renderer_;
        WorldState             world_;
        BottomPanel            bottomPanel_;
        InterfaceState         interface_;
        WorldRules             worldRules_;
        std::vector<NeutralAI> neutralAIs_;
        bool                   running_{ false };
        PresentationState      presentation_;
        Screen                 screen_{ Screen::Start };
        StartScreen            startScreen_;
        StartScreenState       startState_;
        double                 simulationAccumulator_{ 0.0 };
        // Corners of the area that contains all planets.
        Vec2 galaxyMinimum_;
        Vec2 galaxyMaximum_;

        void updateStartScreen( const InputState& inputState );
        void activate( const StartButton& button );
        void startMatch();
        void updateMatch( const InputState& inputState, double deltaSeconds );
        void panCamera( const Vec2& direction, double deltaSeconds );

        // Drops a selected building that is gone and derives the construction menu.
        void updateSelection();
        void toggleMode( InterfaceMode mode );

        void executeCommand( const OpenStartScreen& );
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
        // What a click at this position would select, or null.
        const Planet* selectablePlanetAt( const Vec2& worldPosition ) const;
        const Ship*   selectableShipAt( const Vec2& worldPosition ) const;
        CursorShape   cursorFor( const InputState& inputState, const PlacementPreview* placementPreview ) const;
    };

} // namespace gm
