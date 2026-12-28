// library includes
#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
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
    }

    bool Game::initialize( ZoomMode zoomMode )
    {
        if( !platform_.initialize( presentation_.camera.screenWidth, presentation_.camera.screenHeight ) )
        {
            SDL_Log( "SDL_CreateWindow failed: %s", SDL_GetError() );
            return false;
        }
        if( !renderer_.initialize( platform_.window() ) )
            return false;

        const MatchSetup matchSetup = prototypeMatchSetup();
        std::string      galaxyError;
        if( !worldRules_.initializeMatch( world_, matchSetup, galaxyError ) )
        {
            SDL_Log( "%s", galaxyError.c_str() );
            return false;
        }
        neutralAIs_.clear();
        for( const MatchFactionSetup& factionSetup : matchSetup.factions )
        {
            if( !factionSetup.controlledByAI )
                continue;
            NeutralAI ai;
            ai.configure( factionSetup.id, factionSetup.homeworldId );
            neutralAIs_.push_back( ai );
        }

        interface_                    = {};
        interface_.selectedPlanetId   = world_.localFaction().homeworldId;
        presentation_.camera.center   = { 0.0, 0.0 };
        presentation_.camera.zoomMode = zoomMode;
        running_                      = true;
        return true;
    }


    void Game::executeCommand( const QuitGame& )
    {
        running_ = false;
    }

    void Game::executeCommand( const ResetCamera& )
    {
        presentation_.camera.center = { 0.0, 0.0 };
    }

    void Game::executeCommand( const JumpToFactionHomeworld& command )
    {
        const Faction* faction = world_.findFaction( command.factionId );
        if( !faction )
            return;
        const Planet* homeworld = world_.galaxy.findPlanet( faction->homeworldId );
        if( !homeworld )
            return;
        presentation_.camera.center = homeworld->position;
        selectPlanetAt( homeworld->position );
    }

    void Game::executeCommand( const CancelAction& )
    {
        interface_.mode                  = InterfaceMode::None;
        interface_.buildingPlacementType = std::nullopt;
    }

    void Game::toggleMode( InterfaceMode mode )
    {
        interface_.buildingPlacementType = std::nullopt;
        interface_.mode                  = interface_.mode == mode ? InterfaceMode::None : mode;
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

    void Game::executeCommand( const ToggleBuildingPlacement& command )
    {
        const BuildingDefinition* definition = buildingDefinition( command.buildingType );
        if( !definition || !isUnlocked( world_.localFaction(), *definition ) || !presentation_.camera.allowsBuildingPlacement() )
            return;
        // Cancelling stays possible, but debt or a full queue blocks new buildings.
        if( interface_.buildingPlacementType != command.buildingType
            && ( world_.localFaction().resources.inDebt() || WorldRules::isBuildQueueFull( world_, interface_.selectedPlanetId ) ) )
            return;
        if( interface_.buildingPlacementType == command.buildingType )
        {
            interface_.mode                  = InterfaceMode::None;
            interface_.buildingPlacementType = std::nullopt;
        }
        else
        {
            interface_.mode                  = InterfaceMode::None;
            interface_.buildingPlacementType = command.buildingType;
        }
    }

    void Game::executeCommand( const PanCamera& command )
    {
        presentation_.pendingPan.x += command.direction.x;
        presentation_.pendingPan.y += command.direction.y;
    }

    void Game::executeCommand( const ZoomCameraContinuous& command )
    {
        const Vec2 before         = presentation_.camera.screenToWorld( command.anchor );
        presentation_.camera.zoom = std::clamp( presentation_.camera.zoom * command.factor, kMinCameraZoom, kMaxCameraZoom );
        const Vec2 after          = presentation_.camera.screenToWorld( command.anchor );
        presentation_.camera.center += before - after;
        presentation_.camera.zoomTransitioning = false;
    }

    void Game::executeCommand( const ZoomCameraStepped& command )
    {
        if( presentation_.camera.zoomTransitioning )
        {
            const double zoomDistance = presentation_.camera.zoomTransitionTarget - presentation_.camera.zoomTransitionStart;
            const double progress     = zoomDistance == 0.0
                                        ? 1.0
                                        : ( presentation_.camera.zoom - presentation_.camera.zoomTransitionStart ) / zoomDistance;
            if( progress < 0.75 )
                return;
        }

        const int nextLevel = std::clamp( presentation_.camera.targetZoomLevel + command.direction, 0,
                                          static_cast<int>( kCameraZoomLevels.size() ) - 1 );
        if( nextLevel == presentation_.camera.targetZoomLevel )
            return;

        presentation_.camera.zoomAnchorScreen      = command.anchor;
        presentation_.camera.zoomTransitionStart   = presentation_.camera.zoom;
        presentation_.camera.zoomTransitionTarget  = kCameraZoomLevels[ static_cast<std::size_t>( nextLevel ) ];
        presentation_.camera.zoomTransitionElapsed = 0.0;
        presentation_.camera.zoomTransitioning     = true;
        presentation_.camera.targetZoomLevel       = nextLevel;
    }

    void Game::updateCameraZoom( double deltaSeconds )
    {
        if( !presentation_.camera.zoomTransitioning )
            return;

        constexpr double kZoomTransitionSeconds    = 1.0;
        const Vec2       before                    = presentation_.camera.screenToWorld( presentation_.camera.zoomAnchorScreen );
        presentation_.camera.zoomTransitionElapsed = std::min( presentation_.camera.zoomTransitionElapsed + deltaSeconds,
                                                               kZoomTransitionSeconds );
        const double t                             = presentation_.camera.zoomTransitionElapsed / kZoomTransitionSeconds;
        const double eased                         = t * t * ( 3.0 - 2.0 * t );
        presentation_.camera.zoom                  = presentation_.camera.zoomTransitionStart
                                    + ( presentation_.camera.zoomTransitionTarget - presentation_.camera.zoomTransitionStart ) * eased;
        const Vec2 after = presentation_.camera.screenToWorld( presentation_.camera.zoomAnchorScreen );
        presentation_.camera.center += before - after;

        if( presentation_.camera.zoomTransitionElapsed >= kZoomTransitionSeconds )
        {
            presentation_.camera.zoom              = presentation_.camera.zoomTransitionTarget;
            presentation_.camera.zoomTransitioning = false;
        }
    }

    void Game::updateSelection()
    {
        const std::uint32_t      planetId   = interface_.selectedPlanetId;
        const std::uint32_t      buildingId = interface_.selectedBuildingId;
        const BuildingInstance*  building   = world_.findBuilding( planetId, buildingId );
        const ConstructionOrder* order      = world_.findOrder( planetId, buildingId );
        const BuildingInstance*  selected   = building ? building : order ? &order->building : nullptr;
        if( !selected || selected->factionId != world_.localFactionId )
        {
            interface_.selectedBuildingId = 0;
            building                      = nullptr;
        }

        std::erase_if( interface_.selectedShipIds, [ & ]( std::uint32_t shipId ) {
            const Ship* ship = world_.findShip( shipId );
            return !ship || ship->factionId != world_.localFactionId;
        } );

        interface_.constructionMenu = ConstructionMenu::None;
        if( building && building->type == BuildingType::CommandCenter )
        {
            interface_.constructionMenu = ConstructionMenu::Buildings;
        }
        else if( building && building->type == BuildingType::Starport )
        {
            interface_.constructionMenu = ConstructionMenu::Ships;
        }

        // Placement ends as soon as the camera leaves the surface for the galaxy, and
        // any action ends when the menu it was started from is no longer shown.
        if( interface_.constructionMenu != ConstructionMenu::Buildings || !presentation_.camera.allowsBuildingPlacement() )
        {
            interface_.buildingPlacementType = std::nullopt;
        }
        if( interface_.constructionMenu != ConstructionMenu::Ships && interface_.mode == InterfaceMode::Colonize )
        {
            interface_.mode = InterfaceMode::None;
        }
    }

    void Game::executeCommand( const SelectAt& command )
    {
        if( selectShipAt( command.worldPosition ) )
            return;
        selectPlanetAt( command.worldPosition );
        // Buildings can only be picked at zoom levels where they are clearly seen.
        if( !presentation_.camera.allowsBuildingPlacement() )
            return;
        const BuildingInstance* building = WorldRules::findBuildingAt( world_, world_.localFactionId, command.worldPosition );
        if( building )
        {
            interface_.selectedBuildingId = building->id;
        }
        else if( const ConstructionOrder* order = WorldRules::findOrderAt( world_, world_.localFactionId, command.worldPosition ) )
        {
            interface_.selectedBuildingId = order->id;
        }
    }

    void Game::selectPlanetAt( const Vec2& worldPosition )
    {
        const std::vector<std::uint32_t>& discovered = world_.localFaction().discoveredPlanetIds;
        for( const Planet& planet : world_.galaxy.planets() )
        {
            if( std::hypot( worldPosition.x - planet.position.x, worldPosition.y - planet.position.y ) > planet.radius )
            {
                continue;
            }
            if( std::find( discovered.begin(), discovered.end(), planet.id ) != discovered.end() )
            {
                interface_.selectedPlanetId   = planet.id;
                interface_.selectedBuildingId = 0;
            }
            return;
        }
    }

    bool Game::selectShipAt( const Vec2& worldPosition )
    {
        interface_.selectedShipIds.clear();
        for( const auto& [ shipId, ship ] : world_.ships )
        {
            if( ship.factionId != world_.localFactionId )
                continue;
            const double hitRadius = std::max( ship.radius * 1.5, 28.0 / presentation_.camera.zoom );
            if( std::hypot( worldPosition.x - ship.position.x, worldPosition.y - ship.position.y ) < hitRadius )
            {
                interface_.selectedShipIds.push_back( shipId );
                return true;
            }
        }
        return false;
    }

    void Game::executeCommand( const ContextClick& command )
    {
        // Only cancel at zoom levels where the building can be clearly seen.
        if( presentation_.camera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( world_, world_.localFactionId, command.worldPosition );
            if( order )
            {
                submit( CancelConstruction{ world_.localFactionId, order->planetId, order->id } );
                return;
            }
        }
        if( !interface_.selectedShipIds.empty() )
        {
            submit( MoveShips{ world_.localFactionId, interface_.selectedShipIds, command.worldPosition } );
        }
    }

    void Game::submit( const GameCommand& command )
    {
        if( !worldRules_.execute( world_, command ) )
            return;

        if( const auto* placed = std::get_if<PlaceBuilding>( &command ) )
        {
            for( NeutralAI& ai : neutralAIs_ )
            {
                ai.onPlacementResult( placed->controllerId, placed->type, true );
            }
        }

        const std::uint32_t controllerId = std::visit( []( const auto& value ) { return value.controllerId; }, command );
        if( controllerId != world_.localFactionId )
            return;

        // Placing, colonizing, demolishing and picking research are one-off actions.
        // Cancelling an order or moving ships leaves the current action alone.
        if( std::holds_alternative<CancelConstruction>( command ) || std::holds_alternative<MoveShips>( command ) )
            return;
        executeCommand( CancelAction{} );
        if( const auto* colonized = std::get_if<ColonizePlanet>( &command ) )
        {
            selectPlanetAt( colonized->worldPosition );
        }
        else if( const auto* demolished = std::get_if<DemolishBuilding>( &command ) )
        {
            selectPlanetAt( demolished->worldPosition );
        }
    }

    int Game::run()
    {
        using clock                  = std::chrono::steady_clock;
        auto   previous              = clock::now();
        double simulationAccumulator = 0.0;

        while( running_ )
        {
            const auto   now          = clock::now();
            const double deltaSeconds = std::clamp( std::chrono::duration<double>( now - previous ).count(), 0.0, 0.05 );
            previous                  = now;
            presentation_.pendingPan  = {};

            int width = 0, height = 0;
            platform_.getWindowSize( width, height );
            presentation_.camera.screenWidth  = width;
            presentation_.camera.screenHeight = height;
            updateSelection();
            // The queue belongs to the planet overview, not to a selected building,
            // and only the player's own construction can be shown and cancelled.
            const Planet* selected  = world_.findPlanet( interface_.selectedPlanetId );
            const auto    queueIt   = world_.constructionQueues.find( interface_.selectedPlanetId );
            const bool    showQueue = interface_.selectedBuildingId == 0 && selected && selected->ownerFactionId == world_.localFactionId
                                   && queueIt != world_.constructionQueues.end();
            bottomPanel_.layout( width, height, showQueue ? &queueIt->second : nullptr, interface_.mode == InterfaceMode::Research,
                                 interface_.constructionMenu );

            const InputState           inputState = platform_.pollInput();
            std::vector<std::uint32_t> factionIds;
            factionIds.reserve( world_.factions.size() );
            for( const auto& [ factionId, faction ] : world_.factions )
            {
                (void)faction;
                factionIds.push_back( factionId );
            }
            std::sort( factionIds.begin(), factionIds.end() );
            const InputResult input = processInput( presentation_.camera, bottomPanel_, interface_, world_.localFactionId, factionIds,
                                                    inputState );
            for( const ViewCommand& command : input.viewCommands )
            {
                std::visit( [ & ]( const auto& value ) { executeCommand( value ); }, command );
            }
            for( const GameCommand& command : input.gameCommands )
                submit( command );

            simulationAccumulator += deltaSeconds;
            while( simulationAccumulator >= kFixedSimulationStep )
            {
                updateCameraZoom( kFixedSimulationStep );
                if( presentation_.pendingPan.x != 0.0 || presentation_.pendingPan.y != 0.0 )
                {
                    constexpr double kCameraPanWorldUnitsPerSecond = 520.0;
                    presentation_.camera.center.x += presentation_.pendingPan.x * kCameraPanWorldUnitsPerSecond * kFixedSimulationStep
                                                     / presentation_.camera.zoom;
                    presentation_.camera.center.y += presentation_.pendingPan.y * kCameraPanWorldUnitsPerSecond * kFixedSimulationStep
                                                     / presentation_.camera.zoom;
                }
                worldRules_.updateEconomy( world_, kFixedSimulationStep );
                worldRules_.updateConstruction( world_, kFixedSimulationStep );
                for( NeutralAI& ai : neutralAIs_ )
                {
                    const std::vector<GameCommand> aiCommands = ai.update( world_, worldRules_, kFixedSimulationStep );
                    for( const GameCommand& command : aiCommands )
                        submit( command );
                }
                for( auto& [ shipId, ship ] : world_.ships )
                {
                    navigation::updateShip( ship, kFixedSimulationStep );
                    (void)shipId;
                }
                simulationAccumulator -= kFixedSimulationStep;
            }

            std::optional<PlacementPreview> placementPreview;
            const Vec2                      mouse = platform_.getMouseScreenPosition();
            const Vec2                      world = presentation_.camera.screenToWorld( mouse );
            interface_.hoveredButton              = bottomPanel_.hitTest( static_cast<float>( mouse.x ), static_cast<float>( mouse.y ) );
            interface_.cancellableBuilding        = std::nullopt;
            interface_.demolitionTarget           = std::nullopt;
            if( bottomPanel_.containsPoint( static_cast<float>( mouse.x ), static_cast<float>( mouse.y ) ) )
            {
                // The pointer is on the interface, not on the world behind it.
            }
            else if( interface_.buildingPlacementType )
            {
                placementPreview = worldRules_.previewBuilding( world_, world_.localFactionId, world, *interface_.buildingPlacementType );
                if( placementPreview && placementPreview->planetId != interface_.selectedPlanetId )
                {
                    placementPreview->canPlace = false;
                }
            }
            else if( interface_.mode == InterfaceMode::Colonize )
            {
                placementPreview = worldRules_.previewColonization( world_, world_.localFactionId, world );
            }
            else if( interface_.mode == InterfaceMode::Demolish )
            {
                if( presentation_.camera.allowsBuildingPlacement() )
                {
                    const BuildingInstance*  building = WorldRules::findBuildingAt( world_, world_.localFactionId, world );
                    const ConstructionOrder* order    = WorldRules::findOrderAt( world_, world_.localFactionId, world );
                    if( !building && order )
                        building = &order->building;
                    if( building )
                    {
                        interface_.demolitionTarget = DemolitionTarget{ building->id, building->type };
                    }
                }
            }
            else if( interface_.mode == InterfaceMode::None && presentation_.camera.allowsBuildingPlacement() )
            {
                const ConstructionOrder* order = WorldRules::findOrderAt( world_, world_.localFactionId, world );
                if( order )
                    interface_.cancellableBuilding = order->buildingType;
            }
            const GameContext context{ world_, presentation_, bottomPanel_, interface_, placementPreview ? &*placementPreview : nullptr };
            renderer_.draw( context );
        }
        return 0;
    }

    void Game::shutdown()
    {
        renderer_.shutdown();
        platform_.shutdown();
    }

} // namespace gm
