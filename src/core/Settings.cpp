// library includes
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <fstream>
#include <string_view>
#include <system_error>

// project includes
#include "core/Settings.hpp"

namespace gm
{
    namespace
    {

        constexpr std::string_view kYes = "yes";
        constexpr std::string_view kNo  = "no";

        // In the order of KeyAction.
        constexpr std::array<std::string_view, kKeyActionCount> kKeyNames{
            "key_scroll_up", "key_scroll_left", "key_scroll_down", "key_scroll_right",    "key_reset_camera",
            "key_research",  "key_diplomacy",   "key_trade",       "key_previous_planet", "key_next_planet",
            "key_quicksave", "key_quickload",   "key_speed_1x",    "key_speed_4x",        "key_speed_8x",
        };

        // In the order of their enumerations.
        constexpr std::array<std::string_view, kPlanetBiomeCount> kHomeworldNames{ "thea", "desert", "vulcanic", "ice" };
        constexpr std::array<std::string_view, 3>                 kGalaxyNames{ "small", "medium", "large" };
        constexpr std::array<std::string_view, 3>                 kCreditNames{ "low", "normal", "high" };
        constexpr std::array<std::string_view, kDifficultyCount>  kDifficultyNames{ "easy", "normal", "hard" };
        // Mixed stands for no profile.
        constexpr std::array<std::string_view, kOpponentProfileCount + 1> kBehaviourNames{ "mixed", "settlers", "defenders", "conquerors" };

        std::string_view trim( std::string_view value );

        // Only takes over a number that can be chosen on the options screen.
        template <std::size_t Count>
        void readChoice( int& number, std::string_view text, const std::array<int, Count>& choices )
        {
            int        value  = 0;
            const auto result = std::from_chars( text.data(), text.data() + text.size(), value );
            if( result.ec == std::errc{} && std::find( choices.begin(), choices.end(), value ) != choices.end() )
                number = value;
        }

        template <typename T, std::size_t Count>
        std::string nameOf( T value, const std::array<std::string_view, Count>& names )
        {
            return std::string( names[ static_cast<std::size_t>( value ) ] );
        }

        template <typename T, std::size_t Count>
        void readName( T& value, std::string_view text, const std::array<std::string_view, Count>& names )
        {
            if( const auto it = std::find( names.begin(), names.end(), text ); it != names.end() )
                value = static_cast<T>( it - names.begin() );
        }

        // Two names with a comma between them; either can be missing.
        void readKeys( KeyBindings& bindings, KeyAction action, std::string_view text )
        {
            std::array<NeutralKey, kKeysPerAction> keys{};
            for( NeutralKey& key : keys )
            {
                const std::size_t      end  = std::min( text.find( ',' ), text.size() );
                const std::string_view name = trim( text.substr( 0, end ) );
                key                         = keyFromName( name );
                // Leave the action alone if anything about its line is wrong.
                if( !name.empty() && !canBind( key ) )
                    return;
                text.remove_prefix( std::min( end + 1, text.size() ) );
            }
            for( std::size_t slot = 0; slot < keys.size(); ++slot )
                bindings.bind( action, slot, NeutralKey::None );
            for( std::size_t slot = 0; slot < keys.size(); ++slot )
                bindings.bind( action, slot, keys[ slot ] );
        }

        void readNumber( int& number, std::string_view text, double minimum, double maximum )
        {
            int        value  = 0;
            const auto result = std::from_chars( text.data(), text.data() + text.size(), value );
            if( result.ec == std::errc{} )
                number = std::clamp( value, static_cast<int>( minimum ), static_cast<int>( maximum ) );
        }

        void readSwitch( bool& isOn, std::string_view text )
        {
            if( text == kYes || text == kNo )
                isOn = text == kYes;
        }

        std::string_view trim( std::string_view value )
        {
            constexpr std::string_view kWhitespace = " \t\r\n";
            const std::size_t          first       = value.find_first_not_of( kWhitespace );
            if( first == std::string_view::npos )
                return {};
            return value.substr( first, value.find_last_not_of( kWhitespace ) - first + 1 );
        }

    } // namespace

