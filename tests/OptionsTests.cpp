// library includes
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// project includes
#include "TestRunner.hpp"
#include "core/Settings.hpp"
#include "input/Input.hpp"
#include "ui/OptionsScreen.hpp"
#include "ui/StartScreen.hpp"
#include "ui/Text.hpp"

namespace gm::test
{
    namespace
    {

        constexpr int kSmallestWidth  = 800;
        constexpr int kSmallestHeight = 600;

        constexpr std::array<OptionsTab, 6> kAllTabs{ OptionsTab::Gameplay, OptionsTab::Audio,       OptionsTab::Video,
                                                      OptionsTab::Controls, OptionsTab::Multiplayer, OptionsTab::Debug };

        bool hasTab( const OptionsScreen& screen, OptionsTab tab )
        {
            return std::ranges::find( screen.tabs(), tab, &OptionsTabPlace::mTab ) != screen.tabs().end();
        }

        void testFunctionKeys( TestRunner& runner )
        {
            const KeyBindings usual;
            runner.check( usual.actionOf( NeutralKey::F5 ) == KeyAction::QuickSave
                          && usual.actionOf( NeutralKey::F9 ) == KeyAction::QuickLoad,
                          "F5 and F9 save and load quickly" );
            runner.check( !usual.actionOf( NeutralKey::F11 ), "F11 is free" );

            const BottomPanel panel;
            const Camera      camera;
            for( const auto& [ key, speed ] : { std::pair{ NeutralKey::F1, 1 }, { NeutralKey::F2, 4 }, { NeutralKey::F3, 8 } } )
            {
                InputState input;
                input.mKeyEvents.push_back( { key } );
                const std::vector<ViewCommand> commands = processInput( camera, panel, {}, usual, 1, input ).mViewCommands;
                const SetGameSpeed*            chosen   = commands.size() == 1 ? std::get_if<SetGameSpeed>( &commands[ 0 ] ) : nullptr;
                runner.check( chosen && chosen->mSpeed == speed, "F1 to F3 set the game speed" );
                runner.check( std::ranges::find( kGameSpeeds, speed ) != kGameSpeeds.end(), "the options know this speed" );
            }
            const auto listsSpeed = []( bool isDebugMode ) {
                Settings settings;
                settings.mIsDebugMode              = isDebugMode;
                const std::vector<OptionsRow> rows = optionsRows( OptionsTab::Controls, settings );
                return std::ranges::any_of( rows, []( const OptionsRow& row ) { return row.mKeyAction == KeyAction::GameSpeed1; } );
            };
            runner.check( listsSpeed( true ) && !listsSpeed( false ), "only debug mode lists the keys for the speed" );
        }

        void testFiles( TestRunner& runner )
        {
            const std::filesystem::path folder = std::filesystem::temp_directory_path() / "galaxy-master-options-test";
            const std::filesystem::path path   = folder / "settings.ini";
            std::filesystem::remove_all( folder );

            const Settings defaults;
            runner.check( loadSettings( defaults, path ) == defaults, "without a file the defaults apply" );
            Settings changed                = defaults;
            changed.mZoomMode               = ZoomMode::Stepped;
            changed.mZoomLevel2TilePixels   = 30;
            changed.mZoomLevel3PlanetPixels = 150;
            changed.mScrollsAtEdge          = !defaults.mScrollsAtEdge;
            changed.mScrollSpeed            = 50;
            changed.mAutosaveMinutes        = 0;
            changed.mPausesInBackground     = !defaults.mPausesInBackground;
            changed.mMasterVolume           = 0;
            changed.mMusicVolume            = 100;
            changed.mEffectsVolume          = 5;
            changed.mVoicesVolume           = 35;
            changed.mMutesInBackground      = !defaults.mMutesInBackground;
            changed.mFullscreen             = !defaults.mFullscreen;
            changed.mVerticalSync           = !defaults.mVerticalSync;
            changed.mInterfaceScale         = 2;
            changed.mShowsFrameRate         = !defaults.mShowsFrameRate;
            changed.mMatchOptions           = { .mHomeworldType   = PlanetType::Ice,
                                                .mOpponents       = 3,
                                                .mGalaxySize      = GalaxySize::Large,
                                                .mStartingCredits = StartingCredits::High,
                                                .mOpponentProfile = AIProfile::Defender,
                                                .mDifficulty      = Difficulty::Hard };
            changed.mDebugShortcuts         = { true, true, true, true };
            changed.mGameSpeed              = 4;
            const ConfigValues usual        = toConfig( defaults );
            for( const auto& [ name, value ] : toConfig( changed ) )
                runner.check( name.starts_with( "key_" ) || usual.at( name ) != value, "this test changes every setting: " + name );
            // Two actions that swap their keys, and one that takes another's.
            changed.mKeyBindings.bind( KeyAction::ToggleResearch, 0, NeutralKey::F );
            changed.mKeyBindings.bind( KeyAction::ToggleDiplomacy, 0, NeutralKey::R );
            changed.mKeyBindings.bind( KeyAction::ScrollUp, 1, NeutralKey::T );
            runner.check( saveSettings( changed, defaults, path ) && loadSettings( defaults, path ) == changed,
                          "changed settings are read as they were written" );
            Settings single     = defaults;
            single.mScrollSpeed = 75;
            runner.check( saveSettings( single, defaults, path ) && readConfig( path ).size() == 1, "only what differs is written" );
            saveSettings( changed, defaults, path );
            runner.check( !saveSettings( changed, defaults, {} ), "without a folder nothing is written" );

            std::ofstream( path ) << "debug_mode=yes\ndebug_free_orders=yes\nzoom_level3_planet_pixels=9999\n"
                                     "key_trade=Nonsense,\n";
            const Settings edited = loadSettings( defaults, path );
            runner.check( !edited.mIsDebugMode && !edited.activeShortcuts().mFreeOrders, "only config.ini can switch on debug mode" );
            Settings fast;
            fast.mGameSpeed = 4;
            runner.check( fast.activeGameSpeed() == 1, "the game speed needs debug mode, too" );
            runner.check( edited.mZoomLevel3PlanetPixels == static_cast<int>( kMaximumLevel3PlanetPixels ), "numbers stay in their range" );
            runner.check( edited.mKeyBindings == defaults.mKeyBindings, "an unknown key changes nothing" );

            std::ofstream( path ) << "debug_mode = yes\ndebug_free_orders=yes\n";
            runner.check( loadDefaultSettings( path ).activeShortcuts().mFreeOrders, "config.ini switches it on" );
            std::filesystem::remove_all( folder );
        }

