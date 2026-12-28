#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>

// project includes
#include "input/InputState.hpp"
#include "ui/CursorShape.hpp"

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
        void       setCursor( CursorShape shape );

     private:
        void loadCursors();

        SDL_Window* window_{ nullptr };
        // Missing graphics leave a null entry, which shows the system's cursor.
        std::array<SDL_Cursor*, kCursorShapeCount> cursors_{};
        CursorShape                                cursorShape_{ CursorShape::Arrow };
    };

} // namespace gm
