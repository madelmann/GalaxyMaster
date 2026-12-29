// library includes
#include <array>
#include <variant>

// project includes
#include "TestRunner.hpp"
#include "input/Input.hpp"
#include "world/Ships.hpp"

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

            Scene()
            {
                mCamera.mZoom                  = mCamera.mZoomLevels[ 1 ];
                mInterface.mSelectedPlanetId   = 7;
                mInterface.mSelectedBuildingId = 8;
                mPanel.layout( mCamera.mScreenWidth, mCamera.mScreenHeight, {}, false, ConstructionMenu::Buildings );
                mInput.mMousePosition   = { 640.0, 300.0 };
                mInput.mPointerInWindow = true;
            }

            InputResult process() const
            {
                return processInput( mCamera, mPanel, mInterface, 1, { 1, 2 }, mInput );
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
                    camera.keepInside( galaxy, 20.0, 150.0 );
                    const Vec2 start = camera.screenToWorld( { 0.0, 20.0 } );
                    const Vec2 end   = camera.screenToWorld( { camera.mScreenWidth * 1.0, camera.mScreenHeight - 150.0 } );
                    runner.check( start.mX >= -galaxy.mX - 1e-6 && end.mX <= galaxy.mX + 1e-6 && start.mY >= -galaxy.mY - 1e-6
                                  && end.mY <= galaxy.mY + 1e-6,
                                  "the view stays inside the galaxy" );
                    runner.checkNear( side < 0.0 ? start.mY : end.mY, side * galaxy.mY, "the whole galaxy can be reached" );
                }
            }
            camera.mCenter = galaxy;
            camera.keepInside( { 10.0, 10.0 }, 0.0, 0.0 );
            runner.checkNear( camera.mCenter.mX, 0.0, "a galaxy smaller than the view is centred" );
        }

        void testShipSize( TestRunner& runner )
        {
            Camera camera;
            Ship   ship;
            ship.mRadius      = shipDefinition( ShipType::Warship )->mRadius;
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

        void testScrapping( TestRunner& runner )
        {
            Scene scene;
            scene.mInterface.mMode             = InterfaceMode::Demolish;
            scene.mInterface.mScrappableShipId = 7;
            scene.mInput.mMouseButtonDown.push_back( { NeutralMouseButton::Left, 640.0F, 300.0F } );
            const InputResult result = scene.process();
            const ScrapShip*  scrap  = result.mGameCommands.size() == 1 ? std::get_if<ScrapShip>( &result.mGameCommands[ 0 ] ) : nullptr;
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
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, {}, false, ConstructionMenu::None, 1.6 );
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
            runner.checkNear( center ? center->mGalaxyShare.mX : 0.0, 0.75, "the camera goes to the clicked place (x)" );
            runner.checkNear( center ? center->mGalaxyShare.mY : 0.0, 0.5, "the camera goes to the clicked place (y)" );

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
            runner.checkNear( follow ? follow->mGalaxyShare.mX : -1.0, 0.0, "a drag stops at the galaxy's border (x)" );
            runner.checkNear( follow ? follow->mGalaxyShare.mY : -1.0, 0.25, "a drag follows the pointer (y)" );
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
        }

        void testResearchKey( TestRunner& runner )
        {
            Scene scene;
            scene.mInput.mKeyEvents.push_back( { NeutralKey::R, false } );
            const InputResult result = scene.process();
            runner.check( result.mViewCommands.size() == 1 && std::holds_alternative<ToggleResearchWindow>( result.mViewCommands[ 0 ] ),
                          "R toggles the research window" );
            scene.mInput.mKeyEvents[ 0 ].mRepeat = true;
            runner.check( scene.process().mViewCommands.empty(), "holding R does not make the window flicker" );
        }

        void testShipButtons( TestRunner& runner )
        {
            Scene scene;
            scene.mPanel.layout( scene.mCamera.mScreenWidth, scene.mCamera.mScreenHeight, {}, false, ConstructionMenu::Ships );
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
            runner.check( camera.showsGalaxy() && !camera.allowsBuildingPlacement(), "a match starts in the galaxy view" );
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
        testScrapping( runner );
        testEdgeScrolling( runner );
        testEscape( runner );
        testMinimap( runner );
        testSelectionBox( runner );
        testResearchKey( runner );
        testShipButtons( runner );
        testZoomLevels( runner );
    }

} // namespace gm::test
