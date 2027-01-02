#pragma once

// library includes
#include <filesystem>
#include <vector>

// project includes
#include "ai/NeutralAI.hpp"
#include "audio/AudioPlayer.hpp"
#include "audio/BattleSounds.hpp"
#include "audio/MatchMood.hpp"
#include "audio/MusicDirector.hpp"
#include "audio/ShipVoices.hpp"
#include "core/GameCommand.hpp"
#include "core/GameContext.hpp"
#include "core/MatchSetup.hpp"
#include "core/Platform.hpp"
#include "core/SaveFolder.hpp"
#include "core/Settings.hpp"
#include "core/WorldRules.hpp"
#include "core/WorldState.hpp"
#include "input/Input.hpp"
#include "input/ViewCommand.hpp"
#include "render/PresentationState.hpp"
#include "render/Renderer.hpp"
#include "render/ShipGroups.hpp"
#include "ui/BottomPanel.hpp"
#include "ui/OptionsScreen.hpp"
#include "ui/QuickSelection.hpp"
#include "ui/ResultScreen.hpp"
#include "ui/SaveScreen.hpp"
#include "ui/StartScreen.hpp"
#include "world/Galaxy.hpp"
#include "world/Placement.hpp"
#include "world/PlanetMap.hpp"

namespace gm
{

    class Game
    {
     public:
        // The player's own settings replace these.
        bool initialize( const Settings& defaults );
        int  run();
        void shutdown();

     private:
        enum class Screen
        {
            Start,
            Match,  // The simulation only runs on this screen.
            Result, // The end of the match, shown on top of the paused map.
            Saves,  // The list of saved games.
            Options,
        };

        // --- Audio ---
        // Chooses the music for what is shown and sets the volume.
        void updateAudio( bool hasFocus, double deltaSeconds );

        // --- Camera ---
        // Keeps the view at the homeworld until there is a map of the galaxy.
        void limitCamera();
        void panCamera( const Vec2& direction, double deltaSeconds );
        void updateCameraZoom( double deltaSeconds );
        // Holds edge scrolling back after the window has changed size, until the
        // pointer has been moved away from the edges.
        void updateEdgeScroll( InputState& inputState );

        // --- Interface ---
        CursorShape cursorFor( const InputState& inputState, const PlacementPreview* placementPreview ) const;
        void        toggleMode( InterfaceMode mode );

        // --- Match ---
        void drawMatch( const PlacementPreview* placementPreview, const ResultView* result );
        void layoutPanel();
        // Shows the match in mWorld from its beginning or from where it was saved.
        void showMatch();
        // Lets the match go on by one fixed step.
        void simulateStep();
        void startMatch();
        // Hands a command to the rules and updates the interface if it was the local
        // player's. Every change to the match goes through here.
        void submit( const GameCommand& command );
        void updateMatch( const InputState& inputState, double deltaSeconds );
        void updateResultScreen( const InputState& inputState, double deltaSeconds );

        // --- Options ---
        // Makes changed settings take effect.
        void applySettings();
        void activate( const OptionsButton& button, const std::vector<OptionsRow>& rows );
        // The next key that is pressed becomes the one the player has clicked.
        void chooseKey( const InputState& inputState );
        // The place in the galaxy that a point of the minimap stands for.
        Vec2 minimapPosition( const Vec2& mapShare ) const;
        void openOptionsScreen();
        // Writes the settings whenever the player has changed any of them, on whatever screen.
        void saveChangedSettings();
        void updateOptionsScreen( const InputState& inputState );

        // --- Saved games ---
        // Overwrites the autosave with the running match, unless that has been decided.
        // Returns whether nothing is lost now when the match ends.
        bool autosave();
        void chooseSlot( int slot );
        bool loadMatch( int slot, std::string& error );
        // Shows a message about the result.
        void loadQuicksave();
        void openSaveScreen( SaveScreenMode mode );
        bool saveMatch( int slot, std::string& error ) const;
        void updateSaveScreen( const InputState& inputState );

        // --- Selection ---
        // The order that sends selected warships after the rival ship at this position, or
        // else against the planet in the galaxy view and the single building closer up.
        // Unless forced, only during a war, because the attack could start one.
        std::optional<GameCommand> attackAt( const Vec2& worldPosition, bool forced ) const;
        // The order that sends a selected colony ship to the planet at this position,
        // if it can be colonized.
        std::optional<ColonizePlanet> colonizationAt( const Vec2& worldPosition ) const;
        // Whether a selected ship has a weapon.
        bool hasSelectedWarship() const;
        // The completed building of another faction at this position that the player can see,
        // or null.
        // Where a building of this type would be placed: on the building whose picture is under
        // this position if it would replace that one, otherwise at the position itself.
        Vec2 placementPosition( const Vec2& worldPosition, BuildingType type ) const;
        // Where the building lies whose picture is under this position, because pictures reach
        // beyond their tiles. Without one the position itself.
        Vec2                    pointedPosition( const Vec2& worldPosition ) const;
        const BuildingInstance* rivalBuildingAt( const Vec2& worldPosition ) const;
        // What a click at this position would select, or null.
        const Planet* selectablePlanetAt( const Vec2& worldPosition ) const;
        void          selectPlanetAt( const Vec2& worldPosition );
        bool          selectShipAt( const Vec2& worldPosition, bool extendsSelection );
        void          selectShipsIn( const SelectionBox& box );
        // The visible own or rival ships shown at this position; empty if there are none.
        ShipGroup shipGroupAt( const Vec2& worldPosition, bool own ) const;
        // The orders in the info box: a planet's buildings, or a Starport's ships.
        std::vector<std::uint32_t> shownOrderIds() const;
        // Drops a selected building that is gone and derives the construction menu.
        void updateSelection();