    void applyConfig( Settings& settings, const ConfigValues& values )
    {
        const auto read = [ &values ]( std::string_view name, const auto& use ) {
            if( const auto it = values.find( std::string( name ) ); it != values.end() )
                use( std::string_view( it->second ) );
        };
        read( "zoom_mode", [ & ]( std::string_view text ) {
            if( text == "stepped" || text == "continuous" )
                settings.mZoomMode = text == "stepped" ? ZoomMode::Stepped : ZoomMode::Continuous;
        } );
        read( "zoom_level2_tile_pixels", [ & ]( std::string_view text ) {
            readNumber( settings.mZoomLevel2TilePixels, text, kMinimumLevel2TilePixels, kMaximumLevel2TilePixels );
        } );
        read( "zoom_level3_planet_pixels", [ & ]( std::string_view text ) {
            readNumber( settings.mZoomLevel3PlanetPixels, text, kMinimumLevel3PlanetPixels, kMaximumLevel3PlanetPixels );
        } );
        read( "edge_scroll", [ & ]( std::string_view text ) { readSwitch( settings.mScrollsAtEdge, text ); } );
        read( "scroll_speed_percent",
              [ & ]( std::string_view text ) { readNumber( settings.mScrollSpeed, text, kMinimumScrollSpeed, kMaximumScrollSpeed ); } );
        read( "autosave_minutes", [ & ]( std::string_view text ) { readChoice( settings.mAutosaveMinutes, text, kAutosaveMinutes ); } );
        read( "pause_in_background", [ & ]( std::string_view text ) { readSwitch( settings.mPausesInBackground, text ); } );
        read( "master_volume_percent", [ & ]( std::string_view text ) { readNumber( settings.mMasterVolume, text, 0, 100 ); } );
        read( "music_volume_percent", [ & ]( std::string_view text ) { readNumber( settings.mMusicVolume, text, 0, 100 ); } );
        read( "effects_volume_percent", [ & ]( std::string_view text ) { readNumber( settings.mEffectsVolume, text, 0, 100 ); } );
        read( "voices_volume_percent", [ & ]( std::string_view text ) { readNumber( settings.mVoicesVolume, text, 0, 100 ); } );
        read( "mute_in_background", [ & ]( std::string_view text ) { readSwitch( settings.mMutesInBackground, text ); } );
        read( "fullscreen", [ & ]( std::string_view text ) { readSwitch( settings.mFullscreen, text ); } );
        read( "vertical_sync", [ & ]( std::string_view text ) { readSwitch( settings.mVerticalSync, text ); } );
        read( "interface_scale", [ & ]( std::string_view text ) { readChoice( settings.mInterfaceScale, text, kInterfaceScales ); } );
        read( "show_frame_rate", [ & ]( std::string_view text ) { readSwitch( settings.mShowsFrameRate, text ); } );
        MatchOptions& match = settings.mMatchOptions;
        read( "match_homeworld", [ & ]( std::string_view text ) { readName( match.mHomeworldType, text, kHomeworldNames ); } );
        read( "match_opponents", [ & ]( std::string_view text ) { readNumber( match.mOpponents, text, 0, kMaxOpponents ); } );
        read( "match_behaviour", [ & ]( std::string_view text ) {
            int choice = match.mOpponentProfile ? static_cast<int>( *match.mOpponentProfile ) + 1 : 0;
            readName( choice, text, kBehaviourNames );
            match.mOpponentProfile = choice == 0 ? std::nullopt : std::optional( static_cast<AIProfile>( choice - 1 ) );
        } );
        read( "match_difficulty", [ & ]( std::string_view text ) { readName( match.mDifficulty, text, kDifficultyNames ); } );
        read( "match_galaxy", [ & ]( std::string_view text ) { readName( match.mGalaxySize, text, kGalaxyNames ); } );
        read( "match_credits", [ & ]( std::string_view text ) { readName( match.mStartingCredits, text, kCreditNames ); } );
        DebugShortcuts& shortcuts = settings.mDebugShortcuts;
        read( "debug_instant_buildings", [ & ]( std::string_view text ) { readSwitch( shortcuts.mInstantBuildings, text ); } );
        read( "debug_instant_ships", [ & ]( std::string_view text ) { readSwitch( shortcuts.mInstantShips, text ); } );
        read( "debug_instant_research", [ & ]( std::string_view text ) { readSwitch( shortcuts.mInstantResearch, text ); } );
        read( "debug_free_orders", [ & ]( std::string_view text ) { readSwitch( shortcuts.mFreeOrders, text ); } );
        read( "debug_game_speed", [ & ]( std::string_view text ) { readChoice( settings.mGameSpeed, text, kGameSpeeds ); } );
        for( std::size_t i = 0; i < kKeyNames.size(); ++i )
            read( kKeyNames[ i ], [ & ]( std::string_view text ) { readKeys( settings.mKeyBindings, static_cast<KeyAction>( i ), text ); } );
    }

    Settings loadDefaultSettings( const std::filesystem::path& path )
    {
        Settings           settings;
        const ConfigValues values = readConfig( path );
        applyConfig( settings, values );
        const auto debugMode  = values.find( "debug_mode" );
        settings.mIsDebugMode = debugMode != values.end() && debugMode->second == kYes;
        return settings;
    }

