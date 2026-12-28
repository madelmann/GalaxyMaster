// library includes
#include <variant>

// project includes
#include "TestRunner.hpp"
#include "input/Input.hpp"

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
                mCamera.mZoom                = kZoomLevel2;
                mInterface.mSelectedPlanetId = 7;
                mPanel.layout( mCamera.mScreenWidth, mCamera.mScreenHeight, nullptr, false, ConstructionMenu::Buildings );
                mInput.mMousePosition   = { 640.0, 300.0 };
                mInput.mPointerInWindow = true;
            }

            InputResult process() const
            {
                return processInput( mCamera, mPanel, mInterface, 1, { 1, 2 }, mInput );
            }
        };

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

            scene.mCamera.mZoom = kZoomLevel3;
            runner.check( scene.process().mGameCommands.empty(), "nothing is placed in the galaxy view" );

            scene.mCamera.mZoom                   = kZoomLevel2;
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

    } // namespace

    void testInput( TestRunner& runner )
    {
        testClicks( runner );
        testEdgeScrolling( runner );
        testEscape( runner );
    }

} // namespace gm::test
