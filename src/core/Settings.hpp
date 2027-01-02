#pragma once

// library includes
#include <array>
#include <filesystem>
#include <map>
#include <string>

// project includes
#include "core/MatchSetup.hpp"
#include "input/KeyBindings.hpp"
#include "render/Camera.hpp"
#include "world/Types.hpp"

namespace gm
{

    // Names and values of the lines in a settings file.
    using ConfigValues = std::map<std::string, std::string>;

    inline constexpr int kMinimumScrollSpeed = 25; // In percent.
    inline constexpr int kMaximumScrollSpeed = 200;
    // What can be chosen, in this order.
    inline constexpr std::array<int, 5> kAutosaveMinutes{ 0, 2, 5, 10, 20 };
    inline constexpr std::array<int, 4> kInterfaceScales{ 0, 1, 2, 3 };
    inline constexpr std::array<int, 4> kGameSpeeds{ 1, 2, 4, 8 };

    // What the player can change on the options screen and the start screen.
    struct Settings
    {
        // --- Gameplay ---
        ZoomMode mZoomMode{ ZoomMode::Continuous };
        int      mZoomLevel2TilePixels{ static_cast<int>( kDefaultLevel2TilePixels ) };
        int      mZoomLevel3PlanetPixels{ static_cast<int>( kDefaultLevel3PlanetPixels ) };
        bool     mScrollsAtEdge{ true };
        int      mScrollSpeed{ 100 };   // In percent.
        int      mAutosaveMinutes{ 5 }; // 0 for never.
        bool     mPausesInBackground{ false };

        // --- Audio ---
        int  mMasterVolume{ 80 }; // In percent, like the others.
        int  mMusicVolume{ 60 };
        int  mEffectsVolume{ 75 };
        int  mVoicesVolume{ 80 };
        bool mMutesInBackground{ true };

        // --- Video ---
        bool mFullscreen{ false };
        bool mVerticalSync{ true };
        int  mInterfaceScale{ 0 }; // 0 follows the size of the window.
        bool mShowsFrameRate{ false };

        // --- Controls ---
        KeyBindings mKeyBindings;

        // --- Start screen ---
        // Without the seed, which is new every time.
        MatchOptions mMatchOptions;

        // --- Debug ---
        DebugShortcuts mDebugShortcuts;
        int            mGameSpeed{ 1 };
        // Only data/config.ini can switch this on. Without it the shortcuts have no effect.
        bool mIsDebugMode{ false };

        // The shortcuts that apply.
        DebugShortcuts activeShortcuts() const
        {
            return mIsDebugMode ? mDebugShortcuts : DebugShortcuts{};
        }

        // How many times as fast as usual the match runs.
        int activeGameSpeed() const
        {
            return mIsDebugMode ? mGameSpeed : 1;
        }

        bool operator==( const Settings& ) const = default;
    };

    // Replaces the settings that have a valid value. Ignores debug_mode.
    void applyConfig( Settings& settings, const ConfigValues& values );
    // The settings of data/config.ini, which apply until the player changes them.
    Settings loadDefaultSettings( const std::filesystem::path& path );
    // The defaults with what the player has changed. The file does not have to exist.
    Settings     loadSettings( const Settings& defaults, const std::filesystem::path& path );
    ConfigValues readConfig( const std::filesystem::path& path );
    // Writes what differs from the defaults, so that the others still follow data/config.ini.
    bool saveSettings( const Settings& settings, const Settings& defaults, const std::filesystem::path& path );
    // All settings except debug_mode.
    ConfigValues toConfig( const Settings& settings );

} // namespace gm
