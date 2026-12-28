// library includes
#include <algorithm>
#include <cmath>
#include <optional>

// project includes
#include "input/Input.hpp"

namespace gm
{
    namespace
    {

        constexpr double kContinuousZoomFactorPerWheelUnit = 1.15;
        // The camera scrolls while the pointer is this close to a window edge. The
        // width follows the window's height, so it feels alike on every screen.
        constexpr double kEdgeScrollShare         = 0.02;
        constexpr double kMinimumEdgeScrollPixels = 12.0;

    } // namespace

    Vec2 edgeScrollDirection( const Camera& camera, const BottomPanel& bottomPanel, const InputState& inputState )
    {
        Vec2        direction;
        const Vec2& mouse = inputState.mousePosition;
        // Buttons near an edge stay usable without moving the map.
        if( !inputState.pointerInWindow || bottomPanel.hitTest( static_cast<float>( mouse.x ), static_cast<float>( mouse.y ) ) )
            return direction;
        const double margin = std::max( camera.screenHeight * kEdgeScrollShare, kMinimumEdgeScrollPixels );
        if( mouse.x < margin )
            direction.x = -1.0;
        else if( mouse.x >= camera.screenWidth - margin )
            direction.x = 1.0;
        if( mouse.y < margin )
            direction.y = -1.0;
        else if( mouse.y >= camera.screenHeight - margin )
            direction.y = 1.0;
        return direction;
    }

