// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "input/Input.hpp"
#include "ui/BuildMenu.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/QuickSelection.hpp"
#include "ui/Text.hpp"
#include "ui/ViewLimits.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        // One click or key press in a 1280x800 window with the building menu open.
        struct Scene
        {
            Camera         mCamera;
            BottomPanel    mPanel;
            InterfaceState mInterface;
            InputState     mInput;
            KeyBindings    mKeyBindings;

            Scene()
            {
                mCamera.mZoom                  = mCamera.mZoomLevels[ 1 ];
                mInterface.mSelectedPlanetId   = 7;
                mInterface.mSelectedBuildingId = 8;
                mPanel.layout( mCamera.mScreenWidth, mCamera.mScreenHeight,
                               { .mConstructionMenu = ConstructionMenu::Buildings, .mBuildingTypes = { BuildingType::Windtrap } } );
                mInput.mMousePosition   = { 640.0, 300.0 };
                mInput.mPointerInWindow = true;
            }

            InputResult process() const
            {
                return processInput( mCamera, mPanel, mInterface, mKeyBindings, 1, mInput );
            }
        };

        void testCameraLimits( TestRunner& runner )
        {
            const Vec2 galaxy{ 500.0, 300.0 };
            Camera     camera;
            for( const double zoom : camera.mZoomLevels )
            {
                camera.mZoom = zoom;
                for( const double side : { -1.0, 1.0 } )
                {
                    camera.mCenter = galaxy * ( side * 10.0 );
                    camera.keepInside( {}, galaxy, 20.0, 150.0 );
                    const Vec2 start = camera.screenToWorld( { 0.0, 20.0 } );
                    const Vec2 end   = camera.screenToWorld( { camera.mScreenWidth * 1.0, camera.mScreenHeight - 150.0 } );
                    runner.check( start.mX >= -galaxy.mX - 1e-6 && end.mX <= galaxy.mX + 1e-6 && start.mY >= -galaxy.mY - 1e-6
                                  && end.mY <= galaxy.mY + 1e-6,
                                  "the view stays inside the galaxy" );
                    runner.checkNear( side < 0.0 ? start.mY : end.mY, side * galaxy.mY, "the whole galaxy can be reached" );
                }
            }
            camera.mCenter = galaxy;
            camera.keepInside( { 70.0, 0.0 }, { 10.0, 10.0 }, 0.0, 0.0 );
            runner.checkNear( camera.mCenter.mX, 70.0, "an area smaller than the view is centred" );
            camera.mZoom   = camera.mZoomLevels[ 2 ];
            camera.mCenter = galaxy * 10.0;
            camera.keepInside( { 70.0, 0.0 }, { 100.0, 100.0 }, 0.0, 0.0 );
            runner.checkNear( camera.screenToWorld( { camera.mScreenWidth * 1.0, 0.0 } ).mX, 170.0,
                              "the view stays inside an area off the centre" );
        }

        void testShipSize( TestRunner& runner )
        {
            Camera camera;
            Ship   ship;
            ship.mRadius      = shipDefinition( ShipType::Fighter )->mRadius;
            const auto sizeAt = [ & ]( double zoom ) {
                camera.mZoom = zoom;
                return camera.shipScreenSize( ship );
            };
            const double far  = camera.mZoomLevels[ 0 ];
            const double near = camera.mZoomLevels[ 1 ];
            runner.check( sizeAt( far ) < sizeAt( near ), "ships are smaller in the galaxy view" );
            runner.checkNear( sizeAt( ( far + near ) * 0.5 ), ( sizeAt( far ) + sizeAt( near ) ) * 0.5, "ships grow evenly while zooming" );
            const double closest = sizeAt( camera.mZoomLevels[ 2 ] );
            runner.check( closest > sizeAt( near ), "ships grow with the surface up close" );
            runner.check( closest < 2.0 * kPlanetTileGraphicSize, "ships do not dwarf buildings" );
        }

        void testQuickSelection( TestRunner& runner )
        {
            const auto press = []( const NeutralKeyEvent& key ) {
                Scene scene;
                scene.mInput.mKeyEvents.push_back( key );
                return scene.process().mViewCommands;
            };
            for( const auto& [ key, digit ] :
                 { std::pair{ NeutralKey::Digit0, 0U }, { NeutralKey::Digit4, 4U }, { NeutralKey::Digit9, 9U } } )
            {
                const std::vector<ViewCommand> stored   = press( { key, false, true } );
                const std::vector<ViewCommand> recalled = press( { key } );
                runner.check( stored.size() == 1 && std::holds_alternative<StoreGroup>( stored[ 0 ] )
                              && std::get<StoreGroup>( stored[ 0 ] ).mDigit == digit,
                              "Ctrl and a digit store a group" );
                runner.check( recalled.size() == 1 && std::holds_alternative<RecallGroup>( recalled[ 0 ] )
                              && std::get<RecallGroup>( recalled[ 0 ] ).mDigit == digit,
                              "the digit alone recalls it" );
            }
            runner.check( press( { NeutralKey::Digit4, true } ).empty(), "a held key does not repeat that" );
            const std::vector<ViewCommand> next     = press( { NeutralKey::Period } );
            const std::vector<ViewCommand> previous = press( { NeutralKey::Comma } );
            runner.check( next.size() == 1 && previous.size() == 1 && std::get<CyclePlanets>( next[ 0 ] ).mDirection == 1
                          && std::get<CyclePlanets>( previous[ 0 ] ).mDirection == -1,
                          "period and comma go through the planets" );
            const std::vector<ViewCommand> saved = press( { NeutralKey::F5 } );
            runner.check( saved.size() == 1 && std::holds_alternative<QuickSave>( saved[ 0 ] ) && press( { NeutralKey::F5, true } ).empty(),
                          "F5 saves once" );
            const std::vector<ViewCommand> loaded = press( { NeutralKey::F9 } );
            runner.check( loaded.size() == 1 && std::holds_alternative<QuickLoad>( loaded[ 0 ] )
                          && press( { NeutralKey::F9, true } ).empty(),
                          "F9 loads, but a held key does not confirm it" );

            TestMatch           match;
            const std::uint32_t first  = match.addShip( kPlayer, ShipType::Fighter, { 0.0, 0.0 } );
            const std::uint32_t second = match.addShip( kPlayer, ShipType::Fighter, { 10.0, 0.0 } );
            const std::uint32_t third  = match.addShip( kPlayer, ShipType::Scout, { 40.0, 0.0 } );
            StoredGroups        groups;
            groups.store( 1, { first, second, third } );
            groups.store( 2, { third } );
            groups.store( 2, {} );
            runner.check( groups.ships( 1 ) == std::vector{ first, second } && groups.ships( 2 ) == std::vector{ third }
                          && groups.ships( 3 ).empty(),
                          "a ship moves to its new group, and storing nothing keeps the old one" );
            const std::optional<Vec2> middle = centralShipPosition( match.mWorld, { first, second, third } );
            runner.check( middle && middle->mX == 10.0, "the view goes to the ship in the middle" );
            const Ship* scout = match.mWorld.findShip( third );
            groups.store( 0, { third } );
            runner.check( groups.ships( 2 ).empty() && groups.label( { scout } ) == "0"
                          && groups.label( { match.mWorld.findShip( first ), scout } ) == "1 0" && StoredGroups().label( { scout } ).empty(),
                          "ships show the digit of their group" );
            runner.check( StoredGroups( groups.all() ).all() == groups.all(), "groups can be restored" );
            ShipIdsByDigit older{};
            older[ 1 ] = { first, second };
            older[ 2 ] = { second };
            runner.check( StoredGroups( older ).ships( 1 ) == std::vector{ first }
                          && StoredGroups( older ).ships( 2 ) == std::vector{ second },
                          "a ship of an older save stays in one group only" );
            groups.store( 2, { third } );
            match.mWorld.mShips.erase( second );
            match.mWorld.findShip( third )->mFactionId = kOpponent;
            groups.removeLost( match.mWorld, kPlayer );
            runner.check( groups.ships( 1 ) == std::vector{ first } && groups.ships( 2 ).empty(), "lost ships leave their groups" );
            runner.check( !centralShipPosition( match.mWorld, groups.ships( 2 ) ), "an empty group leads nowhere" );

            const std::uint32_t home = match.homeworld( kPlayer ).mId;
            const auto step = [ & ]( std::uint32_t from, int direction ) { return nextOwnPlanet( match.mWorld, kPlayer, from, direction ); };
            runner.check( step( 0, 1 ) == home && step( home, 1 ) == home && step( match.homeworld( kOpponent ).mId, -1 ) == home,
                          "with a single planet the keys always lead home" );
            std::vector<std::uint32_t> own{ home };
            for( const Planet& planet : match.mWorld.mGalaxy.planets() )
            {
                if( planet.mOwnerFactionId == 0 && own.size() < 3 )
                    own.push_back( planet.mId );
            }
            for( const std::uint32_t planetId : own )
                match.mWorld.findPlanet( planetId )->mOwnerFactionId = kPlayer;
            std::ranges::sort( own );
            runner.check( own.size() == 3 && step( own[ 0 ], 1 ) == own[ 1 ] && step( own[ 1 ], 1 ) == own[ 2 ]
                          && step( own[ 2 ], 1 ) == own[ 0 ],
                          "the next key goes through all own planets and starts again" );
            runner.check( step( own[ 0 ], -1 ) == own[ 2 ] && step( own[ 2 ], -1 ) == own[ 1 ], "the other one goes back" );
            match.faction( kPlayer ).mHomeworldId = own[ 1 ];
            runner.check( step( 0, 1 ) == own[ 1 ], "the keys begin with the homeworld, whatever its ID" );
            match.faction( kPlayer ).mHomeworldId      = home;
            match.homeworld( kPlayer ).mOwnerFactionId = kOpponent;
            std::erase( own, home );
            runner.check( step( 0, 1 ) == own.front(), "without the homeworld it begins with the first planet" );
            for( const std::uint32_t planetId : own )
                match.mWorld.findPlanet( planetId )->mOwnerFactionId = 0;
            runner.check( step( 0, 1 ) == 0, "without planets there is nowhere to go" );
        }

        void testRepairClicks( TestRunner& runner )
        {
            Scene scene;
            scene.mInterface.mMode = InterfaceMode::Repair;
            scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, 640.0F, 300.0F } );
            runner.check( scene.process().mGameCommands.empty(), "a click beside all buildings repairs nothing" );
            scene.mInterface.mRepairTarget = RepairTarget{ 3, BuildingType::Windtrap, 0.0, false };
            runner.check( scene.process().mGameCommands.empty(), "nor does one on an intact building" );
            for( const bool isRepaired : { false, true } )
            {
                scene.mInterface.mRepairTarget = RepairTarget{ 3, BuildingType::Windtrap, 5.0, isRepaired };
                const InputResult     result   = scene.process();
                const RepairBuilding* repair = result.mGameCommands.size() == 1 ? std::get_if<RepairBuilding>( &result.mGameCommands[ 0 ] )
                                                                                : nullptr;
                runner.check( repair && repair->mStarts != isRepaired, "a click starts the repair of a damaged one, or stops it" );
            }
        }

        void testScrapping( TestRunner& runner )
        {
            Scene scene;
            scene.mInterface.mMode             = InterfaceMode::Demolish;
            scene.mInterface.mScrappableShipId = 7;
            scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, 640.0F, 300.0F } );
            const InputResult result = scene.process();
            const ScrapShip*  scrap  = result.mGameCommands.size() == 1 ? std::get_if<ScrapShip>( &result.mGameCommands[ 0 ] ) : nullptr;
            for( const bool control : { false, true } )
            {
                Scene other;
                other.mInput.mKeyControl = control;
                other.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Right, 640.0F, 300.0F } );
                const InputResult sent = other.process();
                const ContextClick* click = sent.mViewCommands.size() == 1 ? std::get_if<ContextClick>( &sent.mViewCommands[ 0 ] ) : nullptr;
                runner.check( click && click->mForcesAttack == control, "only Ctrl forces an attack" );
            }
            runner.check( scrap && scrap->mShipId == 7, "a click in demolish mode scraps the ship under the pointer" );
        }

        void testClicks( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, 640.0F, 300.0F } );
            InputResult result = scene.process();
            runner.check( result.mGameCommands.empty() && result.mViewCommands.size() == 1
                          && std::holds_alternative<SelectAt>( result.mViewCommands[ 0 ] ),
                          "a click on the map selects" );

            scene.mInterface.mBuildingPlacementType = BuildingType::Windtrap;
            result                                  = scene.process();
            const PlaceBuilding* placement = result.mGameCommands.size() == 1 ? std::get_if<PlaceBuilding>( &result.mGameCommands[ 0 ] )
                                                                              : nullptr;
            runner.check( placement && placement->mPlanetId == 7 && placement->mType == BuildingType::Windtrap,
                          "while placing, a click orders the building on the selected planet" );

            scene.mCamera.mZoom = scene.mCamera.mZoomLevels[ 0 ];
            runner.check( scene.process().mGameCommands.empty(), "nothing is placed in the galaxy view" );

            scene.mCamera.mZoom                   = scene.mCamera.mZoomLevels[ 1 ];
            scene.mInput.mMouseButtonDown[ 0 ].mY = static_cast<float>( scene.mCamera.mScreenHeight ) - 3.0F;
            result                                = scene.process();
            runner.check( result.mGameCommands.empty() && result.mViewCommands.empty(), "a click on the panel does not reach the map" );

            scene.mInput.mMouseButtonDown[ 0 ] = { NeutralMouseButton::Right, 640.0F, 300.0F };
            result                             = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<CancelAction>( result.mViewCommands[ 0 ] ),
                          "a right click ends the current action" );
        }

        void testExtendingSelection( TestRunner& runner )
        {
            for( const bool shift : { false, true } )
            {
                Scene scene;
                scene.mInput.mKeyShift = shift;
                scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, 640.0F, 300.0F } );
                const InputResult result = scene.process();
                const SelectAt*   select = result.mViewCommands.size() == 1 ? std::get_if<SelectAt>( &result.mViewCommands[ 0 ] ) : nullptr;
                runner.check( select && select->mExtendsSelection == shift, "Shift extends the selection" );
            }
        }

        void testEdgeScrolling( TestRunner& runner )
        {
            Scene      scene;
            const auto scrolls = [ & ]( const Vec2& position ) {
                scene.mInput.mMousePosition = position;
                const Vec2 direction        = edgeScrollDirection( scene.mCamera, scene.mPanel, scene.mInput );
                return direction.mX != 0.0 || direction.mY != 0.0;
            };
            runner.check( !scrolls( { 640.0, 300.0 } ), "the map rests while the pointer is in the middle" );
            runner.check( scrolls( { 1.0, 300.0 } ) && scrolls( { 1279.0, 300.0 } ), "the map scrolls at both sides" );
            scene.mInput.mPointerInWindow = false;
            runner.check( !scrolls( { 1.0, 300.0 } ), "the map rests while the pointer is outside the window" );
            scene.mInput.mPointerInWindow   = true;
            scene.mInput.mEdgeScrollAllowed = false;
            runner.check( !scrolls( { 1.0, 300.0 } ), "edge scrolling can be held back" );
            scene.mInput.mEdgeScrollAllowed = true;
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                runner.check( !scrolls( { button.mRect.mX + 1.0, button.mRect.mY + 1.0 } ), "buttons can be used without scrolling" );
            }
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                const UiRect& rect = button.mRect;
                if( rect.mY >= scene.mPanel.topBarRect().mHeight )
                    continue;
                runner.check( !scrolls( { rect.mX + 1.0, 3.0 } ) && !scrolls( { rect.mX - 4.0, 3.0 } )
                              && !scrolls( { rect.mX + rect.mWidth + 4.0, 3.0 } ),
                              "the gaps around the buttons of the top bar do not scroll" );
                runner.check( scrolls( { rect.mX + 1.0, 0.0 } ) && scrolls( { rect.mX - 4.0, 1.0 } ),
                              "the very edge scrolls even above and beside the buttons" );
            }
            runner.check( scrolls( { 60.0, 0.0 } ), "the map still scrolls at the top, away from the buttons" );
        }

        void testFastScrolling( TestRunner& runner )
        {
            Scene      scene;
            const auto pan = [ & ]() {
                const InputResult result = scene.process();
                const PanCamera*  moved = result.mViewCommands.size() == 1 ? std::get_if<PanCamera>( &result.mViewCommands[ 0 ] ) : nullptr;
                return moved ? moved->mDirection.mX : 0.0;
            };
            scene.mInput.mKeysHeld[ static_cast<std::size_t>( NeutralKey::D ) ] = true;
            const double usual                                                  = pan();
            scene.mInput.mKeyShift                                              = true;
            runner.checkNear( pan(), usual * 2.0, "the keys scroll faster with Shift" );
            scene.mInput.mKeysHeld[ static_cast<std::size_t>( NeutralKey::D ) ] = false;
            scene.mInput.mMousePosition                                         = { 1279.0, 300.0 };
            runner.checkNear( pan(), usual, "the window edge does not" );
        }

        void testEscape( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mKeyEvents.push_back( { NeutralKey::Escape, false } );
            InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<OpenStartScreen>( result.mViewCommands[ 0 ] ),
                          "Escape opens the start screen" );
            scene.mInterface.mMode = InterfaceMode::Demolish;
            result                 = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<CancelAction>( result.mViewCommands[ 0 ] ),
                          "Escape first ends the current action" );
            scene.mInterface.mMode               = InterfaceMode::None;
            scene.mInput.mKeyEvents[ 0 ].mRepeat = true;
            runner.check( scene.process().mViewCommands.empty(), "a held Escape key does not leave the match" );
        }

        void testMinimap( TestRunner& runner )
        {
            Scene scene;
            runner.check( scene.mPanel.minimapRect().mWidth == 0.0F, "there is no minimap unless asked for" );
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, { .mMinimapAspect = 1.6 } );
            const UiRect& map = scene.mPanel.minimapRect();
            runner.check( map.mX + map.mWidth <= scene.mCamera.mScreenWidth && map.mY + map.mHeight <= scene.mPanel.panelRect().mY,
                          "the minimap lies on screen, above the panel" );

            const float x = map.mX + map.mWidth * 0.75F;
            const float y = map.mY + map.mHeight * 0.5F;
            scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, x, y } );
            const InputResult   result = scene.process();
            const CenterCamera* center = result.mViewCommands.size() == 1 ? std::get_if<CenterCamera>( &result.mViewCommands[ 0 ] )
                                                                          : nullptr;
            runner.check( center && result.mGameCommands.empty(), "a click on the minimap only moves the camera" );
            runner.checkNear( center ? center->mMapShare.mX : 0.0, 0.75, "the camera goes to the clicked place (x)" );
            runner.checkNear( center ? center->mMapShare.mY : 0.0, 0.5, "the camera goes to the clicked place (y)" );

            // The drag goes on outside the minimap, but not beyond the galaxy.
            const Scene clicked = scene;
            scene.mInput.mMouseButtonDown.clear();
            scene.mInput.mLeftButtonHeld      = true;
            scene.mInput.mLeftButtonPressedAt = { x, y };
            scene.mInput.mMousePosition       = { 1.0, map.mY + map.mHeight * 0.25 };
            const InputResult   dragged       = scene.process();
            const CenterCamera* follow        = dragged.mViewCommands.size() == 1 ? std::get_if<CenterCamera>( &dragged.mViewCommands[ 0 ] )
                                                                                  : nullptr;
            runner.check( follow != nullptr, "dragging on the minimap moves the camera without edge scrolling" );
            runner.checkNear( follow ? follow->mMapShare.mX : -1.0, 0.0, "a drag stops at the minimap's border (x)" );
            runner.checkNear( follow ? follow->mMapShare.mY : -1.0, 0.25, "a drag follows the pointer (y)" );
            scene.mInput.mLeftButtonHeld = false;
            scene.mInput.mMousePosition  = { 640.0, 300.0 };
            runner.check( scene.process().mViewCommands.empty(), "releasing the button ends the drag" );
            scene.mInput.mLeftButtonHeld      = true;
            scene.mInput.mLeftButtonPressedAt = { 640.0, 300.0 };
            scene.mInput.mMousePosition       = { x, y };
            runner.check( scene.process().mViewCommands.empty(), "a drag from the map does not start on the minimap" );
            scene = clicked;

            scene.mInput.mMouseButtonDown[ 0 ].mButton = NeutralMouseButton::Right;
            runner.check( scene.process().mViewCommands.empty(), "a right click on the minimap does not reach the map behind it" );
            scene.mInterface.mSelectedShipIds = { 1 };
            const InputResult         ordered = scene.process();
            const SendShipsToMinimap* send    = ordered.mViewCommands.size() == 1
                                                ? std::get_if<SendShipsToMinimap>( &ordered.mViewCommands[ 0 ] )
                                                : nullptr;
            runner.check( send && ordered.mGameCommands.empty(), "a right click on the minimap sends the selected ships" );
            runner.checkNear( send ? send->mMapShare.mX : 0.0, 0.75, "the ships go to the clicked place (x)" );
            runner.checkNear( send ? send->mMapShare.mY : 0.0, 0.5, "the ships go to the clicked place (y)" );
        }

        void testMinimapAccess( TestRunner& runner )
        {
            for( const BuildingType type : { BuildingType::Starport, BuildingType::LargeStarport } )
            {
                TestMatch           match;
                const std::uint32_t home = match.homeworld( kPlayer ).mId;
                match.addBuilding( match.homeworld( kOpponent ).mId, type );
                runner.check( !hasGalaxyMap( match.mWorld, kPlayer ), "there is no minimap before the first own Starport" );
                match.faction( kPlayer ).mTechnologies = { Technology::DeepSpaceReconnaissance };
                runner.check( farthestZoomLevel( match.mWorld, kPlayer ) == 2,
                              "a match starts at the closest zoom, whatever is researched" );
                match.faction( kPlayer ).mTechnologies.clear();
                match.addBuilding( home, type );
                runner.check( hasGalaxyMap( match.mWorld, kPlayer ), "a Starport of either size brings the minimap" );
                runner.check( farthestZoomLevel( match.mWorld, kPlayer ) == 1, "and the second zoom level" );
                match.faction( kPlayer ).mTechnologies = { Technology::DeepSpaceReconnaissance };
                runner.check( farthestZoomLevel( match.mWorld, kPlayer ) == 0, "research then opens the galaxy view" );
                match.mWorld.mBuildings.at( home ).clear();
                match.revealGalaxy();
                runner.check( hasGalaxyMap( match.mWorld, kPlayer ), "it stays when the Starport is lost after exploring" );
            }
        }

        void testResearchKey( TestRunner& runner )
        {
            // In the smallest window.
            BottomPanel  panel;
            PanelContent content;
            content.mMode = InterfaceMode::Research;
            panel.layout( 800, 600, content );
            runner.check( panel.windowRect().mY + panel.windowRect().mHeight <= panel.panelRect().mY,
                          "the research window has room for all technologies" );

            Scene scene;
            scene.mInput.mKeyEvents.push_back( { NeutralKey::R, false } );
            const InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<ToggleResearchWindow>( result.mViewCommands[ 0 ] ),
                          "R toggles the research window" );
            scene.mInput.mKeyEvents[ 0 ].mRepeat = true;
            runner.check( scene.process().mViewCommands.empty(), "holding R does not make the window flicker" );
        }

        void testTradeWindow( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mKeyEvents.push_back( { NeutralKey::T, false } );
            InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<ToggleTradeWindow>( result.mViewCommands[ 0 ] ),
                          "T toggles the trade window" );
            scene.mInput.mKeyEvents.clear();

            scene.mInterface.mMode = InterfaceMode::Trade;
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight,
                                 { .mMode = InterfaceMode::Trade, .mTradeRows = { { 2, 3 }, { 4, 5 } } } );
            const auto click = [ & ]( float x, float y ) {
                scene.mInput.mMouseButtonDown = { { NeutralMouseButton::Left, x, y } };
                return scene.process();
            };
            int  changes = 0;
            bool fits    = true;
            bool correct = true;
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                const bool amount = button.mAction == InterfaceAction::ChangeTradeAmount;
                if( !amount && button.mAction != InterfaceAction::ChangeTradeReceiver )
                    continue;
                ++changes;
                fits = fits && scene.mPanel.windowContains( button.mRect.mX, button.mRect.mY )
                       && scene.mPanel.windowContains( button.mRect.mX + button.mRect.mWidth, button.mRect.mY + button.mRect.mHeight );
                result                    = click( button.mRect.mX + 1.0F, button.mRect.mY + 1.0F );
                const AdjustTrade* change = result.mViewCommands.size() == 1 ? std::get_if<AdjustTrade>( &result.mViewCommands[ 0 ] )
                                                                             : nullptr;
                correct                   = correct && change && change->mSellerPlanetId == button.mPlanetId
                          && change->mAmountSteps == ( amount ? button.mDirection : 0 )
                          && change->mReceiverSteps == ( amount ? 0 : button.mDirection );
            }
            runner.check( changes == 8 && fits, "every partner has its four buttons inside the window" );
            runner.check( correct, "each button changes its own route by one step" );

            // Rows for research have no planet that could receive it.
            for( const bool sells : { false, true } )
            {
                scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight,
                                     { .mMode = InterfaceMode::Trade, .mSellsIndustry = sells, .mTradeRows = { { 7, 0 } } } );
                const std::vector<InterfaceButton> buttons = scene.mPanel.buttons();
                int                                steps   = 0;
                for( const InterfaceButton& button : buttons )
                {
                    if( button.mAction == InterfaceAction::ChangeTradeReceiver )
                        steps = 100;
                    if( button.mAction != InterfaceAction::ChangeResearchAmount && button.mAction != InterfaceAction::ChangeResearchOffer )
                        continue;
                    const InputResult pressed = click( button.mRect.mX + 1.0F, button.mRect.mY + 1.0F );
                    const auto*       trade   = std::get_if<AdjustResearchTrade>( &pressed.mViewCommands.at( 0 ) );
                    const auto*       offer   = std::get_if<AdjustResearchOffer>( &pressed.mViewCommands.at( 0 ) );
                    const bool        fitting = sells ? offer && offer->mSteps == button.mDirection
                                                      : trade && trade->mSellerFactionId == 7 && trade->mSteps == button.mDirection;
                    steps += fitting ? 1 : 100;
                }
                runner.check( steps == 2, "research has its own two buttons" );
            }

            // Prices are changed on the page for selling only.
            for( const bool sells : { false, true } )
            {
                scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight,
                                     { .mMode = InterfaceMode::Trade, .mSellsIndustry = sells, .mTradeRows = { { 1, 0 }, { 1, 9 } } } );
                int research = 0;
                int industry = 0;
                for( const InterfaceButton& button : scene.mPanel.buttons() )
                {
                    if( button.mAction != InterfaceAction::ChangeTradePrice && button.mAction != InterfaceAction::ChangeResearchPrice )
                        continue;
                    const InputResult pressed = click( button.mRect.mX + 1.0F, button.mRect.mY + 1.0F );
                    const auto*       price   = std::get_if<AdjustPrice>( &pressed.mViewCommands.at( 0 ) );
                    const auto*       other   = std::get_if<AdjustResearchPrice>( &pressed.mViewCommands.at( 0 ) );
                    industry += price && price->mPlanetId == 9 && price->mSteps == button.mDirection;
                    research += other && other->mSteps == button.mDirection;
                }
                runner.check( industry == ( sells ? 2 : 0 ) && research == industry, "each price has two buttons" );
            }

            // The page for selling, with more planets than fit at once.
            PanelContent offers{ .mMode = InterfaceMode::Trade, .mSellsIndustry = true, .mTradePage = 1000 };
            for( std::uint32_t planetId = 1; planetId <= 50; ++planetId )
                offers.mTradeRows.push_back( { 1, planetId } );
            BottomPanel panel;
            panel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, offers );
            const std::size_t pages = panel.tradePageCount();
            runner.check( pages > 1 && panel.tradePage() == pages - 1, "long lists have pages, and there is none after the last" );
            runner.check( panel.windowRect().mY + panel.windowRect().mHeight <= panel.panelRect().mY, "each page fits on the screen" );
            std::vector<TradeRow> shown;
            for( offers.mTradePage = 0; offers.mTradePage < pages; ++offers.mTradePage )
            {
                panel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, offers );
                for( const InterfaceButton& button : panel.buttons() )
                {
                    if( button.mAction == InterfaceAction::ChangeTradeOffer && button.mDirection > 0 )
                        shown.push_back( { button.mFactionId, button.mPlanetId } );
                }
            }
            runner.check( shown == offers.mTradeRows, "the pages show every planet once" );

            result = click( 640.0F, 500.0F );
            runner.check( !result.mViewCommands.empty() && std::holds_alternative<CancelAction>( result.mViewCommands[ 0 ] ),
                          "a click elsewhere closes the window" );
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                if( button.mAction == InterfaceAction::ToggleTrade )
                    result = click( button.mRect.mX + 1.0F, button.mRect.mY + 1.0F );
            }
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<ToggleTradeWindow>( result.mViewCommands[ 0 ] ),
                          "its button closes the window only once" );
        }

        void testDiplomacyWindow( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mKeyEvents.push_back( { NeutralKey::F, false } );
            InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<ToggleDiplomacyWindow>( result.mViewCommands[ 0 ] ),
                          "F toggles the diplomacy window" );
            scene.mInput.mKeyEvents.clear();

            PanelContent content{ .mMode = InterfaceMode::Diplomacy };
            content.mDiplomacyRows = { { 2, diplomacy::Standing::Neutral, false },
                                       { 3, diplomacy::Standing::War, false },
                                       { 4, diplomacy::Standing::War, true },
                                       { 5, diplomacy::Standing::WarDeclared, false } };
            scene.mInterface.mMode = InterfaceMode::Diplomacy;
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, content );
            std::size_t choices = 0;
            bool        fits    = true;
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                if( button.mFactionId == 0 )
                    continue;
                ++choices;
                fits = fits && scene.mPanel.windowContains( button.mRect.mX, button.mRect.mY )
                       && scene.mPanel.windowContains( button.mRect.mX + button.mRect.mWidth, button.mRect.mY + button.mRect.mHeight );
                scene.mInput.mMouseButtonDown = { { NeutralMouseButton::Left, button.mRect.mX + 1.0F, button.mRect.mY + 1.0F } };
                result                        = scene.process();
                if( button.mAction == InterfaceAction::AcceptPeace || button.mAction == InterfaceAction::DeclinePeace )
                {
                    const AnswerPeace* answer = result.mGameCommands.size() == 1 ? std::get_if<AnswerPeace>( &result.mGameCommands[ 0 ] )
                                                                                 : nullptr;
                    runner.check( answer && answer->mFactionId == 4
                                  && answer->mAccepts == ( button.mAction == InterfaceAction::AcceptPeace ),
                                  "a peace offer is answered" );
                }
                else if( button.mAction == InterfaceAction::ChooseAttitude )
                {
                    const ChooseAttitude* choice = result.mViewCommands.size() == 1
                                                   ? std::get_if<ChooseAttitude>( &result.mViewCommands[ 0 ] )
                                                   : nullptr;
                    runner.check( choice && choice->mFactionId == 2 && choice->mAttitude == button.mAttitude, "an attitude is chosen" );
                }
            }
            runner.check( choices == 8 && fits, "each relation has its own buttons inside the window" );
        }

        void testShipButtons( TestRunner& runner )
        {
            Scene scene;
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight,
                                 { .mConstructionMenu = ConstructionMenu::Ships, .mShipTypes = { ShipType::Scout, ShipType::ColonyShip } } );
            for( const ShipType type : { ShipType::Scout, ShipType::ColonyShip } )
            {
                scene.mInput.mMouseButtonDown.clear();
                for( const InterfaceButton& button : scene.mPanel.buttons() )
                {
                    if( button.mShipType == type )
                        scene.mInput.mMouseButtonDown.push_back(
                        { NeutralMouseButton::Left, button.mRect.mX + 1.0F, button.mRect.mY + 1.0F } );
                }
                const InputResult result = scene.process();
                const BuildShip*  order = result.mGameCommands.size() == 1 ? std::get_if<BuildShip>( &result.mGameCommands[ 0 ] ) : nullptr;
                runner.check( order && order->mPlanetId == 7 && order->mStarportId == 8 && order->mType == type,
                              "each ship button of the Starport orders its ship" );
            }
        }

        void testMenuButton( TestRunner& runner )
        {
            // From the smallest window to a wide one.
            for( const int width : { 800, 1280, 1920 } )
            {
                BottomPanel panel;
                panel.layout( width, 600, {} );
                const auto menu = std::ranges::find( panel.buttons(), InterfaceAction::OpenMenu, &InterfaceButton::mAction );
                runner.check( menu != panel.buttons().end(), "the top bar has a button for the menu" );
                if( menu == panel.buttons().end() )
                    return;
                const UiRect& rect = menu->mRect;
                runner.check( rect.mWidth >= 50.0F, "the menu button has room for its text" );
                if( width >= 1280 )
                    runner.check( rect.mX + rect.mWidth * 0.5F == static_cast<float>( width ) * 0.5F,
                                  "the menu button is in the middle of the top bar" );
                for( const InterfaceButton& other : panel.buttons() )
                {
                    if( other.mAction != InterfaceAction::OpenMenu && other.mRect.mY < panel.topBarRect().mHeight )
                        runner.check( rect.mX + rect.mWidth <= other.mRect.mX, "the menu button covers no other button" );
                }
            }

            Scene scene;
            for( const InterfaceButton& button : scene.mPanel.buttons() )
            {
                if( button.mAction == InterfaceAction::OpenMenu )
                    scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, button.mRect.mX + 1.0F, button.mRect.mY + 1.0F } );
            }
            const InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<OpenStartScreen>( result.mViewCommands[ 0 ] ),
                          "the menu button opens the start screen" );
        }

        void testDescriptions( TestRunner& runner )
        {
            const std::string text = "One: two three, four";
            runner.check( wrapText( text, text.size(), 2 ) == std::vector{ text }, "a text that fits stays on one line" );
            runner.check( wrapText( text, 17, 2 ) == std::vector<std::string>{ "One: two three,", "four" },
                          "a longer one breaks between its parts" );
            runner.check( wrapText( "One two three four", 13, 2 ) == std::vector<std::string>{ "One two three", "four" },
                          "or between words" );
            runner.check( wrapText( "Undivided", 4, 2 ) == std::vector<std::string>{ "Undivided" }, "a single word is never split" );

            // In the smallest window.
            BottomPanel panel;
            panel.layout( 800, 600, {} );
            const std::size_t columns = static_cast<std::size_t>( panel.detailsRect().mWidth / kDetailColumnWidth );
            const auto        fits    = [ & ]( const std::string& description ) {
                const std::vector<std::string> lines = wrapText( description, columns, kDetailLines );
                return lines.size() <= kDetailLines
                       && std::ranges::all_of( lines, [ & ]( const std::string& line ) { return line.size() <= columns; } );
            };
            for( const InterfaceButton& button : panel.buttons() )
            {
                if( button.mAction == InterfaceAction::Repair || button.mAction == InterfaceAction::Demolish )
                    runner.check( panel.detailsRect().mX + panel.detailsRect().mWidth <= button.mRect.mX,
                                  "descriptions end before the buttons" );
            }
            Faction faction;
            for( const TechnologyDefinition& technology : technologyDefinitions() )
                faction.mTechnologies.push_back( technology.mTechnology );
            for( const BuildingType type : availableBuildings( faction ) )
            {
                const std::string description = describeBuilding( *buildingDefinition( type ) );
                runner.check( fits( description ), "the description fits: " + description );
            }
            for( const BuildingType starport : { BuildingType::Starport, BuildingType::LargeStarport } )
            {
                for( const ShipType type : availableShips( faction, starport ) )
                {
                    const std::string description = describeShip( *shipDefinition( type ) );
                    runner.check( fits( description ), "the description fits: " + description );
                }
            }
        }

        void testBuildMenu( TestRunner& runner )
        {
            using enum BuildingType;
            Faction faction;
            runner.check( availableBuildings( faction ) == std::vector{ Windtrap, DrillingTower, TradingPost, Laboratory },
                          "without research only the basic buildings are offered, in their order" );
            runner.check( availableShips( faction, Starport ).empty() && availableShips( faction, LargeStarport ).empty(), "and no ships" );
            faction.mTechnologies = { Technology::Mining };
            runner.check( availableBuildings( faction ) == std::vector{ Windtrap, DrillingTower, IronMine, TradingPost, Laboratory },
                          "an improved building appears next to its basic version" );
            faction.mTechnologies = { Technology::Spaceflight };
            runner.check( availableShips( faction, Starport ) == std::vector{ ShipType::Scout, ShipType::ColonyShip },
                          "ships that need another technology stay hidden" );
            for( const TechnologyDefinition& technology : technologyDefinitions() )
                faction.mTechnologies.push_back( technology.mTechnology );
            const std::vector<BuildingType> all = availableBuildings( faction );
            runner.check( all
                          == std::vector{ Windtrap, FusionReactor, DrillingTower, IronMine, Refinery, TradingPost, Laboratory,
                                          ResearchCentre, Starport, LargeStarport, Repair, ShieldGenerator, CannonTower, RocketTower },
                          "with all technologies every building is offered in its order" );
            runner.check( availableShips( faction, Starport ) == shipsBuiltAt( Starport )
                          && availableShips( faction, LargeStarport ) == shipsBuiltAt( LargeStarport ),
                          "and every ship" );
            for( const int width : { 800, 1280, 1920 } )
            {
                BottomPanel panel;
                panel.layout( width, 600, { .mConstructionMenu = ConstructionMenu::Buildings, .mBuildingTypes = all } );
                float       end = 0.0F;
                std::size_t fit = 0;
                for( const InterfaceButton& button : panel.buttons() )
                {
                    if( button.mAction != InterfaceAction::PlaceBuilding )
                        continue;
                    fit += button.mRect.mX >= end && button.mRect.mX + button.mRect.mWidth <= static_cast<float>( width );
                    end = button.mRect.mX + button.mRect.mWidth;
                }
                runner.check( fit == all.size(), "all building buttons fit beside each other" );
            }
        }

        void testStayingHome( TestRunner& runner )
        {
            const Vec2 home{ 100.0, -50.0 };
            Camera     camera;
            camera.limitZoom( 1 );
            runner.check( !camera.showsGalaxy() && camera.allowsBuildingPlacement() && camera.mTargetZoomLevel == 1,
                          "a closed level moves the view in to the next one" );
            camera.mZoom              = camera.mZoomLevels[ 2 ];
            camera.mZoomTransitioning = true;
            camera.limitZoom( 1 );
            runner.check( camera.mZoom == camera.mZoomLevels[ 2 ] && camera.mZoomTransitioning, "closer views are not affected" );
            camera.mZoom = camera.mZoomLevels[ 0 ];
            camera.limitZoom( 0 );
            runner.check( camera.showsGalaxy(), "without a limit the galaxy view is open" );

            camera.mCenter = home + Vec2{ 300.0, 400.0 };
            camera.keepNear( home, kHomeworldRadius );
            runner.checkNear( std::hypot( camera.mCenter.mX - home.mX, camera.mCenter.mY - home.mY ), kHomeworldRadius,
                              "the camera cannot leave the homeworld" );
            camera.mCenter = home + Vec2{ 3.0, 4.0 };
            camera.keepNear( home, kHomeworldRadius );
            runner.check( camera.mCenter.mX == home.mX + 3.0 && camera.mCenter.mY == home.mY + 4.0, "but moves freely above it" );
        }

        void testViewArea( TestRunner& runner )
        {
            TestMatch           match;
            WorldState&         world = match.mWorld;
            const std::uint32_t home  = match.homeworld( kPlayer ).mId;
            const Vec2&         whole = world.mHalfExtent;
            match.addBuilding( home, BuildingType::Starport );
            for( const double side : { 0.0, 0.3, 1.0 } )
            {
                world.findPlanet( home )->mPosition = whole * side;
                const ViewArea area                 = viewArea( world, kPlayer );
                runner.checkNear( area.mHalfExtent.mX, 0.4 * whole.mX, "a Starport shows 40% of the galaxy's width" );
                runner.checkNear( area.mHalfExtent.mY, 0.4 * whole.mY, "and of its height" );
                runner.checkNear( area.mCenter.mX, std::min( side, 0.6 ) * whole.mX, "around the homeworld, but inside the galaxy (x)" );
                runner.checkNear( area.mCenter.mY, std::min( side, 0.6 ) * whole.mY, "around the homeworld, but inside the galaxy (y)" );
            }
            match.faction( kPlayer ).mTechnologies = { Technology::DeepSpaceReconnaissance };
            const ViewArea area                    = viewArea( world, kPlayer );
            runner.check( area.mCenter.mX == 0.0 && area.mCenter.mY == 0.0 && area.mHalfExtent.mX == whole.mX
                          && area.mHalfExtent.mY == whole.mY,
                          "the galaxy view shows everything" );
        }

        void testBuildingNotices( TestRunner& runner )
        {
            TestMatch     match;
            const Planet& home = match.homeworld( kPlayer );
            for( const std::uint32_t planetId : { home.mId, match.homeworld( kOpponent ).mId } )
            {
                match.addBuilding( planetId, BuildingType::Laboratory );
                match.addBuilding( planetId, BuildingType::Windtrap );
            }
            std::vector<BuildingInstance>& buildings = match.mWorld.mBuildings.at( home.mId );
            BuildingInstance&              building  = buildings[ 1 ];
            building.mDamage                         = 10.0;
            NoticeLog log;
            log.catchUp( match.mWorld, kPlayer );
            const auto update = [ & ]( double seconds ) { log.update( match.mWorld, kPlayer, seconds ); };
            const auto shows  = [ & ]( NoticeTopic topic, const std::string& text ) {
                return log.notices().size() == 1 && log.notices()[ 0 ].mSubject == NoticeSubject{ topic, 0, home.mId }
                       && log.notices()[ 0 ].mType == NoticeType::Alert && log.notices()[ 0 ].mText == text;
            };
            match.mWorld.mBuildings.at( match.homeworld( kOpponent ).mId )[ 1 ].mDamage += 5.0;
            building.mDamage -= 5.0;
            update( 1.0 );
            runner.check( log.notices().empty(), "neither a repair nor the damage of a rival is an attack" );

            building.mDamage += 5.0;
            update( 1.0 );
            const std::string name = buildingDefinition( building.mType )->mName;
            runner.check( shows( NoticeTopic::BuildingAttack, name + " under attack" ), "an attack on a building is reported" );
            const Vec2 position = WorldRules::buildingPosition( match.mWorld, home, building );
            const auto leadsTo  = [ & ]() {
                return log.notices().empty() ? Vec2{} : noticePosition( match.mWorld, kPlayer, log.notices()[ 0 ] ).value_or( Vec2{} );
            };
            runner.check( leadsTo().mX == position.mX && leadsTo().mY == position.mY, "the message leads to the building" );
            bool isRepeated = false;
            for( int i = 0; i < 60; ++i )
            {
                building.mDamage += 1.0;
                update( 1.0 );
                isRepeated = i > 20 && !log.notices().empty() ? true : isRepeated;
            }
            runner.check( !isRepeated, "it disappears by itself, and a long attack is reported once" );
            update( 1000.0 );
            building.mDamage += 1.0;
            update( 1.0 );
            runner.check( shows( NoticeTopic::BuildingAttack, name + " under attack" ), "a later one is reported again" );
            update( 1000.0 );

            const Destruction ship{ {}, 1.0, kPlayer };
            const Destruction foreign{ {}, 1.0, kOpponent, home.mId, BuildingType::Laboratory };
            const Destruction lost{ position, 1.0, kPlayer, home.mId, BuildingType::Laboratory };
            log.reportLosses( { ship, foreign }, kPlayer );
            runner.check( log.notices().empty(), "ships and the losses of others are not reported" );
            log.reportLosses( { lost }, kPlayer );
            runner.check( shows( NoticeTopic::BuildingLoss, buildingDefinition( BuildingType::Laboratory )->mName + " destroyed" )
                          && leadsTo().mX == position.mX,
                          "a destroyed building is reported" );
            log.reportLosses( { lost, lost }, kPlayer );
            runner.check( shows( NoticeTopic::BuildingLoss, "3 buildings destroyed" ), "further ones are counted" );
            update( 1000.0 );
            log.reportLosses( { lost }, kPlayer );
            runner.check( shows( NoticeTopic::BuildingLoss, buildingDefinition( BuildingType::Laboratory )->mName + " destroyed" ),
                          "until the message has disappeared" );
        }

        void testShipNotices( TestRunner& runner )
        {
            TestMatch match;
            match.setRelation( kPlayer, kOpponent, Attitude::Neutral );
            const Planet& home = match.homeworld( kPlayer );
            NoticeLog     log;
            log.catchUp( match.mWorld, kPlayer );
            const double sight  = planetSight( match.faction( kPlayer ), home );
            const auto   at     = [ & ]( double distance ) { return home.mPosition + Vec2{ distance, 0.0 }; };
            const auto   update = [ & ]( double seconds ) { log.update( match.mWorld, kPlayer, seconds ); };
            const auto   find   = [ & ]( NoticeTopic topic ) -> const Notice* {
                const auto it = std::ranges::find_if( log.notices(),
                                                          [ topic ]( const Notice& notice ) { return notice.mSubject.mTopic == topic; } );
                return it == log.notices().end() ? nullptr : &*it;
            };

            const std::uint32_t fighterId = match.addShip( kOpponent, ShipType::Fighter, at( sight - 1.0 ) );
            update( 1.0 );
            runner.check( !find( NoticeTopic::Warships ), "ships of a neutral faction are not reported" );
            match.setRelation( kPlayer, kOpponent, Attitude::Hostile );
            match.mWorld.findShip( fighterId )->mPosition = at( sight + 1.0 );
            update( 1.0 );
            runner.check( !find( NoticeTopic::Warships ), "nor are enemies that no planet sees" );
            match.mWorld.findShip( fighterId )->mPosition = at( sight - 1.0 );
            update( 1.0 );
            const Notice* notice = find( NoticeTopic::Warships );
            runner.check( notice && notice->mType == NoticeType::Alert && notice->mSubject.mPlanetId == home.mId
                          && notice->mSubject.mFactionId == kOpponent,
                          "an enemy warship in sight of a planet is reported" );
            if( !notice )
                return;
            const Notice sighting = *notice;

            const std::uint32_t closerId = match.addShip( kOpponent, ShipType::Fighter, at( sight - 10.0 ) );
            const auto          position = [ & ]() { return noticePosition( match.mWorld, kPlayer, sighting ).value_or( Vec2{} ); };
            runner.checkNear( position().mX, at( sight - 10.0 ).mX, "the message leads to the closest ship" );
            update( 60.0 );
            runner.check( !find( NoticeTopic::Warships ), "the message disappears by itself, and ships that stay are reported once" );
            match.mWorld.mShips.erase( closerId );
            match.mWorld.findShip( fighterId )->mPosition = at( sight + 1.0 );
            update( 1.0 );
            match.mWorld.findShip( fighterId )->mPosition = at( sight - 1.0 );
            update( 1.0 );
            runner.check( !find( NoticeTopic::Warships ), "also if they leave for a moment" );
            match.mWorld.mShips.clear();
            runner.checkNear( position().mX, home.mPosition.mX, "once they are gone, the message leads to the planet" );
            update( 1000.0 );
            match.addShip( kOpponent, ShipType::Fighter, at( sight - 1.0 ) );
            update( 1.0 );
            runner.check( find( NoticeTopic::Warships ), "a later attack is reported again" );
            match.mWorld.mShips.clear();
            update( 1000.0 );

            match.addShip( kOpponent, ShipType::Scout, at( sight - 1.0 ) );
            update( 1.0 );
            runner.check( !find( NoticeTopic::Warships ), "unarmed ships are not reported" );
        }

        void testViewNotices( TestRunner& runner )
        {
            TestMatch match;
            NoticeLog log;
            log.catchUp( match.mWorld, kPlayer );
            const auto opens = [ & ]() {
                log.update( match.mWorld, kPlayer, 1.0 );
                const bool isNew = log.notices().size() == 1 && log.notices()[ 0 ].mSubject.mTopic == NoticeTopic::View;
                log.update( match.mWorld, kPlayer, 1000.0 );
                const bool stays = isNew && log.notices().size() == 1;
                if( stays )
                    log.dismiss( log.notices()[ 0 ].mId );
                log.update( match.mWorld, kPlayer, 1.0 );
                return stays && log.notices().empty();
            };
            runner.check( !opens(), "without progress there is no message about the view" );
            match.addBuilding( match.homeworld( kPlayer ).mId, BuildingType::Starport );
            runner.check( opens(), "the first Starport is reported once, until the message is clicked" );
            NoticeLog loaded;
            loaded.catchUp( match.mWorld, kPlayer );
            loaded.update( match.mWorld, kPlayer, 1.0 );
            runner.check( loaded.notices().empty(), "a loaded match does not repeat it" );
            match.faction( kPlayer ).mTechnologies = { Technology::DeepSpaceReconnaissance };
            runner.check( opens(), "so is the galaxy view" );
        }

        void testSavingNotices( TestRunner& runner )
        {
            const TestMatch match;
            NoticeLog       log;
            log.catchUp( match.mWorld, kPlayer );
            log.reportSaving( "" );
            log.reportSaving( "" );
            runner.check( log.notices().size() == 1 && log.notices()[ 0 ].mType == NoticeType::Info, "saving is confirmed" );
            log.update( match.mWorld, kPlayer, 1000.0 );
            runner.check( log.notices().empty(), "for a short time" );
            log.reportSaving( "Broken" );
            log.update( match.mWorld, kPlayer, 1000.0 );
            runner.check( log.notices().size() == 1 && log.notices()[ 0 ].mText == "Broken", "a failure stays until it is clicked" );
            log.askToLoad( "F9" );
            runner.check( log.isAskingToLoad(), "loading has to be confirmed" );
            log.update( match.mWorld, kPlayer, 1000.0 );
            runner.check( !log.isAskingToLoad(), "within a short time" );
            log.reportLoading( "Broken" );
            runner.check( !log.isAskingToLoad(), "a failure is no question" );
            log.reportLoading( "" );
            runner.check( log.notices().back().mType == NoticeType::Info, "success is confirmed" );
            runner.check( isAboutTrade( NoticeTopic::Purchase ) && !isAboutTrade( NoticeTopic::Loading )
                          && !isAboutTrade( NoticeTopic::Saving ),
                          "these messages do not lead to the trade window" );
        }

        void testZoomLevels( TestRunner& runner )
        {
            // Extreme settings must still give three separate levels.
            for( const double tile : { -5.0, kDefaultLevel2TilePixels, 1000.0 } )
            {
                for( const double planet : { -5.0, kDefaultLevel3PlanetPixels, 1000.0 } )
                {
                    const std::array<double, 3> levels = cameraZoomLevels( tile, planet );
                    runner.check( levels[ 0 ] > 0.0 && levels[ 0 ] < levels[ 1 ] && levels[ 1 ] < levels[ 2 ], "zoom levels are in order" );
                }
            }
            Camera camera;
            runner.check( camera.showsGalaxy() && !camera.allowsBuildingPlacement(), "the farthest level is the galaxy view" );
            camera.mZoom = camera.mZoomLevels[ 1 ];
            runner.check( !camera.showsGalaxy() && camera.allowsBuildingPlacement(), "building starts at the second level" );
        }

        void testSelectionBox( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mLeftButtonHeld = true;
            runner.check( scene.process().mViewCommands.empty(), "holding the button without a click on the map starts no box" );

            scene.mInterface.mSelectionBox = SelectionBox{};
            InputResult             result = scene.process();
            const DragSelectionBox* drag   = result.mViewCommands.size() == 1 ? std::get_if<DragSelectionBox>( &result.mViewCommands[ 0 ] )
                                                                              : nullptr;
            const Vec2              world  = scene.mCamera.screenToWorld( scene.mInput.mMousePosition );
            runner.check( drag && drag->mWorldPosition.mX == world.mX && drag->mWorldPosition.mY == world.mY,
                          "the box follows the pointer" );
            scene.mInput.mLeftButtonHeld = false;
            result                       = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<FinishSelectionBox>( result.mViewCommands[ 0 ] ),
                          "releasing the button finishes the box" );

            const double pixel = 1.0 / scene.mCamera.mZoom;
            runner.check( !scene.mCamera.isDragged( {}, { 3.0 * pixel, 0.0 } ) && scene.mCamera.isDragged( {}, { 20.0 * pixel, 0.0 } ),
                          "a small movement is still a click" );
        }

    } // namespace

    void testInput( TestRunner& runner )
    {
        testCameraLimits( runner );
        testShipSize( runner );
        testClicks( runner );
        testQuickSelection( runner );
        testRepairClicks( runner );
        testScrapping( runner );
        testEdgeScrolling( runner );
        testExtendingSelection( runner );
        testFastScrolling( runner );
        testEscape( runner );
        testMinimap( runner );
        testMinimapAccess( runner );
        testSelectionBox( runner );
        testResearchKey( runner );
        testShipButtons( runner );
        testTradeWindow( runner );
        testDiplomacyWindow( runner );
        testBuildMenu( runner );
        testMenuButton( runner );
        testDescriptions( runner );
        testStayingHome( runner );
        testViewArea( runner );
        testBuildingNotices( runner );
        testShipNotices( runner );
        testViewNotices( runner );
        testSavingNotices( runner );
        testZoomLevels( runner );
    }

} // namespace gm::test
