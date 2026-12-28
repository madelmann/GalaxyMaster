#pragma once

// library includes
#include <SDL3/SDL.h>

// project includes
#include "input/InputState.hpp"

namespace gm
{

    class Platform
    {
     public:
        bool initialize( int width, int height );
        void shutdown();

        SDL_Window* window() const
        {
            return window_;
        }
        void       getWindowSize( int& width, int& height ) const;
        Vec2       getMouseScreenPosition() const;
        InputState pollInput() const;

     private:
        SDL_Window* window_{ nullptr };
    };

} // namespace gm
