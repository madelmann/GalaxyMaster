// library includes
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>

// project includes
#include "core/Platform.hpp"

namespace gm
{
    namespace
    {

        // The build menu needs the 800 pixel width of the original interface.
        constexpr int kMinimumScreenWidth  = 800;
        constexpr int kMinimumScreenHeight = 600;
        // A window gets one more step of enlargement for each multiple of this many
        // pixels: 1 at 1080p and 1440p, 2 at 4K, even below a desktop's own bars.
        constexpr int kScaleStepWidth  = 900;
        constexpr int kScaleStepHeight = 1000;

        // The key that is the given number of steps after the first one of a group.
        NeutralKey keyAfter( NeutralKey first, SDL_Keycode steps )
        {
            return static_cast<NeutralKey>( static_cast<SDL_Keycode>( first ) + steps );
        }

        NeutralKey mapKey( SDL_Keycode key )
        {
            if( key >= SDLK_0 && key <= SDLK_9 )
                return keyAfter( NeutralKey::Digit0, key - SDLK_0 );
            if( key >= SDLK_A && key <= SDLK_Z )
                return keyAfter( NeutralKey::A, key - SDLK_A );
            if( key >= SDLK_F1 && key <= SDLK_F12 )
                return keyAfter( NeutralKey::F1, key - SDLK_F1 );
            switch( key )
            {
                case SDLK_ESCAPE: return NeutralKey::Escape;
                case SDLK_LEFT: return NeutralKey::Left;
                case SDLK_RIGHT: return NeutralKey::Right;
                case SDLK_UP: return NeutralKey::Up;
                case SDLK_DOWN: return NeutralKey::Down;
                case SDLK_HOME: return NeutralKey::Home;
                case SDLK_END: return NeutralKey::End;
                case SDLK_PAGEUP: return NeutralKey::PageUp;
                case SDLK_PAGEDOWN: return NeutralKey::PageDown;
                case SDLK_INSERT: return NeutralKey::Insert;
                case SDLK_DELETE: return NeutralKey::Delete;
                case SDLK_SPACE: return NeutralKey::Space;
                case SDLK_TAB: return NeutralKey::Tab;
                case SDLK_RETURN: return NeutralKey::Enter;
                case SDLK_BACKSPACE: return NeutralKey::Backspace;
                case SDLK_COMMA: return NeutralKey::Comma;
                case SDLK_PERIOD: return NeutralKey::Period;
                case SDLK_MINUS: return NeutralKey::Minus;
                default: return NeutralKey::None;
            }
        }

    } // namespace

    void Platform::enlargeForDesktop( int width, int height )
    {
        // Through X11 and on Windows a window is measured in real pixels, so a scaled
        // desktop shows it too small. Elsewhere the desktop has enlarged it already.
        const float density = SDL_GetWindowPixelDensity( mWindow );
        const float factor  = density > 0.0F ? SDL_GetWindowDisplayScale( mWindow ) / density : 1.0F;
        SDL_Rect    usable{};
        if( factor <= 1.0F || !SDL_GetDisplayUsableBounds( SDL_GetDisplayForWindow( mWindow ), &usable ) )
            return;
        SDL_SetWindowSize( mWindow, std::min( static_cast<int>( std::lround( static_cast<float>( width ) * factor ) ), usable.w ),
                           std::min( static_cast<int>( std::lround( static_cast<float>( height ) * factor ) ), usable.h ) );
        SDL_SetWindowPosition( mWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED );
        SDL_SyncWindow( mWindow );
    }

    Vec2 Platform::getMouseScreenPosition() const
    {
        float x = 0.0F;
        float y = 0.0F;
        SDL_GetMouseState( &x, &y );
        return toScreen( x, y );
    }

    void Platform::getScreenSize( int& width, int& height ) const
    {
        width  = 0;
        height = 0;
        if( !mWindow )
            return;
        SDL_GetWindowSizeInPixels( mWindow, &width, &height );
        // Round up, so that nothing stays uncovered at the right and bottom edge.
        width  = ( width + mScale - 1 ) / mScale;
        height = ( height + mScale - 1 ) / mScale;
    }

    bool Platform::initialize( int width, int height, bool fullscreen )
    {
#if defined( SDL_PLATFORM_LINUX )
        // On some Wayland desktops, such as GNOME, a program has to draw the frame of its
        // window itself. SDL only does that with an extra library, and without it the window
        // could not be moved. Through X11 the desktop draws the frame. The environment variable
        // SDL_VIDEO_DRIVER still takes precedence.
        SDL_SetHint( SDL_HINT_VIDEO_DRIVER, "x11,wayland" );
#endif
        if( !SDL_Init( SDL_INIT_VIDEO ) )
        {
            SDL_Log( "SDL_Init failed: %s", SDL_GetError() );
            return false;
        }

        // Draw in real pixels; the desktop would enlarge the picture and blur it.
        const SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        mWindow                     = SDL_CreateWindow( "Galaxy Master 0.1", width, height, flags );
        if( !mWindow )
            return false;
        SDL_SetWindowMinimumSize( mWindow, kMinimumScreenWidth, kMinimumScreenHeight );
        enlargeForDesktop( width, height );
        if( fullscreen )
            toggleFullscreen();
        updateScale();
        return true;
    }

