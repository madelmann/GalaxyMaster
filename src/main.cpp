// library includes
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

// project includes
#include "core/Game.hpp"

namespace
{

    std::string_view trim( std::string_view value );

    // Returns the setting's value from data/config.ini, or nothing if it is missing.
    std::string configValue( std::string_view name )
    {
        std::ifstream config( "data/config.ini" );
        std::string   line;
        while( std::getline( config, line ) )
        {
            const std::string_view view( line );
            const std::size_t      separator = view.find( '=' );
            if( separator != std::string_view::npos && trim( view.substr( 0, separator ) ) == name )
                return std::string( trim( view.substr( separator + 1 ) ) );
        }
        return {};
    }

    // Debug mode alone changes nothing; it only allows the separate shortcuts.
    gm::DebugShortcuts debugShortcuts()
    {
        if( configValue( "debug_mode" ) != "yes" )
            return {};
        gm::DebugShortcuts shortcuts;
        shortcuts.mInstantBuildings = configValue( "debug_instant_buildings" ) == "yes";
        shortcuts.mInstantShips     = configValue( "debug_instant_ships" ) == "yes";
        shortcuts.mInstantResearch  = configValue( "debug_instant_research" ) == "yes";
        shortcuts.mFreeOrders       = configValue( "debug_free_orders" ) == "yes";
        return shortcuts;
    }

    // Assets are opened relative to the folder that contains data/. It is searched
    // next to the program and then upwards, so a build in build/ uses the
    // repository's data and a released copy uses the one beside it.
    bool enterGameDirectory()
    {
        const char* basePath = SDL_GetBasePath();
        if( !basePath )
            return false;
        const std::u8string   utf8Path( reinterpret_cast<const char8_t*>( basePath ) );
        std::error_code       error;
        std::filesystem::path directory( utf8Path );
        while( true )
        {
            if( std::filesystem::exists( directory / "data" / "config.ini", error ) )
            {
                std::filesystem::current_path( directory, error );
                return !error;
            }
            const std::filesystem::path parent = directory.parent_path();
            if( parent == directory )
                return false;
            directory = parent;
        }
    }

    // Returns the setting as a number, or the fallback if it is missing or invalid.
    double configNumber( std::string_view name, int fallback )
    {
        const std::string text   = configValue( name );
        int               value  = fallback;
        const auto        result = std::from_chars( text.data(), text.data() + text.size(), value );
        return result.ec == std::errc{} ? value : fallback;
    }

    std::string_view trim( std::string_view value )
    {
        constexpr std::string_view whitespace = " \t\r\n";
        const std::size_t          first      = value.find_first_not_of( whitespace );
        if( first == std::string_view::npos )
            return {};
        const std::size_t last = value.find_last_not_of( whitespace );
        return value.substr( first, last - first + 1 );
    }

} // namespace

// Parameters are required: SDL replaces main on some platforms.
int main( int, char** )
{
    if( !enterGameDirectory() )
    {
        SDL_Log( "No data folder found next to the program or above it; "
                 "trying the working directory." );
    }
    gm::Game   game;
    gm::Camera camera;
    camera.mZoomMode   = configValue( "zoom_mode" ) == "stepped" ? gm::ZoomMode::Stepped : gm::ZoomMode::Continuous;
    camera.mZoomLevels = gm::cameraZoomLevels(
    configNumber( "zoom_level2_tile_pixels", static_cast<int>( gm::kDefaultLevel2TilePixels ) ),
    configNumber( "zoom_level3_planet_pixels", static_cast<int>( gm::kDefaultLevel3PlanetPixels ) ) );
    if( !game.initialize( camera, configValue( "fullscreen" ) == "yes", debugShortcuts() ) )
    {
        game.shutdown();
        return 1;
    }
    const int result = game.run();
    game.shutdown();
    return result;
}