        void testChangedKeys( TestRunner& runner )
        {
            BottomPanel    panel;
            Camera         camera;
            InterfaceState interface;
            panel.layout( camera.mScreenWidth, camera.mScreenHeight, {} );
            KeyBindings bindings;
            bindings.bind( KeyAction::ToggleResearch, 0, NeutralKey::G );
            bindings.bind( KeyAction::ScrollUp, 0, NeutralKey::R );
            const auto press = [ & ]( NeutralKey key ) {
                InputState input;
                input.mMousePosition = { 640.0, 300.0 };
                input.mKeyEvents.push_back( { key } );
                input.mKeysHeld[ static_cast<std::size_t>( key ) ] = true;
                return processInput( camera, panel, interface, bindings, 1, input ).mViewCommands;
            };
            const std::vector<ViewCommand> research = press( NeutralKey::G );
            runner.check( research.size() == 1 && std::holds_alternative<ToggleResearchWindow>( research[ 0 ] ),
                          "a key does what it was changed to" );
            const std::vector<ViewCommand> scroll = press( NeutralKey::R );
            runner.check( scroll.size() == 1 && std::holds_alternative<PanCamera>( scroll[ 0 ] ), "and nothing it did before" );
            runner.check( press( NeutralKey::W ).empty(), "a key without an action does nothing" );
        }

        void testKeyBindings( TestRunner& runner )
        {
            KeyBindings bindings;
            for( std::size_t i = 0; i < kKeyActionCount; ++i )
            {
                const KeyAction action = static_cast<KeyAction>( i );
                runner.check( bindings.actionOf( bindings.key( action, 0 ) ) == action, "every action has a key of its own" );
            }
            runner.check( bindings.bind( KeyAction::ToggleTrade, 1, NeutralKey::F ) == KeyAction::ToggleDiplomacy,
                          "taking a key tells who had it" );
            runner.check( bindings.actionOf( NeutralKey::F ) == KeyAction::ToggleTrade
                          && bindings.key( KeyAction::ToggleDiplomacy, 0 ) == NeutralKey::None,
                          "a key has only one action" );
            runner.check( !bindings.bind( KeyAction::ToggleTrade, 0, NeutralKey::F )
                          && bindings.key( KeyAction::ToggleTrade, 1 ) == NeutralKey::None,
                          "a key moves within its action" );
            runner.check( !canBind( NeutralKey::Escape ) && !canBind( NeutralKey::Digit5 ) && canBind( NeutralKey::G )
                          && canBind( NeutralKey::F11 ),
                          "some keys always keep their meaning" );
            for( std::size_t i = 1; i < kNeutralKeyCount; ++i )
            {
                const NeutralKey key = static_cast<NeutralKey>( i );
                runner.check( !keyName( key ).empty() && keyFromName( keyName( key ) ) == key, "every key has a name of its own" );
            }
            InputState input;
            input.mKeysHeld[ static_cast<std::size_t>( NeutralKey::Up ) ] = true;
            runner.check( KeyBindings{}.isHeld( KeyAction::ScrollUp, input ) && !KeyBindings{}.isHeld( KeyAction::ScrollDown, input ),
                          "the second key works like the first" );
        }

