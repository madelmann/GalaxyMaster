// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "ui/OptionsScreen.hpp"

namespace gm
{
    namespace
    {

        constexpr float kWindowWidth   = 740.0F;
        constexpr float kWindowHeight  = 588.0F;
        constexpr float kPadding       = 20.0F;
        constexpr float kTabTop        = 46.0F; // Below the heading.
        constexpr float kTabHeight     = 34.0F;
        constexpr float kTabGap        = 4.0F;
        constexpr float kRowsGap       = 8.0F; // To the tabs and to the footer.
        constexpr float kRowHeight     = 32.0F;
        constexpr float kHeadingHeight = 24.0F;
        constexpr float kFooterHeight  = 58.0F;
        constexpr float kButtonWidth   = 110.0F;
        constexpr float kButtonHeight  = 34.0F;
        constexpr float kButtonGap     = 10.0F;
        constexpr float kScrollWidth   = 6.0F;

        // Controls, measured from the right end of a row.
        constexpr float kControlRight = 10.0F;
        constexpr float kChoiceWidth  = 210.0F;
        constexpr float kArrowWidth   = 24.0F;
        constexpr float kSliderWidth  = 190.0F;
        constexpr float kSliderMargin = 6.0F;  // Makes the thin line easier to hit.
        constexpr float kValueWidth   = 56.0F; // Beside the slider.
        constexpr float kSwitchWidth  = 42.0F;
        constexpr float kSwitchHeight = 20.0F;
        constexpr float kKeyWidth     = 92.0F;
        constexpr float kKeyHeight    = 24.0F;
        constexpr float kKeyGap       = 10.0F;

        struct TabDefinition
        {
            OptionsTab mTab;
            float      mWidth;
        };

        constexpr std::array<TabDefinition, 6> kTabs{ {
        { OptionsTab::Gameplay, 116.0F },
        { OptionsTab::Audio, 90.0F },
        { OptionsTab::Video, 90.0F },
        { OptionsTab::Controls, 110.0F },
        { OptionsTab::Multiplayer, 170.0F }, // With its mark.
        { OptionsTab::Debug, 94.0F },
        } };

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.mX && x < rect.mX + rect.mWidth && y >= rect.mY && y < rect.mY + rect.mHeight;
        }

        OptionsRow choice( const std::string& name, const std::string& value, Setting setting, const std::string& description )
        {
            return { .mKind = OptionsRowKind::Choice, .mName = name, .mDescription = description, .mValue = value, .mSetting = setting };
        }

        OptionsRow fixedKeys( const std::string& name, const std::string& first, const std::string& second )
        {
            return { .mKind = OptionsRowKind::Keys, .mName = name, .mDescription = "This cannot be changed.", .mKeys = { first, second } };
        }

        OptionsRow heading( const std::string& name )
        {
            return { .mName = name };
        }

        OptionsRow keys( const Settings& settings, KeyAction action )
        {
            OptionsRow row{ .mKind        = OptionsRowKind::Keys,
                            .mName        = keyActionName( action ),
                            .mDescription = "Click a key to change it. A right click removes it.",
                            .mKeyAction   = action };
            for( std::size_t slot = 0; slot < row.mKeys.size(); ++slot )
                row.mKeys[ slot ] = std::string( keyName( settings.mKeyBindings.key( action, slot ) ) );
            return row;
        }

        OptionsRow onOff( const std::string& name, bool isOn, Setting setting, const std::string& description )
        {
            return { .mKind = OptionsRowKind::Switch, .mName = name, .mDescription = description, .mIsOn = isOn, .mSetting = setting };
        }

        // For what the game cannot do yet. The values only show what is planned.
        OptionsRow plannedChoice( const std::string& name, const std::string& value )
        {
            return { .mKind = OptionsRowKind::Choice, .mName = name, .mValue = value, .mIsPlaceholder = true };
        }

        OptionsRow plannedSlider( const std::string& name, int percent )
        {
            return { .mKind          = OptionsRowKind::Slider,
                     .mName          = name,
                     .mValue         = std::to_string( percent ) + "%",
                     .mShare         = static_cast<float>( percent ) / 100.0F,
                     .mIsPlaceholder = true };
        }

        OptionsRow plannedSwitch( const std::string& name, bool isOn )
        {
            return { .mKind = OptionsRowKind::Switch, .mName = name, .mIsOn = isOn, .mIsPlaceholder = true };
        }

