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
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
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
        // A match that has already been won or lost can be left without asking.
        const bool endsMatch = ( button.mAction == StartAction::NewMatch || button.mAction == StartAction::Quit )
                               && mShownResult == MatchResult::Open;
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

    std::optional<GameCommand> Game::attackAt( const Vec2& worldPosition ) const
    {
        const std::vector<std::uint32_t>& selected = mInterface.mSelectedShipIds;
        const bool                        armed    = std::any_of( selected.begin(), selected.end(), [ & ]( std::uint32_t shipId ) {
            const Ship*           ship       = mWorld.findShip( shipId );
            const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
            return definition && definition->mWeaponRange > 0.0;
        } );
        if( !armed )
            return std::nullopt;
        const ShipGroup rivals = shipGroupAt( worldPosition, false );
        if( !rivals.mShips.empty() )
            return AttackShip{ mWorld.mLocalFactionId, selected, rivals.mShips.front()->mId };
        const Planet* planet = selectablePlanetAt( worldPosition );
        if( planet && planet->mOwnerFactionId != 0 && planet->mOwnerFactionId != mWorld.mLocalFactionId )
            return AttackPlanet{ mWorld.mLocalFactionId, selected, planet->mId };
        return std::nullopt;
    }

    std::optional<ColonizePlanet> Game::colonizationAt( const Vec2& worldPosition ) const
    {
        const Planet* planet = selectablePlanetAt( worldPosition );
        if( !planet || !mWorldRules.canColonize( mWorld, mWorld.mLocalFactionId, planet->mId ) )
            return std::nullopt;
        // One ship is enough for a planet.
        for( const std::uint32_t shipId : mInterface.mSelectedShipIds )
        {
            const Ship* ship = mWorld.findShip( shipId );
            if( ship && ship->mType == ShipType::ColonyShip )
                return ColonizePlanet{ mWorld.mLocalFactionId, shipId, planet->mId };
        }
        return std::nullopt;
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
        if( mBottomPanel.minimapContains( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
            return CursorShape::Active;
        if( mBottomPanel.containsPoint( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
            return CursorShape::Arrow;

        const bool canPlace = placementPreview && placementPreview->mCanPlace;
        if( mInterface.mBuildingPlacementType )
            return canPlace ? CursorShape::Build : CursorShape::Blocked;
        if( mInterface.mMode == InterfaceMode::Demolish )
        {
            const bool canDemolish = mInterface.mDemolitionTarget && mInterface.mDemolitionTarget->mType != BuildingType::CommandCenter;
            return canDemolish || mInterface.mScrappableShipId != 0 ? CursorShape::Demolish : CursorShape::Blocked;
        }

        if( mInterface.mSelectionBox && mPresentation.mCamera.isDragged( mInterface.mSelectionBox->mStart, mInterface.mSelectionBox->mEnd ) )
            return CursorShape::Arrow;
        const Vec2 world = mPresentation.mCamera.screenToWorld( mouse );
        if( !shipGroupAt( world, true ).mShips.empty() )
            return CursorShape::Active;
        if( attackAt( world ) )
            return CursorShape::Attack;
        if( !mInterface.mSelectedShipIds.empty() )
            return colonizationAt( world ) ? CursorShape::Colonize : CursorShape::Move;
        // On the surface only buildings stand out; the ground is everywhere.
        const bool selectable = mPresentation.mCamera.allowsBuildingPlacement()
                                ? WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, world )
                                  || WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world )
                                : selectablePlanetAt( world ) != nullptr;
        return selectable ? CursorShape::Active : CursorShape::Arrow;
    }

    void Game::drawMatch( const PlacementPreview* placementPreview, const ResultView* result )
    {
        mRenderer.draw( { mWorld, mPresentation, mBottomPanel, mInterface, placementPreview, result } );
    }

    void Game::executeCommand( const CancelAction& )
    {
        mInterface.mMode                  = InterfaceMode::None;
        mInterface.mBuildingPlacementType = std::nullopt;
    }

    void Game::executeCommand( const CenterCamera& command )
    {
        mPresentation.mCamera.mCenter = { ( command.mGalaxyShare.mX * 2.0 - 1.0 ) * mWorld.mHalfExtent.mX,
                                          ( command.mGalaxyShare.mY * 2.0 - 1.0 ) * mWorld.mHalfExtent.mY };
    }

    void Game::executeCommand( const ContextClick& command )
    {
        if( const std::optional<GameCommand> attack = attackAt( command.mWorldPosition ) )
        {
            submit( *attack );
            return;
        }
        if( !mInterface.mSelectedShipIds.empty() )
        {
            submit( MoveShips{ mWorld.mLocalFactionId, mInterface.mSelectedShipIds, command.mWorldPosition } );
            if( const std::optional<ColonizePlanet> colonization = colonizationAt( command.mWorldPosition ) )
            {
                submit( *colonization );
                // The ship is used up on arrival; its colony is shown next.
                mInterface.mSelectedPlanetId = colonization->mPlanetId;
            }
            return;
        }
        // Only cancel at zoom levels where the building can be clearly seen.
        if( mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, command.mWorldPosition );
            if( order )
            {
                submit( CancelConstruction{ mWorld.mLocalFactionId, order->mPlanetId, order->mId } );
            }
        }
    }

    void Game::executeCommand( const DragSelectionBox& command )
    {
        if( mInterface.mSelectionBox )
            mInterface.mSelectionBox->mEnd = command.mWorldPosition;
    }

    void Game::executeCommand( const FinishSelectionBox& )
    {
        if( mInterface.mSelectionBox && mPresentation.mCamera.isDragged( mInterface.mSelectionBox->mStart, mInterface.mSelectionBox->mEnd ) )
            selectShipsIn( *mInterface.mSelectionBox );
        mInterface.mSelectionBox = std::nullopt;
    }

    void Game::executeCommand( const JumpToFactionHomeworld& command )
    {
        const Faction* faction = mWorld.findFaction( command.mFactionId );
        if( !faction )
            return;
        const Planet* homeworld = mWorld.mGalaxy.findPlanet( faction->mHomeworldId );
        if( !homeworld || !hasDiscovered( mWorld.localFaction(), homeworld->mId ) )
            return;
        mPresentation.mCamera.mCenter = homeworld->mPosition;
        mInterface.mSelectedShipIds.clear();
        selectPlanetAt( homeworld->mPosition );
    }

    void Game::executeCommand( const OpenStartScreen& )
    {
        mStartState.mConfirming = std::nullopt;
        mStartState.mError.clear();
        mInterface.mSelectionBox = std::nullopt;
        mScreen                  = Screen::Start;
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
        mInterface.mSelectionBox = SelectionBox{ command.mWorldPosition, command.mWorldPosition };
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
        // Cancelling stays possible, but missing credits or a full queue blocks new buildings.
        if( mInterface.mBuildingPlacementType != command.mBuildingType
            && ( mWorld.localFaction().mResources.isExhausted() || WorldRules::isBuildQueueFull( mWorld, mInterface.mSelectedPlanetId ) ) )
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
        mPresentation.mCamera.mZoom = std::clamp( mPresentation.mCamera.mZoom * command.mFactor, mPresentation.mCamera.mZoomLevels.front(),
                                                  mPresentation.mCamera.mZoomLevels.back() );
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
                                          static_cast<int>( mPresentation.mCamera.mZoomLevels.size() ) - 1 );
        if( nextLevel == mPresentation.mCamera.mTargetZoomLevel )
            return;

        mPresentation.mCamera.mZoomAnchorScreen      = command.mAnchor;
        mPresentation.mCamera.mZoomTransitionStart   = mPresentation.mCamera.mZoom;
        mPresentation.mCamera.mZoomTransitionTarget  = mPresentation.mCamera.mZoomLevels[ static_cast<std::size_t>( nextLevel ) ];
        mPresentation.mCamera.mZoomTransitionElapsed = 0.0;
        mPresentation.mCamera.mZoomTransitioning     = true;
        mPresentation.mCamera.mTargetZoomLevel       = nextLevel;
    }

    bool Game::initialize( const Camera& cameraSettings, bool fullscreen, bool debugMode )
    {
        mDebugMode            = debugMode;
        mPresentation.mCamera = cameraSettings;
        if( !mPlatform.initialize( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight, fullscreen ) )
        {
            SDL_Log( "SDL_CreateWindow failed: %s", SDL_GetError() );
            return false;
        }
        if( !mRenderer.initialize( mPlatform.window() ) )
            return false;

        mStartState.mOptions.mGalaxySeed = randomSeed();
        mRunning                         = true;
        return true;
    }

    void Game::layoutPanel()
    {
        mBottomPanel.layout( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight, shownOrderIds(),
                             mInterface.mMode == InterfaceMode::Research, mInterface.mConstructionMenu,
                             mWorld.mHalfExtent.mX / mWorld.mHalfExtent.mY );
    }

    void Game::panCamera( const Vec2& direction, double deltaSeconds )
    {
        constexpr double kPixelsPerSecond = 520.0;
        mPresentation.mCamera.mCenter += direction * ( kPixelsPerSecond * deltaSeconds / mPresentation.mCamera.mZoom );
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
            else if( mScreen == Screen::Result )
                updateResultScreen( inputState );
            else
                updateMatch( inputState, deltaSeconds );
        }
        return 0;
    }

    const Planet* Game::selectablePlanetAt( const Vec2& worldPosition ) const
    {
        for( const Planet& planet : mWorld.mGalaxy.planets() )
        {
            if( std::hypot( worldPosition.mX - planet.mPosition.mX, worldPosition.mY - planet.mPosition.mY ) > planet.mRadius )
                continue;
            return hasDiscovered( mWorld.localFaction(), planet.mId ) ? &planet : nullptr;
        }
        return nullptr;
    }

    void Game::selectPlanetAt( const Vec2& worldPosition )
    {
        // A click on empty space ends the selection.
        const Planet* planet           = selectablePlanetAt( worldPosition );
        mInterface.mSelectedPlanetId   = planet ? planet->mId : 0;
        mInterface.mSelectedBuildingId = 0;
    }

    bool Game::selectShipAt( const Vec2& worldPosition )
    {
        mInterface.mSelectedShipIds.clear();
        for( const Ship* ship : shipGroupAt( worldPosition, true ).mShips )
            mInterface.mSelectedShipIds.push_back( ship->mId );
        if( mInterface.mSelectedShipIds.empty() )
            return false;
        std::sort( mInterface.mSelectedShipIds.begin(), mInterface.mSelectedShipIds.end() );
        mInterface.mSelectedBuildingId = 0;
        return true;
    }

    void Game::selectShipsIn( const SelectionBox& box )
    {
        const auto isBetween = []( double value, double a, double b ) { return value >= std::min( a, b ) && value <= std::max( a, b ); };
        std::vector<std::uint32_t> shipIds;
        for( const auto& [ shipId, ship ] : mWorld.mShips )
        {
            if( ship.mFactionId == mWorld.mLocalFactionId && isBetween( ship.mPosition.mX, box.mStart.mX, box.mEnd.mX )
                && isBetween( ship.mPosition.mY, box.mStart.mY, box.mEnd.mY ) )
            {
                shipIds.push_back( shipId );
            }
        }
        // An empty box keeps what the click at its start selected.
        if( shipIds.empty() )
            return;
        std::sort( shipIds.begin(), shipIds.end() );
        mInterface.mSelectedShipIds    = std::move( shipIds );
        mInterface.mSelectedBuildingId = 0;
    }

    ShipGroup Game::shipGroupAt( const Vec2& worldPosition, bool own ) const
    {
        const Camera& camera = mPresentation.mCamera;
        for( ShipGroup& group : shipGroups( mWorld, camera ) )
        {
            const Ship&  shown     = *group.mShips.front();
            const double hitRadius = camera.shipScreenSize( shown ) * 0.5 / camera.mZoom;
            if( ( shown.mFactionId == mWorld.mLocalFactionId ) == own
                && std::hypot( worldPosition.mX - shown.mPosition.mX, worldPosition.mY - shown.mPosition.mY ) < hitRadius )
            {
                return std::move( group );
            }
        }
        return {};
    }

    std::vector<std::uint32_t> Game::shownOrderIds() const
    {
        std::vector<std::uint32_t> orderIds;
        const Planet*              planet = mWorld.findPlanet( mInterface.mSelectedPlanetId );
        if( !mInterface.mSelectedShipIds.empty() || !planet || planet->mOwnerFactionId != mWorld.mLocalFactionId )
            return orderIds;
        const auto collect = [ & ]( const auto& queues, std::uint32_t key ) {
            const auto it = queues.find( key );
            if( it == queues.end() )
                return;
            for( const auto& order : it->second )
                orderIds.push_back( order.mId );
        };
        if( mInterface.mSelectedBuildingId == 0 )
            collect( mWorld.mConstructionQueues, mInterface.mSelectedPlanetId );
        else
            collect( mWorld.mShipQueues, mInterface.mSelectedBuildingId );
        return orderIds;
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
        mWorld                                    = std::move( world );
        mWorld.localFaction().mCompletesInstantly = mDebugMode;

        mNeutralAIs.clear();
        for( const auto& [ factionId, faction ] : mWorld.mFactions )
        {
            if( factionId == mWorld.mLocalFactionId )
                continue;
            NeutralAI ai;
            ai.configure( factionId, faction.mHomeworldId );
            mNeutralAIs.push_back( ai );
        }

        mInterface                   = {};
        mInterface.mSelectedPlanetId = mWorld.localFaction().mHomeworldId;
        Camera camera;
        camera.mZoomMode          = mPresentation.mCamera.mZoomMode;
        camera.mZoomLevels        = mPresentation.mCamera.mZoomLevels;
        camera.mZoom              = camera.mZoomLevels.front();
        mPresentation             = {};
        mPresentation.mCamera     = camera;
        mShownResult              = MatchResult::Open;
        mSimulationAccumulator    = 0.0;
        mStartState.mMatchRunning = true;
        mScreen                   = Screen::Match;
    }

    void Game::submit( const GameCommand& command )
    {
        if( !mWorldRules.execute( mWorld, command ) )
            return;

        const std::uint32_t controllerId = std::visit( []( const auto& value ) { return value.mControllerId; }, command );
        if( controllerId != mWorld.mLocalFactionId )
            return;

        // Placing, demolishing, scrapping and picking research are one-off actions.
        // Ordering a ship, cancelling an order or sending ships leaves the current
        // action alone.
        if( std::holds_alternative<ColonizePlanet>( command ) || std::holds_alternative<BuildShip>( command )
            || std::holds_alternative<CancelConstruction>( command ) || std::holds_alternative<MoveShips>( command )
            || std::holds_alternative<AttackShip>( command ) || std::holds_alternative<AttackPlanet>( command ) )
            return;
        executeCommand( CancelAction{} );
        if( const auto* demolished = std::get_if<DemolishBuilding>( &command ) )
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
        layoutPanel();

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
            mWorldRules.updateShips( mWorld, kFixedSimulationStep );
            mWorldRules.updateCombat( mWorld, kFixedSimulationStep );
            mWorldRules.updateRepairs( mWorld, kFixedSimulationStep );
            mWorldRules.updateOutcome( mWorld, kFixedSimulationStep );
            mSimulationAccumulator -= kFixedSimulationStep;
        }

        // Every way of moving the camera ends here.
        mPresentation.mCamera.keepInside( mWorld.mHalfExtent, mBottomPanel.topBarRect().mHeight, mBottomPanel.panelRect().mHeight );

        std::optional<PlacementPreview> placementPreview;
        const Vec2                      mouse = inputState.mMousePosition;
        const Vec2                      world = mPresentation.mCamera.screenToWorld( mouse );
        mInterface.mHoveredButton             = mBottomPanel.hitTest( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) );
        mInterface.mCancellableBuilding       = std::nullopt;
        mInterface.mDemolitionTarget          = std::nullopt;
        mInterface.mScrappableShipId          = 0;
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
        else if( mInterface.mMode == InterfaceMode::Demolish )
        {
            if( mPresentation.mCamera.allowsBuildingPlacement() )
            {
                // Ships are above the buildings.
                const ShipGroup ships = shipGroupAt( world, true );
                if( !ships.mShips.empty() )
                    mInterface.mScrappableShipId = ships.mShips.front()->mId;
                const BuildingInstance*  building = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, world );
                const ConstructionOrder* order    = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world );
                if( !building && order )
                    building = &order->mBuilding;
                if( building && ships.mShips.empty() )
                {
                    mInterface.mDemolitionTarget = DemolitionTarget{ building->mId, building->mType };
                }
            }
        }
        else if( mInterface.mMode == InterfaceMode::None && mInterface.mSelectedShipIds.empty()
                 && mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, world );
            if( order )
                mInterface.mCancellableBuilding = order->mBuildingType;
        }
        const PlacementPreview* preview = placementPreview ? &*placementPreview : nullptr;
        mPlatform.setCursor( cursorFor( inputState, preview ) );
        drawMatch( preview, nullptr );

        // Each result is announced once; the player may go on afterwards.
        const MatchResult result = mWorld.resultFor( mWorld.mLocalFactionId );
        if( result == mShownResult )
            return;
        mShownResult = result;
        executeCommand( CancelAction{} );
        mInterface.mSelectionBox = std::nullopt;
        mScreen                  = Screen::Result;
    }

    void Game::updateResultScreen( const InputState& inputState )
    {
        const Camera& camera = mPresentation.mCamera;
        updateSelection();
        layoutPanel();
        mResultScreen.layout( camera.mScreenWidth, camera.mScreenHeight );

        std::optional<ResultAction> chosen;
        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey == NeutralKey::Escape && !keyEvent.mRepeat )
                chosen = ResultAction::Continue;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            if( click.mButton == NeutralMouseButton::Left && !chosen )
                chosen = mResultScreen.hitTest( click.mX, click.mY );
        }
        if( chosen == ResultAction::MainMenu )
            executeCommand( OpenStartScreen{} );
        else if( chosen )
            mScreen = Screen::Match;

        const Vec2&      mouse = inputState.mMousePosition;
        const ResultView view{ mResultScreen, mResultScreen.hitTest( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) };
        mInterface.mHoveredButton       = std::nullopt;
        mInterface.mCancellableBuilding = std::nullopt;
        mInterface.mDemolitionTarget    = std::nullopt;
        mPlatform.setCursor( view.mHoveredAction ? CursorShape::Active : CursorShape::Arrow );
        drawMatch( nullptr, &view );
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

        // Placement ends as soon as the camera leaves the surface for the galaxy, or
        // when the menu it was started from is no longer shown.
        if( mInterface.mConstructionMenu != ConstructionMenu::Buildings || !mPresentation.mCamera.allowsBuildingPlacement() )
        {
            mInterface.mBuildingPlacementType = std::nullopt;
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
