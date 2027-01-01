#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>
#include <filesystem>

// project includes
#include "input/InputState.hpp"
#include "ui/CursorShape.hpp"

namespace gm
{

    class Platform
    {
     public:
        // --- Cursor ---
        void setCursor( CursorShape shape );

        // --- Input ---
        // In screen coordinates, see getScreenSize.
        Vec2       getMouseScreenPosition() const;
        InputState pollInput();

        // --- Lifecycle ---
        bool initialize( int width, int height, bool fullscreen );
        void shutdown();

        // --- Storage ---
        // The player's own folder for saved games and settings; empty if there is none.
        static std::filesystem::path userDirectory();

        // --- Window ---
        // The size everything is laid out in: the window's pixels divided by scale.
        void getScreenSize( int& width, int& height ) const;
        bool isFullscreen() const;
        // Whole factor by which the picture is enlarged on large screens.
        int scale() const
        {
            return mScale;
        }
        void setFullscreen( bool isWanted );
        // Replaces the scale that follows the window's size; 0 goes back to it.
        void setWantedScale( int scale )
        {
            mWantedScale = scale;
        }
        void toggleFullscreen();
        // Adapts the scale and the cursors to the window's present size.
        void        updateScale();
        SDL_Window* window() const
        {
            return mWindow;
        }

     private:
        // --- Cursor ---
        void loadCursors();
        void unloadCursors();

        // --- Input ---
        Vec2 toScreen( float windowX, float windowY ) const;

        // --- Window ---
        // Gives the window the size on a scaled desktop that it would have without scaling.
        void enlargeForDesktop( int width, int height );

        // Missing graphics leave a null entry, which shows the system's cursor.
        std::array<SDL_Cursor*, kCursorShapeCount> mCursors{};
        int                                        mCursorScale{ 0 }; // 0 until they are loaded.
        bool                                       mLeftButtonHeld{ false };
        Vec2                                       mLeftButtonPressedAt{};
        CursorShape                                mCursorShape{ CursorShape::Arrow };
        int                                        mScale{ 1 };
        int                                        mWantedScale{ 0 };
        SDL_Window*                                mWindow{ nullptr };
    };

} // namespace gm
