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
        bool initialize( ZoomMode zoomMode = ZoomMode::Stepped, bool fullscreen = false );
        int  run();
        void shutdown();

     private:
        enum class Screen
        {
            Start,
            Match, // The simulation only runs on this screen.
        };

        // --- Camera ---
        void panCamera( const Vec2& direction, double deltaSeconds );
        void updateCameraZoom( double deltaSeconds );
        // Holds edge scrolling back after the window has changed size, until the
        // pointer has been moved away from the edges.
        void updateEdgeScroll( InputState& inputState );

        // --- Interface ---
        CursorShape cursorFor( const InputState& inputState, const PlacementPreview* placementPreview ) const;
        void        toggleMode( InterfaceMode mode );

        // --- Match ---
        void startMatch();
        // Hands a command to the rules and updates the interface if it was the local
        // player's. Every change to the match goes through here.
        void submit( const GameCommand& command );
        void updateMatch( const InputState& inputState, double deltaSeconds );

        // --- Selection ---
        // What a click at this position would select, or null.
        const Planet* selectablePlanetAt( const Vec2& worldPosition ) const;
        const Ship*   selectableShipAt( const Vec2& worldPosition ) const;
        void          selectPlanetAt( const Vec2& worldPosition );
        bool          selectShipAt( const Vec2& worldPosition );
        // Drops a selected building that is gone and derives the construction menu.
        void updateSelection();

        // --- Start screen ---
        void activate( const StartButton& button );
        void updateStartScreen( const InputState& inputState );

        // --- View commands ---
        void executeCommand( const CancelAction& );
        void executeCommand( const ContextClick& );
        void executeCommand( const JumpToFactionHomeworld& );
        void executeCommand( const OpenStartScreen& );
        void executeCommand( const PanCamera& );
        void executeCommand( const ResetCamera& );
        void executeCommand( const SelectAt& );
        void executeCommand( const ToggleBuildingPlacement& );
        void executeCommand( const ToggleColonization& );
        void executeCommand( const ToggleDemolition& );
        void executeCommand( const ToggleResearchWindow& );
        void executeCommand( const ZoomCameraContinuous& );
        void executeCommand( const ZoomCameraStepped& );

        BottomPanel mBottomPanel;
        // Where the pointer was, and the screen size, when the window last changed.
        Vec2 mEdgeScrollPointer;
        bool mEdgeScrollReady{ false };
        Vec2 mEdgeScrollScreen;
        // Corners of the area that contains all planets.
        Vec2                   mGalaxyMaximum;
        Vec2                   mGalaxyMinimum;
        InterfaceState         mInterface;
        std::vector<NeutralAI> mNeutralAIs;
        Platform               mPlatform;
        PresentationState      mPresentation;
        Renderer               mRenderer;
        bool                   mRunning{ false };
        Screen                 mScreen{ Screen::Start };
        double                 mSimulationAccumulator{ 0.0 };
        StartScreen            mStartScreen;
        StartScreenState       mStartState;
        WorldState             mWorld;
        WorldRules             mWorldRules;
    };

} // namespace gm