    Settings loadSettings( const Settings& defaults, const std::filesystem::path& path )
    {
        Settings settings = defaults;
        applyConfig( settings, readConfig( path ) );
        return settings;
    }

    ConfigValues readConfig( const std::filesystem::path& path )
    {
        ConfigValues  values;
        std::ifstream file( path );
        std::string   line;
        while( std::getline( file, line ) )
        {
            const std::string_view view      = trim( line );
            const std::size_t      separator = view.find( '=' );
            if( view.empty() || view.front() == '#' || separator == std::string_view::npos )
                continue;
            // The first line with a name counts.
            values.emplace( trim( view.substr( 0, separator ) ), trim( view.substr( separator + 1 ) ) );
        }
        return values;
    }

    bool saveSettings( const Settings& settings, const Settings& defaults, const std::filesystem::path& path )
    {
        if( path.empty() )
            return false;
        std::error_code failure;
        std::filesystem::create_directories( path.parent_path(), failure );
        // The old file stays until the new one is completely written.
        std::filesystem::path temporary = path;
        temporary += ".new";
        std::ofstream file( temporary, std::ios::trunc );
        file << "# Written by the game. Everything else follows data/config.ini.\n";
        const ConfigValues usual = toConfig( defaults );
        for( const auto& [ name, value ] : toConfig( settings ) )
        {
            if( usual.at( name ) != value )
                file << name << '=' << value << '\n';
        }
        file.close();
        if( !file.fail() )
            std::filesystem::rename( temporary, path, failure );
        if( !file.fail() && !failure )
            return true;
        std::filesystem::remove( temporary, failure );
        return false;
    }

    ConfigValues toConfig( const Settings& settings )
    {
        const auto          isOn  = []( bool value ) { return std::string( value ? kYes : kNo ); };
        const MatchOptions& match = settings.mMatchOptions;
        ConfigValues        values{
                   { "zoom_mode", settings.mZoomMode == ZoomMode::Stepped ? "stepped" : "continuous" },
                   { "zoom_level2_tile_pixels", std::to_string( settings.mZoomLevel2TilePixels ) },
                   { "zoom_level3_planet_pixels", std::to_string( settings.mZoomLevel3PlanetPixels ) },
                   { "edge_scroll", isOn( settings.mScrollsAtEdge ) },
                   { "scroll_speed_percent", std::to_string( settings.mScrollSpeed ) },
                   { "autosave_minutes", std::to_string( settings.mAutosaveMinutes ) },
                   { "pause_in_background", isOn( settings.mPausesInBackground ) },
                   { "master_volume_percent", std::to_string( settings.mMasterVolume ) },
                   { "music_volume_percent", std::to_string( settings.mMusicVolume ) },
                   { "effects_volume_percent", std::to_string( settings.mEffectsVolume ) },
                   { "voices_volume_percent", std::to_string( settings.mVoicesVolume ) },
                   { "mute_in_background", isOn( settings.mMutesInBackground ) },
                   { "fullscreen", isOn( settings.mFullscreen ) },
                   { "vertical_sync", isOn( settings.mVerticalSync ) },
                   { "interface_scale", std::to_string( settings.mInterfaceScale ) },
                   { "show_frame_rate", isOn( settings.mShowsFrameRate ) },
                   { "match_homeworld", nameOf( match.mHomeworldType, kHomeworldNames ) },
                   { "match_opponents", std::to_string( match.mOpponents ) },
                   { "match_behaviour", nameOf( match.mOpponentProfile ? static_cast<int>( *match.mOpponentProfile ) + 1 : 0, kBehaviourNames ) },
                   { "match_difficulty", nameOf( match.mDifficulty, kDifficultyNames ) },
                   { "match_galaxy", nameOf( match.mGalaxySize, kGalaxyNames ) },
                   { "match_credits", nameOf( match.mStartingCredits, kCreditNames ) },
                   { "debug_game_speed", std::to_string( settings.mGameSpeed ) },
                   { "debug_instant_buildings", isOn( settings.mDebugShortcuts.mInstantBuildings ) },
                   { "debug_instant_ships", isOn( settings.mDebugShortcuts.mInstantShips ) },
                   { "debug_instant_research", isOn( settings.mDebugShortcuts.mInstantResearch ) },
                   { "debug_free_orders", isOn( settings.mDebugShortcuts.mFreeOrders ) },
        };
        for( std::size_t i = 0; i < kKeyNames.size(); ++i )
        {
            const KeyAction action = static_cast<KeyAction>( i );
            values.emplace( kKeyNames[ i ], std::string( keyName( settings.mKeyBindings.key( action, 0 ) ) ) + ","
                                            + std::string( keyName( settings.mKeyBindings.key( action, 1 ) ) ) );
        }
        return values;
    }

} // namespace gm
