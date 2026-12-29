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

        // The position may lie outside the minimap while dragging.
        CenterCamera centerCameraFromMinimap( const BottomPanel& bottomPanel, const Vec2& position )
        {
            const UiRect& map = bottomPanel.minimapRect();
            return { { std::clamp( ( position.mX - map.mX ) / map.mWidth, 0.0, 1.0 ),
                       std::clamp( ( position.mY - map.mY ) / map.mHeight, 0.0, 1.0 ) } };
        }

        // A drag that started on the minimap goes on when the pointer leaves it.
        bool dragsMinimap( const BottomPanel& bottomPanel, const InputState& inputState )
        {
            const float x = static_cast<float>( inputState.mLeftButtonPressedAt.mX );
            const float y = static_cast<float>( inputState.mLeftButtonPressedAt.mY );
            return inputState.mLeftButtonHeld && bottomPanel.minimapContains( x, y ) && !bottomPanel.researchWindowContains( x, y );
        }

    } // namespace

    Vec2 edgeScrollDirection( const Camera& camera, const BottomPanel& bottomPanel, const InputState& inputState )
    {
        const Vec2& mouse = inputState.mMousePosition;
        const float x     = static_cast<float>( mouse.mX );
        const float y     = static_cast<float>( mouse.mY );
        // Buttons and the minimap near an edge stay usable without moving the map.
        if( !inputState.mPointerInWindow || !inputState.mEdgeScrollAllowed || bottomPanel.hitTest( x, y )
            || bottomPanel.minimapContains( x, y ) || dragsMinimap( bottomPanel, inputState ) )
            return {};
        return screenEdgeAt( camera, mouse );
    }

    InputResult processInput( const Camera& camera, const BottomPanel& bottomPanel, const InterfaceState& interface,
                              std::uint32_t controllerId, const std::vector<std::uint32_t>& factionIds, const InputState& inputState )
    {
        InputResult result;
        const bool  actionActive = interface.mMode != InterfaceMode::None || interface.mBuildingPlacementType.has_value();

        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey == NeutralKey::Escape )
            {
                // End the current action first; a held key must not go on to leave.
                if( !keyEvent.mRepeat )
                {
                    if( actionActive )
                        result.mViewCommands.emplace_back( CancelAction{} );
                    else
                        result.mViewCommands.emplace_back( OpenStartScreen{} );
                }
            }
            else if( keyEvent.mKey == NeutralKey::R )
            {
                if( !keyEvent.mRepeat )
                    result.mViewCommands.emplace_back( ToggleResearchWindow{} );
            }
            else if( keyEvent.mKey == NeutralKey::Home )
            {
                result.mViewCommands.emplace_back( ResetCamera{} );
            }
            else if( !keyEvent.mRepeat )
            {
                std::size_t factionIndex = factionIds.size();
                switch( keyEvent.mKey )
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
                    result.mViewCommands.emplace_back( JumpToFactionHomeworld{ factionIds[ factionIndex ] } );
                }
            }
        }

        for( const NeutralMouseWheelEvent& wheel : inputState.mMouseWheel )
        {
            if( camera.mZoomMode == ZoomMode::Continuous )
            {
                const double factor = std::pow( kContinuousZoomFactorPerWheelUnit, wheel.mY );
                result.mViewCommands.emplace_back( ZoomCameraContinuous{ inputState.mMousePosition, factor } );
            }
            else
            {
                const int direction = wheel.mY > 0.0F ? 1 : -1;
                result.mViewCommands.emplace_back( ZoomCameraStepped{ inputState.mMousePosition, direction } );
            }
        }

        for( const NeutralMouseButtonEvent& buttonEvent : inputState.mMouseButtonDown )
        {
            const Vec2 world = camera.screenToWorld( { buttonEvent.mX, buttonEvent.mY } );
            if( buttonEvent.mButton == NeutralMouseButton::Left )
            {
                const std::optional<InterfaceButton> button = bottomPanel.hitTest( buttonEvent.mX, buttonEvent.mY );
                // A click elsewhere closes the research window and still does what it
                // normally does. The research button closes the window by itself.
                if( interface.mMode == InterfaceMode::Research && !bottomPanel.researchWindowContains( buttonEvent.mX, buttonEvent.mY )
                    && !( button && button->mAction == InterfaceAction::ToggleResearch ) )
                {
                    result.mViewCommands.emplace_back( CancelAction{} );
                }
                if( button )
                {
                    switch( button->mAction )
                    {
                        case InterfaceAction::BuildShip:
                            if( button->mShipType )
                            {
                                result.mGameCommands.emplace_back(
                                BuildShip{ controllerId, interface.mSelectedPlanetId, interface.mSelectedBuildingId, *button->mShipType } );
                            }
                            break;
                        case InterfaceAction::Demolish: result.mViewCommands.emplace_back( ToggleDemolition{} ); break;
                        case InterfaceAction::ToggleResearch: result.mViewCommands.emplace_back( ToggleResearchWindow{} ); break;
                        case InterfaceAction::SelectResearch:
                            if( button->mTechnology )
                            {
                                result.mGameCommands.emplace_back( SelectResearch{ controllerId, *button->mTechnology } );
                            }
                            break;
                        case InterfaceAction::PlaceBuilding:
                            if( button->mBuildingType )
                            {
                                result.mViewCommands.emplace_back( ToggleBuildingPlacement{ *button->mBuildingType } );
                            }
                            break;
                        case InterfaceAction::CancelConstruction:
                            result.mGameCommands.emplace_back(
                            CancelConstruction{ controllerId, interface.mSelectedPlanetId, button->mOrderId } );
                            break;
                    }
                    continue;
                }
            }
            if( buttonEvent.mButton == NeutralMouseButton::Right && actionActive )
            {
                result.mViewCommands.emplace_back( CancelAction{} );
                continue;
            }
            if( buttonEvent.mButton == NeutralMouseButton::Left && !bottomPanel.researchWindowContains( buttonEvent.mX, buttonEvent.mY )
                && bottomPanel.minimapContains( buttonEvent.mX, buttonEvent.mY ) )
            {
                result.mViewCommands.emplace_back( centerCameraFromMinimap( bottomPanel, { buttonEvent.mX, buttonEvent.mY } ) );
                continue;
            }
            // The panel covers the world, so clicks on it never reach the map.
            if( bottomPanel.containsPoint( buttonEvent.mX, buttonEvent.mY ) )
                continue;

            if( buttonEvent.mButton == NeutralMouseButton::Left )
            {
                if( interface.mMode == InterfaceMode::Demolish )
                {
                    if( camera.allowsBuildingPlacement() && interface.mScrappableShipId != 0 )
                    {
                        result.mGameCommands.emplace_back( ScrapShip{ controllerId, interface.mScrappableShipId } );
                    }
                    else if( camera.allowsBuildingPlacement() )
                    {
                        result.mGameCommands.emplace_back( DemolishBuilding{ controllerId, world } );
                    }
                }
                else if( interface.mBuildingPlacementType && camera.allowsBuildingPlacement() )
                {
                    result.mGameCommands.emplace_back(
                    PlaceBuilding{ controllerId, interface.mSelectedPlanetId, world, *interface.mBuildingPlacementType } );
                }
                else if( !interface.mBuildingPlacementType )
                {
                    result.mViewCommands.emplace_back( SelectAt{ world } );
                }
            }
            else
            {
                result.mViewCommands.emplace_back( ContextClick{ world } );
            }
        }

        if( interface.mSelectionBox )
        {
            if( inputState.mLeftButtonHeld )
                result.mViewCommands.emplace_back( DragSelectionBox{ camera.screenToWorld( inputState.mMousePosition ) } );
            else
                result.mViewCommands.emplace_back( FinishSelectionBox{} );
        }

        if( dragsMinimap( bottomPanel, inputState ) )
            result.mViewCommands.emplace_back( centerCameraFromMinimap( bottomPanel, inputState.mMousePosition ) );

        Vec2 pan = edgeScrollDirection( camera, bottomPanel, inputState );
        if( inputState.mKeyA || inputState.mKeyLeft )
            pan.mX -= 1.0;
        if( inputState.mKeyD || inputState.mKeyRight )
            pan.mX += 1.0;
        if( inputState.mKeyW || inputState.mKeyUp )
            pan.mY -= 1.0;
        if( inputState.mKeyS || inputState.mKeyDownHeld )
            pan.mY += 1.0;
        // Keyboard and edge scrolling together are not faster than one of them.
        pan.mX = std::clamp( pan.mX, -1.0, 1.0 );
        pan.mY = std::clamp( pan.mY, -1.0, 1.0 );
        if( pan.mX != 0.0 || pan.mY != 0.0 )
        {
            result.mViewCommands.emplace_back( PanCamera{ pan } );
        }
        return result;
    }

    Vec2 screenEdgeAt( const Camera& camera, const Vec2& position )
    {
        Vec2         edge;
        const double margin = std::max( camera.mScreenHeight * kEdgeScrollShare, kMinimumEdgeScrollPixels );
        if( position.mX < margin )
            edge.mX = -1.0;
        else if( position.mX >= camera.mScreenWidth - margin )
            edge.mX = 1.0;
        if( position.mY < margin )
            edge.mY = -1.0;
        else if( position.mY >= camera.mScreenHeight - margin )
            edge.mY = 1.0;
        return edge;
    }

} // namespace gm