        void testLayout( TestRunner& runner )
        {
            const Settings settings;
            for( const OptionsTab tab : kAllTabs )
            {
                const std::vector<OptionsRow> rows = optionsRows( tab, settings );
                OptionsScreen                 screen;
                std::size_t                   seen = 0; // Rows that were shown so far, in order.
                for( std::size_t first = 0; first <= rows.size(); ++first )
                {
                    screen.layout( kSmallestWidth, kSmallestHeight, true, rows, first );
                    for( const OptionsRowPlace& place : screen.rows() )
                    {
                        seen += place.mRow == seen ? 1 : 0;
                        runner.check( place.mRect.mY + place.mRect.mHeight <= screen.footerTop(), "rows end above the buttons" );
                    }
                }
                runner.check( seen == rows.size(), "scrolling reaches every row" );
                const UiRect& window = screen.windowRect();
                runner.check( window.mX >= 0.0F && window.mY >= 0.0F && window.mX + window.mWidth <= kSmallestWidth
                              && window.mY + window.mHeight <= kSmallestHeight,
                              "the options fit into the smallest window" );
                runner.check( screen.tabs().back().mRect.mX + screen.tabs().back().mRect.mWidth <= window.mX + window.mWidth,
                              "all tabs fit beside each other" );
                for( const OptionsButton& button : screen.buttons() )
                {
                    if( button.mAction != OptionsAction::Step && button.mAction != OptionsAction::MoveSlider
                        && button.mAction != OptionsAction::ChangeKey )
                        continue;
                    runner.check( !rows[ button.mRow ].mIsPlaceholder, "placeholders cannot be clicked" );
                }
                const auto defaults = std::ranges::find( screen.buttons(), OptionsAction::Defaults, &OptionsButton::mAction );
                for( const OptionsRow& row : rows )
                    runner.check( window.mX + 20.0F + static_cast<float>( row.mDescription.size() ) * kDetailColumnWidth
                                  < defaults->mRect.mX,
                                  "descriptions end before the buttons" );
            }
        }

        void testSettings( TestRunner& runner )
        {
            const Settings defaults;
            for( const OptionsTab tab : kAllTabs )
            {
                Settings                      settings = defaults;
                const std::vector<OptionsRow> rows     = optionsRows( tab, settings );
                for( const OptionsRow& row : rows )
                {
                    if( !row.mSetting )
                        continue;
                    const Settings before = settings;
                    if( row.mKind == OptionsRowKind::Slider )
                        setSliderShare( settings, *row.mSetting, 1.0F );
                    else
                        stepSetting( settings, *row.mSetting, 1 );
                    runner.check( !( settings == before ), "every row changes its setting" );
                }
                if( tab == OptionsTab::Controls )
                    settings.mKeyBindings.bind( KeyAction::QuickSave, 0, NeutralKey::K );
                resetTab( settings, defaults, tab );
                runner.check( settings == defaults, "the defaults of a tab restore all of its settings" );
            }
            for( const float share : { 0.0F, 0.5F, 1.0F } )
            {
                Settings settings;
                setSliderShare( settings, Setting::GalaxyZoom, share );
                for( const OptionsRow& row : optionsRows( OptionsTab::Gameplay, settings ) )
                {
                    if( row.mSetting == Setting::GalaxyZoom )
                        runner.checkNear( row.mShare, share, "a slider stays where it was put" );
                }
            }
        }

        void testTabs( TestRunner& runner )
        {
            OptionsScreen screen;
            screen.layout( kSmallestWidth, kSmallestHeight, false, {}, 0 );
            runner.check( !hasTab( screen, OptionsTab::Debug ), "without debug mode there is no tab for it" );
            runner.check( hasTab( screen, OptionsTab::Multiplayer )
                          && std::ranges::none_of( screen.buttons(),
                                                   []( const OptionsButton& button ) { return button.mTab == OptionsTab::Multiplayer; } ),
                          "multiplayer is shown, but cannot be opened yet" );
            screen.layout( kSmallestWidth, kSmallestHeight, true, {}, 0 );
            runner.check( hasTab( screen, OptionsTab::Debug ), "debug mode has a tab" );

            StartScreen start;
            start.layout( 1280, 800, false );
            runner.check( start.windowRect() == StartScreen::windowRectAt( 1280, 800 ), "the other menus know where the start screen is" );
            for( const bool isRunning : { false, true } )
            {
                start.layout( kSmallestWidth, kSmallestHeight, isRunning );
                for( const StartAction action : { StartAction::Options, StartAction::Multiplayer } )
                {
                    const auto it = std::ranges::find( start.buttons(), action, &StartButton::mAction );
                    runner.check( it != start.buttons().end()
                                  && start.hitTest( it->mRect.mX + 1.0F, it->mRect.mY + 1.0F ).has_value() != isLocked( action ),
                                  "the start screen opens the options, but not multiplayer" );
                }
            }
        }

    } // namespace

    void testOptions( TestRunner& runner )
    {
        testFiles( runner );
        testFunctionKeys( runner );
        testChangedKeys( runner );
        testKeyBindings( runner );
        testLayout( runner );
        testSettings( runner );
        testTabs( runner );
    }

} // namespace gm::test
