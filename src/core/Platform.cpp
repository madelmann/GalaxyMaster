// project includes
#include "core/Platform.hpp"

namespace gm
{
    namespace
    {

        NeutralKey mapKey( SDL_Keycode key )
        {
            if( key == SDLK_ESCAPE )
                return NeutralKey::Escape;
            if( key == SDLK_HOME )
                return NeutralKey::Home;
            if( key == SDLK_1 )
                return NeutralKey::Digit1;
            if( key == SDLK_2 )
                return NeutralKey::Digit2;
            if( key == SDLK_3 )
                return NeutralKey::Digit3;
            if( key == SDLK_4 )
                return NeutralKey::Digit4;
            if( key == SDLK_5 )
                return NeutralKey::Digit5;
            if( key == SDLK_6 )
                return NeutralKey::Digit6;
            if( key == SDLK_7 )
                return NeutralKey::Digit7;
            if( key == SDLK_8 )
                return NeutralKey::Digit8;
            if( key == SDLK_9 )
                return NeutralKey::Digit9;
            if( key == SDLK_A )
                return NeutralKey::A;
            if( key == SDLK_D )
                return NeutralKey::D;
            if( key == SDLK_W )
                return NeutralKey::W;
            if( key == SDLK_S )
                return NeutralKey::S;
            if( key == SDLK_LEFT )
                return NeutralKey::Left;
            if( key == SDLK_RIGHT )
                return NeutralKey::Right;
            if( key == SDLK_UP )
                return NeutralKey::Up;
            if( key == SDLK_DOWN )
                return NeutralKey::Down;
            return NeutralKey::None;
        }

    } // namespace

    bool Platform::initialize( int width, int height )
    {
        if( !SDL_Init( SDL_INIT_VIDEO ) )
        {
            SDL_Log( "SDL_Init failed: %s", SDL_GetError() );
            return false;
        }

        window_ = SDL_CreateWindow( "Galaxy Master 0.1", width, height, SDL_WINDOW_RESIZABLE );
        if( !window_ )
            return false;
        // The build menu needs the 800 pixel width of the original interface.
        SDL_SetWindowMinimumSize( window_, 800, 600 );
        return true;
    }

    void Platform::shutdown()
    {
        if( window_ )
            SDL_DestroyWindow( window_ );
        window_ = nullptr;
        SDL_Quit();
    }

    void Platform::getWindowSize( int& width, int& height ) const
    {
        width  = 0;
        height = 0;
        if( window_ )
            SDL_GetWindowSize( window_, &width, &height );
    }

    Vec2 Platform::getMouseScreenPosition() const
    {
        float x = 0.0F;
        float y = 0.0F;
        SDL_GetMouseState( &x, &y );
        return { x, y };
    }

    InputState Platform::pollInput() const
    {
        InputState state;
        state.mousePosition = getMouseScreenPosition();

        SDL_Event event;
        while( SDL_PollEvent( &event ) )
        {
            if( event.type == SDL_EVENT_QUIT )
                state.quitRequested = true;
            if( event.type == SDL_EVENT_KEY_DOWN )
            {
                state.keyEvents.push_back( { mapKey( event.key.key ), event.key.repeat != 0 } );
            }
            if( event.type == SDL_EVENT_MOUSE_BUTTON_DOWN
                && ( event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT ) )
            {
                const NeutralMouseButton button = event.button.button == SDL_BUTTON_RIGHT ? NeutralMouseButton::Right
                                                                                          : NeutralMouseButton::Left;
                state.mouseButtonDown.push_back( { button, event.button.x, event.button.y } );
            }
            if( event.type == SDL_EVENT_MOUSE_WHEEL && event.wheel.y != 0.0F )
            {
                state.mouseWheel.push_back( { event.wheel.y } );
            }
        }

        const bool* keys  = SDL_GetKeyboardState( nullptr );
        state.keyA        = keys[ SDL_SCANCODE_A ] != 0;
        state.keyD        = keys[ SDL_SCANCODE_D ] != 0;
        state.keyW        = keys[ SDL_SCANCODE_W ] != 0;
        state.keyS        = keys[ SDL_SCANCODE_S ] != 0;
        state.keyLeft     = keys[ SDL_SCANCODE_LEFT ] != 0;
        state.keyRight    = keys[ SDL_SCANCODE_RIGHT ] != 0;
        state.keyUp       = keys[ SDL_SCANCODE_UP ] != 0;
        state.keyDownHeld = keys[ SDL_SCANCODE_DOWN ] != 0;
        return state;
    }

} // namespace gm