    InputResult processInput( const Camera& camera, const BottomPanel& bottomPanel, const InterfaceState& interface,
                              std::uint32_t controllerId, const std::vector<std::uint32_t>& factionIds, const InputState& inputState )
    {
        InputResult result;
        const bool  actionActive = interface.mode != InterfaceMode::None || interface.buildingPlacementType.has_value();

        for( const NeutralKeyEvent& keyEvent : inputState.keyEvents )
        {
            if( keyEvent.key == NeutralKey::Escape )
            {
                // End the current action first; a held key must not go on to leave.
                if( !keyEvent.repeat )
                {
                    if( actionActive )
                        result.viewCommands.emplace_back( CancelAction{} );
                    else
                        result.viewCommands.emplace_back( OpenStartScreen{} );
                }
            }
            else if( keyEvent.key == NeutralKey::Home )
            {
                result.viewCommands.emplace_back( ResetCamera{} );
            }
            else if( !keyEvent.repeat )
            {
                std::size_t factionIndex = factionIds.size();
                switch( keyEvent.key )
                {
                    case NeutralKey::Digit1: factionIndex = 0; break;
                    case NeutralKey::Digit2: factionIndex = 1; break;
                    case NeutralKey::Digit3: factionIndex = 2; break;
                    case NeutralKey::Digit4: factionIndex = 3; break;
                    case NeutralKey::Digit5: factionIndex = 4; break;
                    case NeutralKey::Digit6: factionIndex = 5; break;
                    case NeutralKey::Digit7: factionIndex = 6; break;
                    case NeutralKey::Digit8: factionIndex = 7; break;
                    case NeutralKey::Digit9: factionIndex = 8; break;
                    default: break;
                }
                if( factionIndex < factionIds.size() )
                {
                    result.viewCommands.emplace_back( JumpToFactionHomeworld{ factionIds[ factionIndex ] } );
                }
            }
        }

        for( const NeutralMouseWheelEvent& wheel : inputState.mouseWheel )
        {
            if( camera.zoomMode == ZoomMode::Continuous )
            {
                const double factor = std::pow( kContinuousZoomFactorPerWheelUnit, wheel.y );
                result.viewCommands.emplace_back( ZoomCameraContinuous{ inputState.mousePosition, factor } );
            }
            else
            {
                const int direction = wheel.y > 0.0F ? 1 : -1;
                result.viewCommands.emplace_back( ZoomCameraStepped{ inputState.mousePosition, direction } );
            }
        }

        for( const NeutralMouseButtonEvent& buttonEvent : inputState.mouseButtonDown )
        {
            const Vec2 world = camera.screenToWorld( { buttonEvent.x, buttonEvent.y } );
            if( buttonEvent.button == NeutralMouseButton::Left )
            {
                const std::optional<InterfaceButton> button = bottomPanel.hitTest( buttonEvent.x, buttonEvent.y );
                // A click elsewhere closes the research window and still does what it
                // normally does. The research button closes the window by itself.
                if( interface.mode == InterfaceMode::Research && !bottomPanel.researchWindowContains( buttonEvent.x, buttonEvent.y )
                    && !( button && button->action == InterfaceAction::ToggleResearch ) )
                {
                    result.viewCommands.emplace_back( CancelAction{} );
                }
                if( button )
                {
                    switch( button->action )
                    {
                        case InterfaceAction::Colonize: result.viewCommands.emplace_back( ToggleColonization{} ); break;
                        case InterfaceAction::Demolish: result.viewCommands.emplace_back( ToggleDemolition{} ); break;
                        case InterfaceAction::ToggleResearch: result.viewCommands.emplace_back( ToggleResearchWindow{} ); break;
                        case InterfaceAction::SelectResearch:
                            if( button->technology )
                            {
                                result.gameCommands.emplace_back( SelectResearch{ controllerId, *button->technology } );
                            }
                            break;
                        case InterfaceAction::PlaceBuilding:
                            if( button->buildingType )
                            {
                                result.viewCommands.emplace_back( ToggleBuildingPlacement{ *button->buildingType } );
                            }
                            break;
                        case InterfaceAction::CancelConstruction:
                            result.gameCommands.emplace_back(
                            CancelConstruction{ controllerId, interface.selectedPlanetId, button->orderId } );
                            break;
                    }
                    continue;
                }
            }
            if( buttonEvent.button == NeutralMouseButton::Right && actionActive )
            {
                result.viewCommands.emplace_back( CancelAction{} );
                continue;
            }
            // The panel covers the world, so clicks on it never reach the map.
            if( bottomPanel.containsPoint( buttonEvent.x, buttonEvent.y ) )
                continue;

            if( buttonEvent.button == NeutralMouseButton::Left )
            {
                if( interface.mode == InterfaceMode::Colonize )
                {
                    result.gameCommands.emplace_back( ColonizePlanet{ controllerId, world } );
                }
                else if( interface.mode == InterfaceMode::Demolish )
                {
                    if( camera.allowsBuildingPlacement() )
                    {
                        result.gameCommands.emplace_back( DemolishBuilding{ controllerId, world } );
                    }
                }
                else if( interface.buildingPlacementType && camera.allowsBuildingPlacement() )
                {
                    result.gameCommands.emplace_back(
                    PlaceBuilding{ controllerId, interface.selectedPlanetId, world, *interface.buildingPlacementType } );
                }
                else if( !interface.buildingPlacementType )
                {
                    result.viewCommands.emplace_back( SelectAt{ world } );
                }
            }
            else
            {
                result.viewCommands.emplace_back( ContextClick{ world } );
            }
        }

        Vec2 pan = edgeScrollDirection( camera, bottomPanel, inputState );
        if( inputState.keyA || inputState.keyLeft )
            pan.x -= 1.0;
        if( inputState.keyD || inputState.keyRight )
            pan.x += 1.0;
        if( inputState.keyW || inputState.keyUp )
            pan.y -= 1.0;
        if( inputState.keyS || inputState.keyDownHeld )
            pan.y += 1.0;
        // Keyboard and edge scrolling together are not faster than one of them.
        pan.x = std::clamp( pan.x, -1.0, 1.0 );
        pan.y = std::clamp( pan.y, -1.0, 1.0 );
        if( pan.x != 0.0 || pan.y != 0.0 )
        {
            result.viewCommands.emplace_back( PanCamera{ pan } );
        }
        return result;
    }

} // namespace gm
