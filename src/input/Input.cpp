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
        // So close to the top edge the map scrolls even beside and above the buttons there.
        constexpr double kOutermostPixels = 2.0;
        // How much faster the keys scroll while Shift is held.
        constexpr double kFastScrollFactor = 2.0;

        // The position may lie outside the minimap while dragging.
        Vec2 minimapShare( const BottomPanel& bottomPanel, const Vec2& position )
        {
            const UiRect& map = bottomPanel.minimapRect();
            return { std::clamp( ( position.mX - map.mX ) / map.mWidth, 0.0, 1.0 ),
                     std::clamp( ( position.mY - map.mY ) / map.mHeight, 0.0, 1.0 ) };
        }

        // A drag that started on the minimap goes on when the pointer leaves it.
        bool dragsMinimap( const BottomPanel& bottomPanel, const InputState& inputState )
        {
            const float x = static_cast<float>( inputState.mLeftButtonPressedAt.mX );
            const float y = static_cast<float>( inputState.mLeftButtonPressedAt.mY );
            return inputState.mLeftButtonHeld && bottomPanel.minimapContains( x, y ) && !bottomPanel.windowContains( x, y );
        }

        // The button that opens and closes the window of this mode, if it has one.
        std::optional<InterfaceAction> windowToggle( InterfaceMode mode )
        {
            switch( mode )
            {
                case InterfaceMode::None:
                case InterfaceMode::Demolish:
                case InterfaceMode::Repair: break;
                case InterfaceMode::Research: return InterfaceAction::ToggleResearch;
                case InterfaceMode::Trade: return InterfaceAction::ToggleTrade;
                case InterfaceMode::Diplomacy: return InterfaceAction::ToggleDiplomacy;
            }
            return std::nullopt;
        }

    } // namespace

    Vec2 edgeScrollDirection( const Camera& camera, const BottomPanel& bottomPanel, const InputState& inputState )
    {
        const Vec2& mouse = inputState.mMousePosition;
        const float x     = static_cast<float>( mouse.mX );
        const float y     = static_cast<float>( mouse.mY );
        if( !inputState.mPointerInWindow || !inputState.mEdgeScrollAllowed || dragsMinimap( bottomPanel, inputState ) )
            return {};
        const Vec2 edge = screenEdgeAt( camera, mouse );
        // Pushed against the top edge, the pointer is meant to scroll.
        if( mouse.mY < kOutermostPixels )
            return edge;
        // Buttons and the minimap near an edge stay usable without moving the map.
        if( bottomPanel.hitTest( x, y ) || bottomPanel.minimapContains( x, y ) )
            return {};
        // The buttons of the top bar are so close to the edge that the pointer often
        // misses them by a few pixels on the way there.
        if( edge.mY < 0.0 && bottomPanel.isInTopButtonColumn( x ) )
            return {};
        return edge;
    }

    InputResult processInput( const Camera& camera, const BottomPanel& bottomPanel, const InterfaceState& interface,
                              const KeyBindings& keyBindings, std::uint32_t controllerId, const InputState& inputState )
    {
        InputResult result;
        const bool  actionActive = interface.mMode != InterfaceMode::None || interface.mBuildingPlacementType.has_value();

        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            // A held key must not make windows flicker or go on to leave the match.
            if( keyEvent.mRepeat )
                continue;
            if( keyEvent.mKey == NeutralKey::Escape )
            {
                // End the current action first.
                if( actionActive )
                    result.mViewCommands.emplace_back( CancelAction{} );
                else
                    result.mViewCommands.emplace_back( OpenStartScreen{} );
                continue;
            }
            if( keyEvent.mKey >= NeutralKey::Digit0 && keyEvent.mKey <= NeutralKey::Digit9 )
            {
                const std::size_t digit = static_cast<std::size_t>( keyEvent.mKey ) - static_cast<std::size_t>( NeutralKey::Digit0 );
                if( keyEvent.mControl )
                    result.mViewCommands.emplace_back( StoreGroup{ digit } );
                else
                    result.mViewCommands.emplace_back( RecallGroup{ digit } );
                continue;
            }
            const std::optional<KeyAction> action = keyBindings.actionOf( keyEvent.mKey );
            if( !action )
                continue;
            switch( *action )
            {
                case KeyAction::ResetCamera: result.mViewCommands.emplace_back( ResetCamera{} ); break;
                case KeyAction::ToggleResearch: result.mViewCommands.emplace_back( ToggleResearchWindow{} ); break;
                case KeyAction::ToggleDiplomacy: result.mViewCommands.emplace_back( ToggleDiplomacyWindow{} ); break;
                case KeyAction::ToggleTrade: result.mViewCommands.emplace_back( ToggleTradeWindow{} ); break;
                case KeyAction::PreviousPlanet: result.mViewCommands.emplace_back( CyclePlanets{ -1 } ); break;
                case KeyAction::NextPlanet: result.mViewCommands.emplace_back( CyclePlanets{ 1 } ); break;
                case KeyAction::QuickSave: result.mViewCommands.emplace_back( QuickSave{} ); break;
                case KeyAction::QuickLoad: result.mViewCommands.emplace_back( QuickLoad{} ); break;
                case KeyAction::GameSpeed1: result.mViewCommands.emplace_back( SetGameSpeed{ 1 } ); break;
                case KeyAction::GameSpeed4: result.mViewCommands.emplace_back( SetGameSpeed{ 4 } ); break;
                case KeyAction::GameSpeed8: result.mViewCommands.emplace_back( SetGameSpeed{ 8 } ); break;
                // These work as long as they are held, see below.
                case KeyAction::ScrollUp:
                case KeyAction::ScrollLeft:
                case KeyAction::ScrollDown:
                case KeyAction::ScrollRight: break;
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
                // A click elsewhere closes an open window and still does what it normally
                // does. The button that opened the window closes it by itself.
                const std::optional<InterfaceAction> toggle = windowToggle( interface.mMode );
                if( toggle && !bottomPanel.windowContains( buttonEvent.mX, buttonEvent.mY ) && !( button && button->mAction == *toggle ) )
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
                        case InterfaceAction::Repair: result.mViewCommands.emplace_back( ToggleRepair{} ); break;
                        case InterfaceAction::ToggleResearch: result.mViewCommands.emplace_back( ToggleResearchWindow{} ); break;
                        case InterfaceAction::ToggleTrade: result.mViewCommands.emplace_back( ToggleTradeWindow{} ); break;
                        case InterfaceAction::ToggleDiplomacy: result.mViewCommands.emplace_back( ToggleDiplomacyWindow{} ); break;
                        case InterfaceAction::ChooseAttitude:
                            result.mViewCommands.emplace_back( ChooseAttitude{ button->mFactionId, button->mAttitude } );
                            break;
                        case InterfaceAction::ChangePeaceCredits:
                            result.mViewCommands.emplace_back( AdjustPeaceCredits{ button->mFactionId, button->mDirection } );
                            break;
                        case InterfaceAction::OfferPeace: result.mViewCommands.emplace_back( ProposePeace{ button->mFactionId } ); break;
                        case InterfaceAction::AcceptPeace:
                        case InterfaceAction::DeclinePeace:
                            result.mGameCommands.emplace_back(
                            AnswerPeace{ controllerId, button->mFactionId, button->mAction == InterfaceAction::AcceptPeace } );
                            break;
                        case InterfaceAction::DismissNotice: result.mViewCommands.emplace_back( DismissNotice{ button->mNoticeId } ); break;
                        case InterfaceAction::OpenMenu: result.mViewCommands.emplace_back( OpenStartScreen{} ); break;
                        case InterfaceAction::ShowPurchases: result.mViewCommands.emplace_back( ShowTradePage{ false } ); break;
                        case InterfaceAction::ShowOffers: result.mViewCommands.emplace_back( ShowTradePage{ true } ); break;
                        case InterfaceAction::TurnTradePage:
                            result.mViewCommands.emplace_back( TurnTradePage{ button->mDirection } );
                            break;
                        case InterfaceAction::ChangeTradeOffer:
                            result.mViewCommands.emplace_back( AdjustOffer{ button->mPlanetId, button->mDirection } );
                            break;
                        case InterfaceAction::ChangeTradePrice:
                            result.mViewCommands.emplace_back( AdjustPrice{ button->mPlanetId, button->mDirection } );
                            break;
                        case InterfaceAction::ChangeResearchPrice:
                            result.mViewCommands.emplace_back( AdjustResearchPrice{ button->mDirection } );
                            break;
                        case InterfaceAction::ChangeResearchAmount:
                            result.mViewCommands.emplace_back( AdjustResearchTrade{ button->mFactionId, button->mDirection } );
                            break;
                        case InterfaceAction::ChangeResearchOffer:
                            result.mViewCommands.emplace_back( AdjustResearchOffer{ button->mDirection } );
                            break;
                        case InterfaceAction::ChangeTradeAmount:
                            result.mViewCommands.emplace_back( AdjustTrade{ button->mPlanetId, button->mDirection, 0 } );
                            break;
                        case InterfaceAction::ChangeTradeReceiver:
                            result.mViewCommands.emplace_back( AdjustTrade{ button->mPlanetId, 0, button->mDirection } );
                            break;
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
            if( !bottomPanel.windowContains( buttonEvent.mX, buttonEvent.mY )
                && bottomPanel.minimapContains( buttonEvent.mX, buttonEvent.mY ) )
            {
                const Vec2 share = minimapShare( bottomPanel, { buttonEvent.mX, buttonEvent.mY } );
                if( buttonEvent.mButton == NeutralMouseButton::Left )
                    result.mViewCommands.emplace_back( CenterCamera{ share } );
                else if( !interface.mSelectedShipIds.empty() )
                    result.mViewCommands.emplace_back( SendShipsToMinimap{ share } );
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
                else if( interface.mMode == InterfaceMode::Repair )
                {
                    if( interface.mRepairTarget && interface.mRepairTarget->mDamage > 0.0 )
                        result.mGameCommands.emplace_back( RepairBuilding{ controllerId, world, !interface.mRepairTarget->mIsRepaired } );
                }
                else if( interface.mBuildingPlacementType && camera.allowsBuildingPlacement() )
                {
                    result.mGameCommands.emplace_back(
                    PlaceBuilding{ controllerId, interface.mSelectedPlanetId, world, *interface.mBuildingPlacementType } );
                }
                else if( !interface.mBuildingPlacementType )
                {
                    result.mViewCommands.emplace_back( SelectAt{ world, inputState.mKeyShift } );
                }
            }
            else
            {
                result.mViewCommands.emplace_back( ContextClick{ world, inputState.mKeyControl } );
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
            result.mViewCommands.emplace_back( CenterCamera{ minimapShare( bottomPanel, inputState.mMousePosition ) } );

        Vec2 pan = edgeScrollDirection( camera, bottomPanel, inputState );
        Vec2 keys{};
        if( keyBindings.isHeld( KeyAction::ScrollLeft, inputState ) )
            keys.mX -= 1.0;
        if( keyBindings.isHeld( KeyAction::ScrollRight, inputState ) )
            keys.mX += 1.0;
        if( keyBindings.isHeld( KeyAction::ScrollUp, inputState ) )
            keys.mY -= 1.0;
        if( keyBindings.isHeld( KeyAction::ScrollDown, inputState ) )
            keys.mY += 1.0;
        const bool scrollsByKey = keys.mX != 0.0 || keys.mY != 0.0;
        pan                     = pan + keys;
        // Keyboard and edge scrolling together are not faster than one of them.
        pan.mX = std::clamp( pan.mX, -1.0, 1.0 );
        pan.mY = std::clamp( pan.mY, -1.0, 1.0 );
        if( scrollsByKey && inputState.mKeyShift )
            pan = pan * kFastScrollFactor;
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
