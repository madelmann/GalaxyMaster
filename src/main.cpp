// library includes
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <filesystem>
#include <string>
#include <system_error>

// project includes
#include "core/Game.hpp"
#include "core/Settings.hpp"

namespace
{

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

} // namespace

// Parameters are required: SDL replaces main on some platforms.
int main( int, char** )
{
    if( !enterGameDirectory() )
    {
        SDL_Log( "No data folder found next to the program or above it; "
                 "trying the working directory." );
    }
    gm::Game game;
    if( !game.initialize( gm::loadDefaultSettings( "data/config.ini" ) ) )
    {
        game.shutdown();
        return 1;
    }
    const int result = game.run();
    game.shutdown();
    return result;
}
