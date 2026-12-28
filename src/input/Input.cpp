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

    } // namespace

    InputResult processInput( const Camera& camera, const BottomPanel& bottomPanel, const InterfaceState& interface,
                              std::uint32_t controllerId, const std::vector<std::uint32_t>& factionIds, const InputState& inputState )
    {
        InputResult result;
        const bool  actionActive = interface.mode != InterfaceMode::None || interface.buildingPlacementType.has_value();
        if( inputState.quitRequested )
            result.viewCommands.emplace_back( QuitGame{} );

        for( const NeutralKeyEvent& keyEvent : inputState.keyEvents )
        {
            if( keyEvent.key == NeutralKey::Escape )
            {
                // End the current action first; a held key must not go on to quit.
                if( !keyEvent.repeat )
                {
                    if( actionActive )
                        result.viewCommands.emplace_back( CancelAction{} );
                    else
                        result.viewCommands.emplace_back( QuitGame{} );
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

        Vec2 pan;
        if( inputState.keyA || inputState.keyLeft )
            pan.x -= 1.0;
        if( inputState.keyD || inputState.keyRight )
            pan.x += 1.0;
        if( inputState.keyW || inputState.keyUp )
            pan.y -= 1.0;
        if( inputState.keyS || inputState.keyDownHeld )
            pan.y += 1.0;
        if( pan.x != 0.0 || pan.y != 0.0 )
        {
            result.viewCommands.emplace_back( PanCamera{ pan } );
        }
        return result;
    }

} // namespace gm
