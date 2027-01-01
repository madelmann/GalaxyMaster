#pragma once

// library includes
#include <filesystem>
#include <map>
#include <string>

// project includes
#include "input/KeyBindings.hpp"
#include "render/Camera.hpp"
#include "world/Types.hpp"

namespace gm
{

    // Names and values of the lines in a settings file.
    using ConfigValues = std::map<std::string, std::string>;

    // What the player can change on the options screen.
    struct Settings
    {
        bool           mFullscreen{ false };
        KeyBindings    mKeyBindings;
        ZoomMode       mZoomMode{ ZoomMode::Continuous };
        int            mZoomLevel2TilePixels{ static_cast<int>( kDefaultLevel2TilePixels ) };
        int            mZoomLevel3PlanetPixels{ static_cast<int>( kDefaultLevel3PlanetPixels ) };
        DebugShortcuts mDebugShortcuts;
        // Only data/config.ini can switch this on. Without it the shortcuts have no effect.
        bool mIsDebugMode{ false };

        // The shortcuts that apply.
        DebugShortcuts activeShortcuts() const
        {
            return mIsDebugMode ? mDebugShortcuts : DebugShortcuts{};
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