    bool Platform::isFullscreen() const
    {
        return mWindow && ( SDL_GetWindowFlags( mWindow ) & SDL_WINDOW_FULLSCREEN ) != 0;
    }

    void Platform::loadCursors()
    {
        // The hot spot is the pixel that clicks.
        struct CursorAsset
        {
            CursorShape mShape;
            const char* mName;
            int         mHotX;
            int         mHotY;
        };
        constexpr std::array<CursorAsset, kCursorShapeCount> assets{ {
        { CursorShape::Arrow, "arrow", 1, 1 },
        { CursorShape::Active, "active", 1, 1 },
        { CursorShape::Attack, "attack", 16, 16 },
        { CursorShape::Build, "build", 1, 1 },
        { CursorShape::Colonize, "colonize", 1, 1 },
        { CursorShape::Demolish, "demolish", 1, 1 },
        { CursorShape::Blocked, "blocked", 1, 1 },
        { CursorShape::Move, "move", 16, 16 },
        { CursorShape::Repair, "repair", 1, 1 },
        { CursorShape::ScrollNorth, "scroll_n", 16, 4 },
        { CursorShape::ScrollNorthEast, "scroll_ne", 24, 8 },
        { CursorShape::ScrollEast, "scroll_e", 28, 16 },
        { CursorShape::ScrollSouthEast, "scroll_se", 24, 24 },
        { CursorShape::ScrollSouth, "scroll_s", 16, 28 },
        { CursorShape::ScrollSouthWest, "scroll_sw", 8, 24 },
        { CursorShape::ScrollWest, "scroll_w", 4, 16 },
        { CursorShape::ScrollNorthWest, "scroll_nw", 8, 8 },
        } };
        for( const CursorAsset& asset : assets )
        {
            const std::string path    = std::string( "data/Images/Cursors/" ) + asset.mName + ".bmp";
            SDL_Surface*      surface = SDL_LoadBMP( path.c_str() );
            if( surface && mCursorScale > 1 )
            {
                SDL_Surface* enlarged = SDL_ScaleSurface( surface, surface->w * mCursorScale, surface->h * mCursorScale,
                                                          SDL_SCALEMODE_NEAREST );
                SDL_DestroySurface( surface );
                surface = enlarged;
            }
            if( surface )
            {
                SDL_SetSurfaceColorKey( surface, true, SDL_MapSurfaceRGB( surface, 255, 0, 255 ) );
                mCursors[ static_cast<std::size_t>( asset.mShape ) ] = SDL_CreateColorCursor( surface, asset.mHotX * mCursorScale,
                                                                                              asset.mHotY * mCursorScale );
                SDL_DestroySurface( surface );
            }
            if( !mCursors[ static_cast<std::size_t>( asset.mShape ) ] )
                SDL_Log( "Could not load cursor %s: %s", path.c_str(), SDL_GetError() );
        }
        if( SDL_Cursor* arrow = mCursors[ static_cast<std::size_t>( mCursorShape ) ] )
            SDL_SetCursor( arrow );
    }