        OptionsRow slider( const std::string& name, int value, const std::string& unit, double minimum, double maximum, Setting setting,
                           const std::string& description )
        {
            return { .mKind        = OptionsRowKind::Slider,
                     .mName        = name,
                     .mDescription = description,
                     .mValue       = std::to_string( value ) + unit,
                     .mShare       = static_cast<float>( ( value - minimum ) / ( maximum - minimum ) ),
                     .mSetting     = setting };
        }

        float rowHeight( const OptionsRow& row )
        {
            return row.mKind == OptionsRowKind::Heading ? kHeadingHeight : kRowHeight;
        }

        float middleOf( const UiRect& row, float height )
        {
            return std::round( row.mY + ( row.mHeight - height ) * 0.5F );
        }

    } // namespace

    bool isLocked( OptionsTab tab )
    {
        return tab == OptionsTab::Multiplayer;
    }

    std::string keyActionName( KeyAction action )
    {
        switch( action )
        {
            case KeyAction::ScrollUp: return "Move up";
            case KeyAction::ScrollLeft: return "Move left";
            case KeyAction::ScrollDown: return "Move down";
            case KeyAction::ScrollRight: return "Move right";
            case KeyAction::ResetCamera: return "Return to the start";
            case KeyAction::ToggleResearch: return "Research";
            case KeyAction::ToggleDiplomacy: return "Diplomacy";
            case KeyAction::ToggleTrade: return "Trade";
            case KeyAction::PreviousPlanet: return "Previous planet";
            case KeyAction::NextPlanet: return "Next planet";
            case KeyAction::QuickSave: return "Quicksave";
            case KeyAction::QuickLoad: return "Load the quicksave";
            case KeyAction::GameSpeed1: return "Game speed 1x";
            case KeyAction::GameSpeed4: return "Game speed 4x";
            case KeyAction::GameSpeed8: return "Game speed 8x";
        }
        return {};
    }

    UiRect OptionsScreen::arrowRect( const UiRect& row, int direction )
    {
        const float right = row.mX + row.mWidth - kControlRight;
        return { direction < 0 ? right - kChoiceWidth : right - kArrowWidth, row.mY, kArrowWidth, row.mHeight };
    }

    std::optional<OptionsButton> OptionsScreen::hitTest( float screenX, float screenY ) const
    {
        for( const OptionsButton& button : mButtons )
        {
            if( contains( button.mRect, screenX, screenY ) )
                return button;
        }
        return std::nullopt;
    }

    UiRect OptionsScreen::keyRect( const UiRect& row, std::size_t slot )
    {
        const float fromRight = static_cast<float>( kKeysPerAction - slot ) * ( kKeyWidth + kKeyGap ) - kKeyGap;
        return { row.mX + row.mWidth - kControlRight - fromRight, middleOf( row, kKeyHeight ), kKeyWidth, kKeyHeight };
    }

    void OptionsScreen::layout( int screenWidth, int screenHeight, bool isDebugMode, const std::vector<OptionsRow>& rows,
                                std::size_t firstRow )
    {
        const float width  = static_cast<float>( screenWidth );
        const float height = static_cast<float>( screenHeight );
        mWindowRect        = { std::round( ( width - kWindowWidth ) * 0.5F ), std::round( std::max( height - kWindowHeight, 0.0F ) * 0.5F ),
                               kWindowWidth, kWindowHeight };
        mFooterTop         = mWindowRect.mY + kWindowHeight - kFooterHeight;
        const float left   = mWindowRect.mX + kPadding;
        const float right  = mWindowRect.mX + kWindowWidth - kPadding;

        mButtons.clear();
        mTabs.clear();
        float x = left;
        for( const TabDefinition& tab : kTabs )
        {
            if( tab.mTab == OptionsTab::Debug && !isDebugMode )
                continue;
            const UiRect rect{ x, mWindowRect.mY + kTabTop, tab.mWidth, kTabHeight };
            mTabs.push_back( { tab.mTab, rect } );
            if( !isLocked( tab.mTab ) )
                mButtons.push_back( { OptionsAction::ShowTab, rect, tab.mTab } );
            x += tab.mWidth + kTabGap;
        }

        const float buttonY = mFooterTop + ( kFooterHeight - kButtonHeight ) * 0.5F;
        mButtons.push_back( { OptionsAction::Okay, { right - kButtonWidth, buttonY, kButtonWidth, kButtonHeight } } );
        mButtons.push_back(
        { OptionsAction::Defaults, { right - 2.0F * kButtonWidth - kButtonGap, buttonY, kButtonWidth, kButtonHeight } } );

        // Only whole rows are shown. Count from the end how many fit there.
        const float top   = mWindowRect.mY + kTabTop + kTabHeight + kRowsGap;
        const float room  = mFooterTop - kRowsGap - top;
        float       used  = 0.0F;
        std::size_t first = rows.size();
        while( first > 0 && used + rowHeight( rows[ first - 1 ] ) <= room )
            used += rowHeight( rows[ --first ] );
        mLastFirstRow = first;
        mFirstRow     = std::min( firstRow, mLastFirstRow );

        mRows.clear();
        float y = top;
        for( std::size_t i = mFirstRow; i < rows.size() && y + rowHeight( rows[ i ] ) <= top + room; ++i )
        {
            const OptionsRow& row = rows[ i ];
            const UiRect      rect{ left, y, right - left, rowHeight( row ) };
            mRows.push_back( { i, rect } );
            y += rect.mHeight;
            if( row.mKeyAction )
            {
                for( std::size_t slot = 0; slot < kKeysPerAction; ++slot )
                    mButtons.push_back( { .mAction = OptionsAction::ChangeKey, .mRect = keyRect( rect, slot ), .mRow = i, .mSlot = slot } );
            }
            if( !row.mSetting )
                continue;
            if( row.mKind == OptionsRowKind::Choice )
            {
                for( const int direction : { -1, 1 } )
                    mButtons.push_back(
                    { .mAction = OptionsAction::Step, .mRect = arrowRect( rect, direction ), .mRow = i, .mDirection = direction } );
            }
            else if( row.mKind == OptionsRowKind::Switch )
            {
                mButtons.push_back( { .mAction = OptionsAction::Step, .mRect = switchRect( rect ), .mRow = i } );
            }
            else if( row.mKind == OptionsRowKind::Slider )
            {
                const UiRect line = sliderRect( rect );
                mButtons.push_back( { .mAction = OptionsAction::MoveSlider,
                                      .mRect   = { line.mX - kSliderMargin, rect.mY, line.mWidth + 2.0F * kSliderMargin, rect.mHeight },
                                      .mRow    = i } );
            }
        }

        mScrollRect       = {};
        mScrollHandleRect = {};
        if( mLastFirstRow == 0 )
            return;
        mScrollRect              = { right + ( kPadding - kScrollWidth ) * 0.5F, top, kScrollWidth, room };
        const float handleHeight = std::round( room * static_cast<float>( mRows.size() ) / static_cast<float>( rows.size() ) );
        const float share        = static_cast<float>( mFirstRow ) / static_cast<float>( mLastFirstRow );
        mScrollHandleRect        = { mScrollRect.mX, std::round( top + ( room - handleHeight ) * share ), kScrollWidth, handleHeight };
        mButtons.push_back( { OptionsAction::Scroll, { right, top, kPadding, room } } );
    }

    std::optional<std::size_t> OptionsScreen::rowAt( float screenX, float screenY ) const
    {
        for( const OptionsRowPlace& row : mRows )
        {
            if( contains( row.mRect, screenX, screenY ) )
                return row.mRow;
        }
        return std::nullopt;
    }

    std::size_t OptionsScreen::scrolledRow( float screenY ) const
    {
        // The pointer holds the handle in its middle.
        const float length = mScrollRect.mHeight - mScrollHandleRect.mHeight;
        if( length <= 0.0F )
            return 0;
        const float share = std::clamp( ( screenY - mScrollRect.mY - mScrollHandleRect.mHeight * 0.5F ) / length, 0.0F, 1.0F );
        return static_cast<std::size_t>( std::lround( share * static_cast<float>( mLastFirstRow ) ) );
    }

    UiRect OptionsScreen::sliderRect( const UiRect& row )
    {
        constexpr float kHeight = 6.0F;
        return { row.mX + row.mWidth - kControlRight - kValueWidth - kSliderWidth, middleOf( row, kHeight ), kSliderWidth, kHeight };
    }

    float OptionsScreen::sliderShare( const OptionsButton& button, float screenX )
    {
        return std::clamp( ( screenX - button.mRect.mX - kSliderMargin ) / kSliderWidth, 0.0F, 1.0F );
    }

    UiRect OptionsScreen::switchRect( const UiRect& row )
    {
        return { row.mX + row.mWidth - kControlRight - kSwitchWidth, middleOf( row, kSwitchHeight ), kSwitchWidth, kSwitchHeight };
    }

    std::vector<OptionsRow> optionsRows( OptionsTab tab, const Settings& settings )
    {
        const DebugShortcuts& shortcuts = settings.mDebugShortcuts;
        switch( tab )
        {
            case OptionsTab::Gameplay:
                return {
                    heading( "Camera" ),
                    choice( "Zoom mode", settings.mZoomMode == ZoomMode::Stepped ? "Stepped" : "Continuous", Setting::ZoomMode,
                            "Stepped: one level at a time. Continuous: around the cursor." ),
                    slider( "Planet view", settings.mZoomLevel2TilePixels, " px", kMinimumLevel2TilePixels, kMaximumLevel2TilePixels,
                            Setting::PlanetZoom, "Size of a tile at the middle zoom level." ),
                    slider( "Galaxy view", settings.mZoomLevel3PlanetPixels, " px", kMinimumLevel3PlanetPixels, kMaximumLevel3PlanetPixels,
                            Setting::GalaxyZoom, "Size of the homeworld at the farthest zoom level." ),
                    onOff( "Scroll at the window edge", settings.mScrollsAtEdge, Setting::EdgeScroll,
                           "The pointer moves the map when it touches an edge." ),
                    slider( "Scroll speed", settings.mScrollSpeed, "%", kMinimumScrollSpeed, kMaximumScrollSpeed, Setting::ScrollSpeed,
                            "For the keys and for the window edge." ),
                    heading( "Match" ),
                    choice( "Autosave",
                            settings.mAutosaveMinutes == 0 ? "Off" : "Every " + std::to_string( settings.mAutosaveMinutes ) + " min",
                            Setting::Autosave, "The game still saves when you quit." ),
                    onOff( "Pause when the window loses focus", settings.mPausesInBackground, Setting::PauseInBackground,
                           "The match waits until you come back." ),
                    plannedSwitch( "Show tooltips", true ),
                    heading( "Language" ),
                    plannedChoice( "Language", "English" ),
                };
            case OptionsTab::Audio:
                return {
                    heading( "Volume" ),
                    slider( "Master", settings.mMasterVolume, "%", 0.0, 100.0, Setting::MasterVolume, "Everything you hear." ),
                    slider( "Music", settings.mMusicVolume, "%", 0.0, 100.0, Setting::MusicVolume, "It follows what happens in the match." ),
                    slider( "Effects", settings.mEffectsVolume, "%", 0.0, 100.0, Setting::EffectsVolume, "Weapons and explosions." ),
                    slider( "Ship voices", settings.mVoicesVolume, "%", 0.0, 100.0, Setting::VoicesVolume, "Ships answer your orders." ),
                    plannedSlider( "Interface", 70 ),
                    plannedSlider( "Messages and alarms", 90 ),
                    heading( "Output" ),
                    plannedChoice( "Device", "System default" ),
                    onOff( "Mute in the background", settings.mMutesInBackground, Setting::MuteInBackground,
                           "Silent while another window is active." ),
                };
            case OptionsTab::Video:
                return {
                    heading( "Display" ),
                    choice( "Mode", settings.mFullscreen ? "Fullscreen" : "Window", Setting::Fullscreen,
                            "Alt+Enter also switches between them." ),
                    plannedChoice( "Resolution", "Automatic" ),
                    plannedChoice( "Monitor", "1" ),
                    onOff( "Vertical sync", settings.mVerticalSync, Setting::VerticalSync,
                           "Prevents torn pictures and limits the frame rate." ),
                    plannedChoice( "Frame limit", "Off" ),
                    heading( "Interface" ),
                    choice( "Interface size",
                            settings.mInterfaceScale == 0 ? "Automatic" : std::to_string( settings.mInterfaceScale * 100 ) + "%",
                            Setting::InterfaceScale, "Enlarges the map, too. Only as far as the window has room." ),
                    onOff( "Show frames per second", settings.mShowsFrameRate, Setting::FrameRate, "Below the top bar during a match." ),
                    heading( "Picture" ),
                    plannedSlider( "Brightness", 50 ),
                    plannedChoice( "Colour-blind mode", "Off" ),
                };
            case OptionsTab::Controls: {
                std::vector<OptionsRow> rows{
                    heading( "Camera" ),
                    keys( settings, KeyAction::ScrollUp ),
                    keys( settings, KeyAction::ScrollLeft ),
                    keys( settings, KeyAction::ScrollDown ),
                    keys( settings, KeyAction::ScrollRight ),
                    keys( settings, KeyAction::ResetCamera ),
                    heading( "Windows" ),
                    keys( settings, KeyAction::ToggleResearch ),
                    keys( settings, KeyAction::ToggleDiplomacy ),
                    keys( settings, KeyAction::ToggleTrade ),
                    fixedKeys( "Cancel or menu", "Escape", "" ),
                    fixedKeys( "Fullscreen", "Alt+Enter", "" ),
                    heading( "Match" ),
                    keys( settings, KeyAction::PreviousPlanet ),
                    keys( settings, KeyAction::NextPlanet ),
                    fixedKeys( "Select a group", "0 - 9", "" ),
                    fixedKeys( "Store a group", "Ctrl + 0 - 9", "" ),
                    keys( settings, KeyAction::QuickSave ),
                    keys( settings, KeyAction::QuickLoad ),
                };
                if( settings.mIsDebugMode )
                {
                    rows.insert( rows.end(), { heading( "Debug" ), keys( settings, KeyAction::GameSpeed1 ),
                                               keys( settings, KeyAction::GameSpeed4 ), keys( settings, KeyAction::GameSpeed8 ) } );
                }
                return rows;
            }
            case OptionsTab::Multiplayer: return {};
            case OptionsTab::Debug:
                return {
                    heading( "Shortcuts for testing" ),
                    onOff( "Instant buildings", shortcuts.mInstantBuildings, Setting::InstantBuildings,
                           "Your buildings are completed immediately." ),
                    onOff( "Instant ships", shortcuts.mInstantShips, Setting::InstantShips, "Your ships are completed immediately." ),
                    onOff( "Instant research", shortcuts.mInstantResearch, Setting::InstantResearch,
                           "Your research is completed as soon as it is chosen." ),
                    onOff( "Free orders", shortcuts.mFreeOrders, Setting::FreeOrders, "Your orders cost no credits. Their upkeep stays." ),
                    heading( "Match" ),
                    plannedSwitch( "Reveal the whole map", false ),
                    plannedSwitch( "Show what opponents are planning", false ),
                    choice( "Game speed", std::to_string( settings.mGameSpeed ) + "x", Setting::GameSpeed,
                            "For you and the computer players." ),
                };
        }
        return {};
    }

    std::string optionsTabName( OptionsTab tab )
    {
        switch( tab )
        {
            case OptionsTab::Gameplay: return "Gameplay";
            case OptionsTab::Audio: return "Audio";
            case OptionsTab::Video: return "Video";
            case OptionsTab::Controls: return "Controls";
            case OptionsTab::Multiplayer: return "Multiplayer";
            case OptionsTab::Debug: return "Debug";
        }
        return {};
    }

    void resetTab( Settings& settings, const Settings& defaults, OptionsTab tab )
    {
        switch( tab )
        {
            case OptionsTab::Gameplay:
                settings.mZoomMode               = defaults.mZoomMode;
                settings.mZoomLevel2TilePixels   = defaults.mZoomLevel2TilePixels;
                settings.mZoomLevel3PlanetPixels = defaults.mZoomLevel3PlanetPixels;
                settings.mScrollsAtEdge          = defaults.mScrollsAtEdge;
                settings.mScrollSpeed            = defaults.mScrollSpeed;
                settings.mAutosaveMinutes        = defaults.mAutosaveMinutes;
                settings.mPausesInBackground     = defaults.mPausesInBackground;
                break;
            case OptionsTab::Video:
                settings.mFullscreen     = defaults.mFullscreen;
                settings.mVerticalSync   = defaults.mVerticalSync;
                settings.mInterfaceScale = defaults.mInterfaceScale;
                settings.mShowsFrameRate = defaults.mShowsFrameRate;
                break;
            case OptionsTab::Controls: settings.mKeyBindings = defaults.mKeyBindings; break;
            case OptionsTab::Debug:
                settings.mDebugShortcuts = defaults.mDebugShortcuts;
                settings.mGameSpeed      = defaults.mGameSpeed;
                break;
            case OptionsTab::Audio:
                settings.mMasterVolume      = defaults.mMasterVolume;
                settings.mMusicVolume       = defaults.mMusicVolume;
                settings.mEffectsVolume     = defaults.mEffectsVolume;
                settings.mVoicesVolume      = defaults.mVoicesVolume;
                settings.mMutesInBackground = defaults.mMutesInBackground;
                break;
            case OptionsTab::Multiplayer: break;
        }
    }

    void setSliderShare( Settings& settings, Setting setting, float share )
    {
        const auto at = [ share ]( double minimum, double maximum ) {
            return static_cast<int>( std::lround( minimum + std::clamp( static_cast<double>( share ), 0.0, 1.0 ) * ( maximum - minimum ) ) );
        };
        if( setting == Setting::PlanetZoom )
            settings.mZoomLevel2TilePixels = at( kMinimumLevel2TilePixels, kMaximumLevel2TilePixels );
        else if( setting == Setting::GalaxyZoom )
            settings.mZoomLevel3PlanetPixels = at( kMinimumLevel3PlanetPixels, kMaximumLevel3PlanetPixels );
        else if( setting == Setting::ScrollSpeed )
            settings.mScrollSpeed = at( kMinimumScrollSpeed, kMaximumScrollSpeed );
        else if( setting == Setting::MasterVolume )
            settings.mMasterVolume = at( 0.0, 100.0 );
        else if( setting == Setting::MusicVolume )
            settings.mMusicVolume = at( 0.0, 100.0 );
        else if( setting == Setting::EffectsVolume )
            settings.mEffectsVolume = at( 0.0, 100.0 );
        else if( setting == Setting::VoicesVolume )
            settings.mVoicesVolume = at( 0.0, 100.0 );
    }

    void stepSetting( Settings& settings, Setting setting, int direction )
    {
        const auto flip = []( bool& isOn ) { isOn = !isOn; };
        const auto step = [ direction ]( int& value, const auto& choices ) {
            const int count = static_cast<int>( choices.size() );
            const int index = static_cast<int>( std::find( choices.begin(), choices.end(), value ) - choices.begin() );
            value           = choices[ static_cast<std::size_t>( ( index + direction + count ) % count ) ];
        };
        switch( setting )
        {
            case Setting::ZoomMode:
                settings.mZoomMode = settings.mZoomMode == ZoomMode::Stepped ? ZoomMode::Continuous : ZoomMode::Stepped;
                break;
            case Setting::EdgeScroll: flip( settings.mScrollsAtEdge ); break;
            case Setting::Autosave: step( settings.mAutosaveMinutes, kAutosaveMinutes ); break;
            case Setting::PauseInBackground: flip( settings.mPausesInBackground ); break;
            case Setting::MuteInBackground: flip( settings.mMutesInBackground ); break;
            case Setting::Fullscreen: flip( settings.mFullscreen ); break;
            case Setting::VerticalSync: flip( settings.mVerticalSync ); break;
            case Setting::InterfaceScale: step( settings.mInterfaceScale, kInterfaceScales ); break;
            case Setting::FrameRate: flip( settings.mShowsFrameRate ); break;
            case Setting::InstantBuildings: flip( settings.mDebugShortcuts.mInstantBuildings ); break;
            case Setting::InstantShips: flip( settings.mDebugShortcuts.mInstantShips ); break;
            case Setting::InstantResearch: flip( settings.mDebugShortcuts.mInstantResearch ); break;
            case Setting::FreeOrders: flip( settings.mDebugShortcuts.mFreeOrders ); break;
            case Setting::GameSpeed: step( settings.mGameSpeed, kGameSpeeds ); break;
            case Setting::PlanetZoom:
            case Setting::GalaxyZoom:
            case Setting::ScrollSpeed:
            case Setting::MasterVolume:
            case Setting::MusicVolume:
            case Setting::EffectsVolume:
            case Setting::VoicesVolume: break;
        }
    }

} // namespace gm
