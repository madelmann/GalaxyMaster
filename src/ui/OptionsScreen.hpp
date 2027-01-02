#pragma once

// library includes
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/Settings.hpp"
#include "input/KeyBindings.hpp"
#include "ui/BottomPanel.hpp"

namespace gm
{

    enum class OptionsTab
    {
        Gameplay,
        Audio,
        Video,
        Controls,
        Multiplayer, // Cannot be opened yet.
        Debug,       // Only in debug mode.
    };

    // The settings that already do something, apart from the keys.
    enum class Setting
    {
        ZoomMode,
        PlanetZoom,
        GalaxyZoom,
        EdgeScroll,
        ScrollSpeed,
        Autosave,
        PauseInBackground,
        MasterVolume,
        MusicVolume,
        EffectsVolume,
        VoicesVolume,
        MuteInBackground,
        Fullscreen,
        VerticalSync,
        InterfaceScale,
        FrameRate,
        InstantBuildings,
        InstantShips,
        InstantResearch,
        FreeOrders,
        GameSpeed,
    };

    enum class OptionsRowKind
    {
        Heading,
        Choice, // A value between two arrows.
        Slider,
        Switch,
        Keys,
    };

    struct OptionsRow
    {
        OptionsRowKind                          mKind{ OptionsRowKind::Heading };
        std::string                             mName;
        std::string                             mDescription{};
        std::string                             mValue{};
        float                                   mShare{ 0.0F }; // Position of the slider from 0 to 1.
        bool                                    mIsOn{ false };
        std::array<std::string, kKeysPerAction> mKeys{};
        std::optional<KeyAction>                mKeyAction{}; // None for keys that cannot be changed.
        std::optional<Setting>                  mSetting{};
        bool                                    mIsPlaceholder{ false }; // For something the game does not have yet.
    };

    enum class OptionsAction
    {
        ShowTab,
        Step,       // To the next or the previous value of a choice or a switch.
        MoveSlider, // While the button is held.
        ChangeKey,
        Scroll, // While the button is held.
        Defaults,
        Okay, // Only leaves; every change has been saved already.
    };

    struct OptionsButton
    {
        OptionsAction mAction;
        UiRect        mRect;
        OptionsTab    mTab{ OptionsTab::Gameplay }; // For ShowTab.
        std::size_t   mRow{ 0 };                    // Index of the row that it changes.
        int           mDirection{ 1 };              // For Step: -1 or 1.
        std::size_t   mSlot{ 0 };                   // For ChangeKey.

        bool operator==( const OptionsButton& ) const = default;
    };

    struct OptionsTabPlace
    {
        OptionsTab mTab;
        UiRect     mRect;
    };

    struct OptionsRowPlace
    {
        std::size_t mRow{ 0 };
        UiRect      mRect;
    };

    // The key that is being chosen.
    struct KeyChoice
    {
        KeyAction   mAction;
        std::size_t mSlot{ 0 };

        bool operator==( const KeyChoice& ) const = default;
    };

    struct OptionsScreenState
    {
        OptionsTab                   mTab{ OptionsTab::Gameplay };
        std::size_t                  mFirstRow{ 0 }; // Scrolled to this one.
        std::optional<OptionsButton> mHoveredButton;
        std::optional<std::size_t>   mHoveredRow;
        std::optional<KeyChoice>     mKeyChoice;
        std::string                  mMessage; // About the last key; empty if there is nothing to say.
    };

    bool                    isLocked( OptionsTab tab );
    std::string             keyActionName( KeyAction action );
    std::vector<OptionsRow> optionsRows( OptionsTab tab, const Settings& settings );
    std::string             optionsTabName( OptionsTab tab );
    // Takes over the defaults for everything on this tab.
    void resetTab( Settings& settings, const Settings& defaults, OptionsTab tab );
    void setSliderShare( Settings& settings, Setting setting, float share );
    // To the next or the previous value, going around at the end. Does nothing for sliders.
    void stepSetting( Settings& settings, Setting setting, int direction );

    // Geometry and hit-testing of the options screen.
    class OptionsScreen
    {
     public:
        // --- Geometry ---
        const std::vector<OptionsButton>& buttons() const
        {
            return mButtons;
        }
        // The first row that is shown, so that the page does not end before its last row.
        std::size_t firstRow() const
        {
            return mFirstRow;
        }
        // The line above the buttons at the bottom.
        float footerTop() const
        {
            return mFooterTop;
        }
        void layout( int screenWidth, int screenHeight, bool isDebugMode, const std::vector<OptionsRow>& rows, std::size_t firstRow );
        // The rows that fit into the window.
        const std::vector<OptionsRowPlace>& rows() const
        {
            return mRows;
        }
        // The moving part of the scroll bar and its whole length; empty if all rows fit.
        const UiRect& scrollHandleRect() const
        {
            return mScrollHandleRect;
        }
        const UiRect& scrollRect() const
        {
            return mScrollRect;
        }
        const std::vector<OptionsTabPlace>& tabs() const
        {
            return mTabs;
        }
        const UiRect& windowRect() const
        {
            return mWindowRect;
        }

        // --- Controls of a row ---
        static UiRect arrowRect( const UiRect& row, int direction );
        static UiRect keyRect( const UiRect& row, std::size_t slot );
        static UiRect sliderRect( const UiRect& row );
        static UiRect switchRect( const UiRect& row );

        // --- Hit-testing ---
        std::optional<OptionsButton> hitTest( float screenX, float screenY ) const;
        std::optional<std::size_t>   rowAt( float screenX, float screenY ) const;
        // The first row for a pointer at this height of the scroll bar.
        std::size_t scrolledRow( float screenY ) const;
        // Where a pointer at this position puts the slider that the button moves, from 0 to 1.
        static float sliderShare( const OptionsButton& button, float screenX );

     private:
        std::vector<OptionsButton>   mButtons;
        std::size_t                  mFirstRow{ 0 };
        float                        mFooterTop{ 0.0F };
        std::size_t                  mLastFirstRow{ 0 }; // The farthest that the page can be scrolled.
        std::vector<OptionsRowPlace> mRows;
        UiRect                       mScrollHandleRect{};
        UiRect                       mScrollRect{};
        std::vector<OptionsTabPlace> mTabs;
        UiRect                       mWindowRect{};
    };

} // namespace gm