    InputState Platform::pollInput()
    {
        InputState state;

        SDL_Event event;
        while( SDL_PollEvent( &event ) )
        {
            if( event.type == SDL_EVENT_QUIT )
                state.mQuitRequested = true;
            if( event.type == SDL_EVENT_KEY_DOWN )
            {
                state.mKeyEvents.push_back( { mapKey( event.key.key ), event.key.repeat != 0, ( event.key.mod & SDL_KMOD_CTRL ) != 0 } );
                const bool altEnter = event.key.key == SDLK_RETURN && ( event.key.mod & SDL_KMOD_ALT ) != 0;
                if( altEnter && !event.key.repeat )
                    state.mFullscreenToggled = true;
            }
            if( event.type == SDL_EVENT_MOUSE_BUTTON_DOWN
                && ( event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT ) )
            {
                const NeutralMouseButton button   = event.button.button == SDL_BUTTON_RIGHT ? NeutralMouseButton::Right
                                                                                            : NeutralMouseButton::Left;
                const Vec2               position = toScreen( event.button.x, event.button.y );
                state.mMouseButtonDown.push_back( { button, static_cast<float>( position.mX ), static_cast<float>( position.mY ) } );
                if( button == NeutralMouseButton::Left )
                {
                    mLeftButtonHeld      = true;
                    mLeftButtonPressedAt = position;
                }
            }
            if( ( event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_LEFT )
                || event.type == SDL_EVENT_WINDOW_FOCUS_LOST )
                mLeftButtonHeld = false;
            // Keep the pointer on this screen, so that edges next to a second monitor
            // still scroll the map. The desktop can change the mode, too.
            if( event.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN )
                SDL_SetWindowMouseGrab( mWindow, true );
            if( event.type == SDL_EVENT_WINDOW_LEAVE_FULLSCREEN )
                SDL_SetWindowMouseGrab( mWindow, false );
            if( event.type == SDL_EVENT_MOUSE_WHEEL && event.wheel.y != 0.0F )
            {
                state.mMouseWheel.push_back( { event.wheel.y } );
            }
        }

        state.mLeftButtonHeld      = mLeftButtonHeld;
        state.mLeftButtonPressedAt = mLeftButtonPressedAt;
        // Outside the window SDL keeps reporting the last position inside it.
        state.mMousePosition        = getMouseScreenPosition();
        const SDL_WindowFlags focus = SDL_WINDOW_MOUSE_FOCUS | SDL_WINDOW_INPUT_FOCUS;
        state.mHasFocus             = mWindow && ( SDL_GetWindowFlags( mWindow ) & SDL_WINDOW_INPUT_FOCUS ) != 0;
        state.mPointerInWindow      = mWindow && ( SDL_GetWindowFlags( mWindow ) & focus ) == focus;

        state.mKeyControl = ( SDL_GetModState() & SDL_KMOD_CTRL ) != 0;
        state.mKeyShift   = ( SDL_GetModState() & SDL_KMOD_SHIFT ) != 0;
        // By the letters on the keys, like the events.
        int         count = 0;
        const bool* held  = SDL_GetKeyboardState( &count );
        for( int i = 0; i < count; ++i )
        {
            if( held[ i ] )
                state.mKeysHeld[ static_cast<std::size_t>(
                mapKey( SDL_GetKeyFromScancode( static_cast<SDL_Scancode>( i ), SDL_KMOD_NONE, false ) ) ) ] = true;
        }
        return state;
    }

    void Platform::setCursor( CursorShape shape )
    {
        if( shape == mCursorShape )
            return;
        mCursorShape       = shape;
        SDL_Cursor* cursor = mCursors[ static_cast<std::size_t>( shape ) ];
        SDL_SetCursor( cursor ? cursor : SDL_GetDefaultCursor() );
    }

    void Platform::setFullscreen( bool isWanted )
    {
        if( !mWindow || isFullscreen() == isWanted )
            return;
        if( !SDL_SetWindowFullscreen( mWindow, isWanted ) )
            SDL_Log( "Could not change the fullscreen mode: %s", SDL_GetError() );
        // Some desktops need a moment. Wait, so that isFullscreen is right afterwards.
        SDL_SyncWindow( mWindow );
    }

    void Platform::shutdown()
    {
        unloadCursors();
        if( mWindow )
            SDL_DestroyWindow( mWindow );
        mWindow = nullptr;
        SDL_Quit();
    }

    void Platform::toggleFullscreen()
    {
        setFullscreen( !isFullscreen() );
    }

    Vec2 Platform::toScreen( float windowX, float windowY ) const
    {
        const double factor = mWindow ? static_cast<double>( SDL_GetWindowPixelDensity( mWindow ) ) / mScale : 1.0;
        return { windowX * factor, windowY * factor };
    }

    void Platform::unloadCursors()
    {
        for( SDL_Cursor*& cursor : mCursors )
        {
            if( cursor )
                SDL_DestroyCursor( cursor );
            cursor = nullptr;
        }
    }

    void Platform::updateScale()
    {
        int width  = 0;
        int height = 0;
        if( !mWindow || !SDL_GetWindowSizeInPixels( mWindow, &width, &height ) )
            return;
        // Follow the desktop's own scaling if that is larger, but always leave room
        // for the whole interface.
        const float density    = SDL_GetWindowPixelDensity( mWindow );
        const float enlarged   = SDL_GetWindowDisplayScale( mWindow );
        const int   forSize    = std::min( width / kScaleStepWidth, height / kScaleStepHeight );
        const int   forDesktop = static_cast<int>( std::lround( enlarged ) );
        const int   largest    = std::min( width / kMinimumScreenWidth, height / kMinimumScreenHeight );
        mScale                 = std::max( std::min( mWantedScale > 0 ? mWantedScale : std::max( forSize, forDesktop ), largest ), 1 );

        // Where the window has a higher density than pixels, the desktop already enlarges cursors.
        const int cursorScale = std::max( static_cast<int>( std::lround( mScale / std::max( density, 1.0F ) ) ), 1 );
        if( cursorScale != mCursorScale )
        {
            mCursorScale = cursorScale;
            unloadCursors();
            loadCursors();
        }
    }

    std::filesystem::path Platform::userDirectory()
    {
        char* folder = SDL_GetPrefPath( nullptr, "GalaxyMaster" );
        if( !folder )
            return {};
        const std::u8string utf8Path( reinterpret_cast<const char8_t*>( folder ) );
        SDL_free( folder );
        return std::filesystem::path( utf8Path );
    }

} // namespace gm
