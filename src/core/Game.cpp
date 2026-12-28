// library includes
#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
#include <random>
#include <utility>
#include <variant>

// project includes
#include "core/Game.hpp"
#include "navigation/Movement.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    namespace
    {
        constexpr double kFixedSimulationStep = 1.0 / 60.0;

        std::uint32_t randomSeed()
        {
            std::random_device device;
            return device() % kMaxGalaxySeed + 1;
        }
    } // namespace

    void Game::activate( const StartButton& button )
    {
        mStartState.mError.clear();
        const bool endsMatch = button.mAction == StartAction::NewMatch || button.mAction == StartAction::Quit;
        if( mStartState.mMatchRunning && endsMatch && mStartState.mConfirming != button.mAction )
        {
            mStartState.mConfirming = button.mAction;
            return;
        }
        mStartState.mConfirming = std::nullopt;

        switch( button.mAction )
        {
            case StartAction::ChangeOption: changeOption( mStartState.mOptions, button.mOption, button.mDirection ); break;
            case StartAction::RandomSeed: mStartState.mOptions.mGalaxySeed = randomSeed(); break;
            case StartAction::ToggleFullscreen: mPlatform.toggleFullscreen(); break;
            case StartAction::ContinueMatch: mScreen = Screen::Match; break;
            case StartAction::NewMatch: startMatch(); break;
            case StartAction::Quit: mRunning = false; break;
        }
    }

    CursorShape Game::cursorFor( const InputState& inputState, const PlacementPreview* placementPreview ) const
    {
        if( mInterface.mHoveredButton )
            return CursorShape::Active;

        const Vec2 scroll = edgeScrollDirection( mPresentation.mCamera, mBottomPanel, inputState );
        if( scroll.mY < 0.0 )
        {
            return scroll.mX < 0.0   ? CursorShape::ScrollNorthWest
                   : scroll.mX > 0.0 ? CursorShape::ScrollNorthEast
                                     : CursorShape::ScrollNorth;
        }
        if( scroll.mY > 0.0 )
        {
            return scroll.mX < 0.0   ? CursorShape::ScrollSouthWest
                   : scroll.mX > 0.0 ? CursorShape::ScrollSouthEast
                                     : CursorShape::ScrollSouth;
        }
        if( scroll.mX != 0.0 )
            return scroll.mX < 0.0 ? CursorShape::ScrollWest : CursorShape::ScrollEast;

        const Vec2& mouse = inputState.mMousePosition;
        if( mBottomPanel.containsPoint( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
            return CursorShape::Arrow;

        const bool canPlace = placementPreview && placementPreview->mCanPlace;
        if( mInterface.mBuildingPlacementType )
            return canPlace ? CursorShape::Build : CursorShape::Blocked;
        if( mInterface.mMode == InterfaceMode::Colonize )
            return canPlace ? CursorShape::Colonize : CursorShape::Blocked;
        if( mInterface.mMode == InterfaceMode::Demolish )
        {
            const bool canDemolish = mInterface.mDemolitionTarget && mInterface.mDemolitionTarget->mType != BuildingType::CommandCenter;
            return canDemolish ? CursorShape::Demolish : CursorShape::Blocked;
        }

        const Vec2 world = mPresentation.mCamera.screenToWorld( mouse );
        if( selectableShipAt( world ) )
            return CursorShape::Active;
        if( !mInterface.mSelectedShipIds.empty() )
            return CursorShape::Move;
        // On the surface only buildings stand out; the ground is everywhere.
        const bool selectable = mPresentation.mCamera.allowsBuildingPlacement()
                                ? WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, world )
                                  || WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world )
                                : selectablePlanetAt( world ) != nullptr;
        return selectable ? CursorShape::Active : CursorShape::Arrow;
    }

    void Game::executeCommand( const CancelAction& )
    {
        mInterface.mMode                  = InterfaceMode::None;
        mInterface.mBuildingPlacementType = std::nullopt;
    }

    void Game::executeCommand( const ContextClick& command )
    {
        // Only cancel at zoom levels where the building can be clearly seen.
        if( mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, command.mWorldPosition );
            if( order )
            {
                submit( CancelConstruction{ mWorld.mLocalFactionId, order->mPlanetId, order->mId } );
                return;
            }
        }
        if( !mInterface.mSelectedShipIds.empty() )
        {
            submit( MoveShips{ mWorld.mLocalFactionId, mInterface.mSelectedShipIds, command.mWorldPosition } );
        }
    }

    void Game::executeCommand( const JumpToFactionHomeworld& command )
    {
        const Faction* faction = mWorld.findFaction( command.mFactionId );
        if( !faction )
            return;
        const Planet* homeworld = mWorld.mGalaxy.findPlanet( faction->mHomeworldId );
        if( !homeworld )
            return;
        mPresentation.mCamera.mCenter = homeworld->mPosition;
        selectPlanetAt( homeworld->mPosition );
    }

    void Game::executeCommand( const OpenStartScreen& )
    {
        mStartState.mConfirming = std::nullopt;
        mStartState.mError.clear();
        mScreen = Screen::Start;
    }

    void Game::executeCommand( const PanCamera& command )
    {
        mPresentation.mPendingPan.mX += command.mDirection.mX;
        mPresentation.mPendingPan.mY += command.mDirection.mY;
    }

    void Game::executeCommand( const ResetCamera& )
    {
        mPresentation.mCamera.mCenter = { 0.0, 0.0 };
    }

    void Game::executeCommand( const SelectAt& command )
    {
        if( selectShipAt( command.mWorldPosition ) )
            return;
        selectPlanetAt( command.mWorldPosition );
        // Buildings can only be picked at zoom levels where they are clearly seen.
        if( !mPresentation.mCamera.allowsBuildingPlacement() )
            return;
        const BuildingInstance* building = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, command.mWorldPosition );
        if( building )
        {
            mInterface.mSelectedBuildingId = building->mId;
        }
        else if( const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, command.mWorldPosition ) )
        {
            mInterface.mSelectedBuildingId = order->mId;
        }
    }

    void Game::executeCommand( const ToggleBuildingPlacement& command )
    {
        const BuildingDefinition* definition = buildingDefinition( command.mBuildingType );
        if( !definition || !isUnlocked( mWorld.localFaction(), *definition ) || !mPresentation.mCamera.allowsBuildingPlacement() )
            return;
        // Cancelling stays possible, but debt or a full queue blocks new buildings.
        if( mInterface.mBuildingPlacementType != command.mBuildingType
            && ( mWorld.localFaction().mResources.inDebt() || WorldRules::isBuildQueueFull( mWorld, mInterface.mSelectedPlanetId ) ) )
            return;
        if( mInterface.mBuildingPlacementType == command.mBuildingType )
        {
            mInterface.mMode                  = InterfaceMode::None;
            mInterface.mBuildingPlacementType = std::nullopt;
        }
        else
        {
            mInterface.mMode                  = InterfaceMode::None;
            mInterface.mBuildingPlacementType = command.mBuildingType;
        }
    }

    void Game::executeCommand( const ToggleColonization& )
    {
        toggleMode( InterfaceMode::Colonize );
    }

    void Game::executeCommand( const ToggleDemolition& )
    {
        toggleMode( InterfaceMode::Demolish );
    }

    void Game::executeCommand( const ToggleResearchWindow& )
    {
        toggleMode( InterfaceMode::Research );
    }

    void Game::executeCommand( const ZoomCameraContinuous& command )
    {
        const Vec2 before           = mPresentation.mCamera.screenToWorld( command.mAnchor );
        mPresentation.mCamera.mZoom = std::clamp( mPresentation.mCamera.mZoom * command.mFactor, kMinCameraZoom, kMaxCameraZoom );
        const Vec2 after            = mPresentation.mCamera.screenToWorld( command.mAnchor );
        mPresentation.mCamera.mCenter += before - after;
        mPresentation.mCamera.mZoomTransitioning = false;
    }

    void Game::executeCommand( const ZoomCameraStepped& command )
    {
        if( mPresentation.mCamera.mZoomTransitioning )
        {
            const double zoomDistance = mPresentation.mCamera.mZoomTransitionTarget - mPresentation.mCamera.mZoomTransitionStart;
            const double progress     = zoomDistance == 0.0
                                        ? 1.0
                                        : ( mPresentation.mCamera.mZoom - mPresentation.mCamera.mZoomTransitionStart ) / zoomDistance;
            if( progress < 0.75 )
                return;
        }

        const int nextLevel = std::clamp( mPresentation.mCamera.mTargetZoomLevel + command.mDirection, 0,
                                          static_cast<int>( kCameraZoomLevels.size() ) - 1 );
        if( nextLevel == mPresentation.mCamera.mTargetZoomLevel )
            return;

        mPresentation.mCamera.mZoomAnchorScreen      = command.mAnchor;
        mPresentation.mCamera.mZoomTransitionStart   = mPresentation.mCamera.mZoom;
        mPresentation.mCamera.mZoomTransitionTarget  = kCameraZoomLevels[ static_cast<std::size_t>( nextLevel ) ];
        mPresentation.mCamera.mZoomTransitionElapsed = 0.0;
        mPresentation.mCamera.mZoomTransitioning     = true;
        mPresentation.mCamera.mTargetZoomLevel       = nextLevel;
    }

    bool Game::initialize( ZoomMode zoomMode, bool fullscreen )
    {
        if( !mPlatform.initialize( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight, fullscreen ) )
        {
            SDL_Log( "SDL_CreateWindow failed: %s", SDL_GetError() );
            return false;
        }
        if( !mRenderer.initialize( mPlatform.window() ) )
            return false;

        mPresentation.mCamera.mZoomMode  = zoomMode;
        mStartState.mOptions.mGalaxySeed = randomSeed();
        mRunning                         = true;
        return true;
    }

    void Game::panCamera( const Vec2& direction, double deltaSeconds )
    {
        constexpr double kPixelsPerSecond = 520.0;
        const double     distance         = kPixelsPerSecond * deltaSeconds / mPresentation.mCamera.mZoom;
        // Scrolling stops at the outermost planets. A camera that zooming has moved
        // beyond them stays where it is, but cannot scroll farther out.
        const auto moved = []( double value, double delta, double minimum, double maximum ) {
            return std::clamp( value + delta, std::min( minimum, value ), std::max( maximum, value ) );
        };
        Vec2& center = mPresentation.mCamera.mCenter;
        center.mX    = moved( center.mX, direction.mX * distance, mGalaxyMinimum.mX, mGalaxyMaximum.mX );
        center.mY    = moved( center.mY, direction.mY * distance, mGalaxyMinimum.mY, mGalaxyMaximum.mY );
    }

    int Game::run()
    {
        using clock   = std::chrono::steady_clock;
        auto previous = clock::now();

        while( mRunning )
        {
            const auto   now          = clock::now();
            const double deltaSeconds = std::clamp( std::chrono::duration<double>( now - previous ).count(), 0.0, 0.05 );
            previous                  = now;

            mPlatform.updateScale();
            mRenderer.setScale( mPlatform.scale() );
            mPlatform.getScreenSize( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight );
            InputState inputState = mPlatform.pollInput();
            updateEdgeScroll( inputState );
            if( inputState.mQuitRequested )
                break;
            if( inputState.mFullscreenToggled )
                mPlatform.toggleFullscreen();
            if( mScreen == Screen::Start )
                updateStartScreen( inputState );
            else
                updateMatch( inputState, deltaSeconds );
        }
        return 0;
    }

    const Planet* Game::selectablePlanetAt( const Vec2& worldPosition ) const
    {
        const std::vector<std::uint32_t>& discovered = mWorld.localFaction().mDiscoveredPlanetIds;
        for( const Planet& planet : mWorld.mGalaxy.planets() )
        {
            if( std::hypot( worldPosition.mX - planet.mPosition.mX, worldPosition.mY - planet.mPosition.mY ) > planet.mRadius )
                continue;
            const bool isDiscovered = std::find( discovered.begin(), discovered.end(), planet.mId ) != discovered.end();
            return isDiscovered ? &planet : nullptr;
        }
        return nullptr;
    }

    const Ship* Game::selectableShipAt( const Vec2& worldPosition ) const
    {
        for( const auto& [ shipId, ship ] : mWorld.mShips )
        {
            const double hitRadius = std::max( ship.mRadius * 1.5, 28.0 / mPresentation.mCamera.mZoom );
            if( ship.mFactionId == mWorld.mLocalFactionId
                && std::hypot( worldPosition.mX - ship.mPosition.mX, worldPosition.mY - ship.mPosition.mY ) < hitRadius )
            {
                return &ship;
            }
        }
        return nullptr;
    }

    void Game::selectPlanetAt( const Vec2& worldPosition )
    {
        if( const Planet* planet = selectablePlanetAt( worldPosition ) )
        {
            mInterface.mSelectedPlanetId   = planet->mId;
            mInterface.mSelectedBuildingId = 0;
        }
    }

    bool Game::selectShipAt( const Vec2& worldPosition )
    {
        mInterface.mSelectedShipIds.clear();
        const Ship* ship = selectableShipAt( worldPosition );
        if( ship )
            mInterface.mSelectedShipIds.push_back( ship->mId );
        return ship != nullptr;
    }

    void Game::shutdown()
    {
        mRenderer.shutdown();
        mPlatform.shutdown();
    }

    void Game::startMatch()
    {
        // A failed setup must not damage a match that is still running.
        WorldState  world;
        std::string error;
        if( !mWorldRules.initializeMatch( world, createMatchSetup( mStartState.mOptions ), error ) )
        {
            SDL_Log( "%s", error.c_str() );
            mStartState.mError = error;
            return;
        }
        mWorld = std::move( world );

        mNeutralAIs.clear();
        for( const auto& [ factionId, faction ] : mWorld.mFactions )
        {
            if( factionId == mWorld.mLocalFactionId )
                continue;
            NeutralAI ai;
            ai.configure( factionId, faction.mHomeworldId );
            mNeutralAIs.push_back( ai );
        }

        mGalaxyMinimum = {};
        mGalaxyMaximum = {};
        for( const Planet& planet : mWorld.mGalaxy.planets() )
        {
            mGalaxyMinimum.mX = std::min( mGalaxyMinimum.mX, planet.mPosition.mX - planet.mRadius );
            mGalaxyMinimum.mY = std::min( mGalaxyMinimum.mY, planet.mPosition.mY - planet.mRadius );
            mGalaxyMaximum.mX = std::max( mGalaxyMaximum.mX, planet.mPosition.mX + planet.mRadius );
            mGalaxyMaximum.mY = std::max( mGalaxyMaximum.mY, planet.mPosition.mY + planet.mRadius );
        }

        mInterface                      = {};
        mInterface.mSelectedPlanetId    = mWorld.localFaction().mHomeworldId;
        const ZoomMode zoomMode         = mPresentation.mCamera.mZoomMode;
        mPresentation                   = {};
        mPresentation.mCamera.mZoomMode = zoomMode;
        mSimulationAccumulator          = 0.0;
        mStartState.mMatchRunning       = true;
        mScreen                         = Screen::Match;
    }

    void Game::submit( const GameCommand& command )
    {
        if( !mWorldRules.execute( mWorld, command ) )
            return;

        if( const auto* placed = std::get_if<PlaceBuilding>( &command ) )
        {
            for( NeutralAI& ai : mNeutralAIs )
            {
                ai.onPlacementResult( placed->mControllerId, placed->mType, true );
            }
        }

        const std::uint32_t controllerId = std::visit( []( const auto& value ) { return value.mControllerId; }, command );
        if( controllerId != mWorld.mLocalFactionId )
            return;

        // Placing, colonizing, demolishing and picking research are one-off actions.
        // Cancelling an order or moving ships leaves the current action alone.
        if( std::holds_alternative<CancelConstruction>( command ) || std::holds_alternative<MoveShips>( command ) )
            return;
        executeCommand( CancelAction{} );
        if( const auto* colonized = std::get_if<ColonizePlanet>( &command ) )
        {
            selectPlanetAt( colonized->mWorldPosition );
        }
        else if( const auto* demolished = std::get_if<DemolishBuilding>( &command ) )
        {
            selectPlanetAt( demolished->mWorldPosition );
        }
    }

    void Game::toggleMode( InterfaceMode mode )
    {
        mInterface.mBuildingPlacementType = std::nullopt;
        mInterface.mMode                  = mInterface.mMode == mode ? InterfaceMode::None : mode;
    }

    void Game::updateCameraZoom( double deltaSeconds )
    {
        if( !mPresentation.mCamera.mZoomTransitioning )
            return;

        constexpr double kZoomTransitionSeconds      = 1.0;
        const Vec2       before                      = mPresentation.mCamera.screenToWorld( mPresentation.mCamera.mZoomAnchorScreen );
        mPresentation.mCamera.mZoomTransitionElapsed = std::min( mPresentation.mCamera.mZoomTransitionElapsed + deltaSeconds,
                                                                 kZoomTransitionSeconds );
        const double t                               = mPresentation.mCamera.mZoomTransitionElapsed / kZoomTransitionSeconds;
        const double eased                           = t * t * ( 3.0 - 2.0 * t );
        mPresentation.mCamera.mZoom                  = mPresentation.mCamera.mZoomTransitionStart
                                      + ( mPresentation.mCamera.mZoomTransitionTarget - mPresentation.mCamera.mZoomTransitionStart ) * eased;
        const Vec2 after = mPresentation.mCamera.screenToWorld( mPresentation.mCamera.mZoomAnchorScreen );
        mPresentation.mCamera.mCenter += before - after;

        if( mPresentation.mCamera.mZoomTransitionElapsed >= kZoomTransitionSeconds )
        {
            mPresentation.mCamera.mZoom              = mPresentation.mCamera.mZoomTransitionTarget;
            mPresentation.mCamera.mZoomTransitioning = false;
        }
    }

    void Game::updateEdgeScroll( InputState& inputState )
    {
        const Camera& camera = mPresentation.mCamera;
        const Vec2&   mouse  = inputState.mMousePosition;
        if( mEdgeScrollScreen.mX != camera.mScreenWidth || mEdgeScrollScreen.mY != camera.mScreenHeight )
        {
            mEdgeScrollScreen  = { static_cast<double>( camera.mScreenWidth ), static_cast<double>( camera.mScreenHeight ) };
            mEdgeScrollPointer = mouse;
            mEdgeScrollReady   = false;
        }
        const Vec2 edge  = screenEdgeAt( camera, mouse );
        const bool moved = mouse.mX != mEdgeScrollPointer.mX || mouse.mY != mEdgeScrollPointer.mY;
        if( inputState.mPointerInWindow && moved && edge.mX == 0.0 && edge.mY == 0.0 )
            mEdgeScrollReady = true;
        inputState.mEdgeScrollAllowed = mEdgeScrollReady;
    }

    void Game::updateMatch( const InputState& inputState, double deltaSeconds )
    {
        mPresentation.mPendingPan = {};
        updateSelection();
        // The queue belongs to the planet overview, not to a selected building,
        // and only the player's own construction can be shown and cancelled.
        const Planet* selected  = mWorld.findPlanet( mInterface.mSelectedPlanetId );
        const auto    queueIt   = mWorld.mConstructionQueues.find( mInterface.mSelectedPlanetId );
        const bool    showQueue = mInterface.mSelectedBuildingId == 0 && selected && selected->mOwnerFactionId == mWorld.mLocalFactionId
                               && queueIt != mWorld.mConstructionQueues.end();
        mBottomPanel.layout( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight, showQueue ? &queueIt->second : nullptr,
                             mInterface.mMode == InterfaceMode::Research, mInterface.mConstructionMenu );

        std::vector<std::uint32_t> factionIds;
        factionIds.reserve( mWorld.mFactions.size() );
        for( const auto& [ factionId, faction ] : mWorld.mFactions )
        {
            (void)faction;
            factionIds.push_back( factionId );
        }
        std::sort( factionIds.begin(), factionIds.end() );
        const InputResult input = processInput( mPresentation.mCamera, mBottomPanel, mInterface, mWorld.mLocalFactionId, factionIds,
                                                inputState );
        for( const ViewCommand& command : input.mViewCommands )
        {
            std::visit( [ & ]( const auto& value ) { executeCommand( value ); }, command );
        }
        for( const GameCommand& command : input.mGameCommands )
            submit( command );
        if( mScreen != Screen::Match )
            return;

        mSimulationAccumulator += deltaSeconds;
        while( mSimulationAccumulator >= kFixedSimulationStep )
        {
            updateCameraZoom( kFixedSimulationStep );
            panCamera( mPresentation.mPendingPan, kFixedSimulationStep );
            mWorldRules.updateEconomy( mWorld, kFixedSimulationStep );
            mWorldRules.updateConstruction( mWorld, kFixedSimulationStep );
            for( NeutralAI& ai : mNeutralAIs )
            {
                const std::vector<GameCommand> aiCommands = ai.update( mWorld, mWorldRules, kFixedSimulationStep );
                for( const GameCommand& command : aiCommands )
                    submit( command );
            }
            for( auto& [ shipId, ship ] : mWorld.mShips )
            {
                navigation::updateShip( ship, kFixedSimulationStep );
                (void)shipId;
            }
            mSimulationAccumulator -= kFixedSimulationStep;
        }

        std::optional<PlacementPreview> placementPreview;
        const Vec2                      mouse = inputState.mMousePosition;
        const Vec2                      world = mPresentation.mCamera.screenToWorld( mouse );
        mInterface.mHoveredButton             = mBottomPanel.hitTest( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) );
        mInterface.mCancellableBuilding       = std::nullopt;
        mInterface.mDemolitionTarget          = std::nullopt;
        if( mBottomPanel.containsPoint( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
        {
            // The pointer is on the interface, not on the world behind it.
        }
        else if( mInterface.mBuildingPlacementType )
        {
            placementPreview = mWorldRules.previewBuilding( mWorld, mWorld.mLocalFactionId, world, *mInterface.mBuildingPlacementType );
            if( placementPreview && placementPreview->mPlanetId != mInterface.mSelectedPlanetId )
            {
                placementPreview->mCanPlace = false;
            }
        }
        else if( mInterface.mMode == InterfaceMode::Colonize )
        {
            placementPreview = mWorldRules.previewColonization( mWorld, mWorld.mLocalFactionId, world );
        }
        else if( mInterface.mMode == InterfaceMode::Demolish )
        {
            if( mPresentation.mCamera.allowsBuildingPlacement() )
            {
                const BuildingInstance*  building = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, world );
                const ConstructionOrder* order    = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world );
                if( !building && order )
                    building = &order->mBuilding;
                if( building )
                {
                    mInterface.mDemolitionTarget = DemolitionTarget{ building->mId, building->mType };
                }
            }
        }
        else if( mInterface.mMode == InterfaceMode::None && mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world );
            if( order )
                mInterface.mCancellableBuilding = order->mBuildingType;
        }
        const GameContext context{ mWorld, mPresentation, mBottomPanel, mInterface, placementPreview ? &*placementPreview : nullptr };
        mPlatform.setCursor( cursorFor( inputState, context.mPlacementPreview ) );
        mRenderer.draw( context );
    }

    void Game::updateSelection()
    {
        const std::uint32_t      planetId   = mInterface.mSelectedPlanetId;
        const std::uint32_t      buildingId = mInterface.mSelectedBuildingId;
        const BuildingInstance*  building   = mWorld.findBuilding( planetId, buildingId );
        const ConstructionOrder* order      = mWorld.findOrder( planetId, buildingId );
        const BuildingInstance*  selected   = building ? building : order ? &order->mBuilding : nullptr;
        if( !selected || selected->mFactionId != mWorld.mLocalFactionId )
        {
            mInterface.mSelectedBuildingId = 0;
            building                       = nullptr;
        }

        std::erase_if( mInterface.mSelectedShipIds, [ & ]( std::uint32_t shipId ) {
            const Ship* ship = mWorld.findShip( shipId );
            return !ship || ship->mFactionId != mWorld.mLocalFactionId;
        } );

        mInterface.mConstructionMenu = ConstructionMenu::None;
        if( building && building->mType == BuildingType::CommandCenter )
        {
            mInterface.mConstructionMenu = ConstructionMenu::Buildings;
        }
        else if( building && building->mType == BuildingType::Starport )
        {
            mInterface.mConstructionMenu = ConstructionMenu::Ships;
        }

        // Placement ends as soon as the camera leaves the surface for the galaxy, and
        // any action ends when the menu it was started from is no longer shown.
        if( mInterface.mConstructionMenu != ConstructionMenu::Buildings || !mPresentation.mCamera.allowsBuildingPlacement() )
        {
            mInterface.mBuildingPlacementType = std::nullopt;
        }
        if( mInterface.mConstructionMenu != ConstructionMenu::Ships && mInterface.mMode == InterfaceMode::Colonize )
        {
            mInterface.mMode = InterfaceMode::None;
        }
    }

    void Game::updateStartScreen( const InputState& inputState )
    {
        const int width  = mPresentation.mCamera.mScreenWidth;
        const int height = mPresentation.mCamera.mScreenHeight;
        mStartScreen.layout( width, height, mStartState.mMatchRunning );

        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey != NeutralKey::Escape || keyEvent.mRepeat )
                continue;
            // Escape goes back to the match, or quits if there is none.
            if( mStartState.mMatchRunning )
                mScreen = Screen::Match;
            else
                mRunning = false;
            return;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            if( click.mButton != NeutralMouseButton::Left )
                continue;
            const std::optional<StartButton> button = mStartScreen.hitTest( click.mX, click.mY );
            if( button )
                activate( *button );
            else
                mStartState.mConfirming = std::nullopt;
            if( mScreen != Screen::Start )
                return;
        }

        const float mouseX         = static_cast<float>( inputState.mMousePosition.mX );
        const float mouseY         = static_cast<float>( inputState.mMousePosition.mY );
        mStartState.mHoveredButton = mStartScreen.hitTest( mouseX, mouseY );
        mStartState.mFullscreen    = mPlatform.isFullscreen();
        mStartState.mHoveredOption = mStartScreen.optionAt( mouseX, mouseY );
        mPlatform.setCursor( mStartState.mHoveredButton ? CursorShape::Active : CursorShape::Arrow );
        mRenderer.drawStartScreen( mStartScreen, mStartState, width, height );
    }

} // namespace gm