        // --- Start screen ---
        void activate( const StartButton& button );
        void updateStartScreen( const InputState& inputState );

        // --- View commands ---
        void executeCommand( const AdjustOffer& );
        void executeCommand( const AdjustPeaceCredits& );
        void executeCommand( const AdjustPrice& );
        void executeCommand( const AdjustResearchOffer& );
        void executeCommand( const AdjustResearchPrice& );
        void executeCommand( const AdjustResearchTrade& );
        void executeCommand( const AdjustTrade& );
        void executeCommand( const CancelAction& );
        void executeCommand( const CenterCamera& );
        void executeCommand( const ChooseAttitude& );
        void executeCommand( const ContextClick& );
        void executeCommand( const CyclePlanets& );
        void executeCommand( const DismissNotice& );
        void executeCommand( const DragSelectionBox& );
        void executeCommand( const FinishSelectionBox& );
        void executeCommand( const OpenStartScreen& );
        void executeCommand( const PanCamera& );
        void executeCommand( const ProposePeace& );
        void executeCommand( const QuickLoad& );
        void executeCommand( const QuickSave& );
        void executeCommand( const RecallGroup& );
        void executeCommand( const ResetCamera& );
        void executeCommand( const SelectAt& );
        void executeCommand( const SendShipsToMinimap& );
        void executeCommand( const SetGameSpeed& );
        void executeCommand( const ShowTradePage& );
        void executeCommand( const StoreGroup& );
        void executeCommand( const ToggleBuildingPlacement& );
        void executeCommand( const ToggleDemolition& );
        void executeCommand( const ToggleDiplomacyWindow& );
        void executeCommand( const ToggleRepair& );
        void executeCommand( const ToggleResearchWindow& );
        void executeCommand( const ToggleTradeWindow& );
        void executeCommand( const TurnTradePage& );
        void executeCommand( const ZoomCameraContinuous& );
        void executeCommand( const ZoomCameraStepped& );

        AudioPlayer  mAudio;
        double       mAutosaveSeconds{ 0.0 }; // Since the last autosave.
        BattleSounds mBattleSounds;
        BottomPanel  mBottomPanel;
        Settings     mDefaultSettings; // From data/config.ini.
        // Where the pointer was, and the screen size, when the window last changed.
        Vec2                   mEdgeScrollPointer;
        bool                   mEdgeScrollReady{ false };
        Vec2                   mEdgeScrollScreen;
        InterfaceState         mInterface;
        int                    mFrameCount{ 0 }; // Since mFrameSeconds began.
        int                    mFrameRate{ 0 };
        double                 mFrameSeconds{ 0.0 };
        bool                   mLoadsQuicksave{ false }; // Once the commands of this frame are done.
        MatchMood              mMatchMood;
        MusicDirector          mMusicDirector{ std::random_device{}() };
        std::vector<NeutralAI> mNeutralAIs;
        NoticeLog              mNoticeLog;
        std::vector<Notice>    mNotices; // Shown in this frame.
        OptionsScreen          mOptionsScreen;
        OptionsScreenState     mOptionsState;
        Platform               mPlatform;
        PresentationState      mPresentation;
        Renderer               mRenderer;
        ResultScreen           mResultScreen;
        bool                   mRunning{ false };
        SaveFolder             mSaveFolder;
        SaveScreen             mSaveScreen;
        SaveScreenState        mSaveState;
        Screen                 mScreen{ Screen::Start };
        MatchResult            mShownResult{ MatchResult::Open }; // The result the player has already seen.
        Settings               mSavedSettings;                    // As they are in the player's file.
        Settings               mSettings;
        std::filesystem::path  mSettingsPath; // Empty if there is no place for it.
        double                 mSimulationAccumulator{ 0.0 };
        ShipVoices             mShipVoices{ std::random_device{}() };
        StartScreen            mStartScreen;
        StartScreenState       mStartState;
        StoredGroups           mStoredGroups;
        WorldState             mWorld;
        WorldRules             mWorldRules;
    };

} // namespace gm
