// Start screen part of Renderer.

// library includes
#include <algorithm>
#include <cmath>
#include <string>

// project includes
#include "render/Renderer.hpp"

namespace gm
{

    void Renderer::drawCenteredText( float centerX, float y, const std::string& text, SDL_Color color, TextSize size )
    {
        drawText( centerX - textWidth( text, size ) * 0.5F, y, text, color, size );
    }

    void Renderer::drawMenuButton( const UiRect& rect, const std::string& text, TextSize size, bool hovered, SDL_Color color )
    {
        drawButtonShape( { rect.mX, rect.mY, rect.mWidth, rect.mHeight }, hovered ? kButtonHoverColor : kButtonColor,
                         hovered ? kAccentColor : kButtonLineColor );
        drawCenteredText( rect.mX + rect.mWidth * 0.5F, rect.mY + ( rect.mHeight - textHeight( size ) ) * 0.5F, text, color, size );
    }

    void Renderer::drawMenuTitle( const UiRect& window )
    {
        drawCenteredText( window.mX + window.mWidth * 0.5F, window.mY - 62.0F, "GALAXY MASTER", kTextColor, TextSize::Title );
    }

    void Renderer::drawMenuWindow( const UiRect& window, PlanetType planetType, int screenWidth, int screenHeight )
    {
        SDL_SetRenderDrawColor( mRenderer, 5, 8, 20, 255 );
        SDL_RenderClear( mRenderer );
        SDL_SetRenderScale( mRenderer, mScale, mScale );
        Camera starCamera;
        starCamera.mScreenWidth  = screenWidth;
        starCamera.mScreenHeight = screenHeight;
        drawStars( starCamera );

        // The planet rises behind the window.
        const std::size_t imageIndex   = static_cast<std::size_t>( planetType );
        const float       planetHeight = window.mHeight * 1.25F;
        const float       planetWidth  = planetHeight * mPlanetImageAspect[ imageIndex ];
        const SDL_FRect   planet{ window.mX + window.mWidth - planetWidth * 0.55F, window.mY - planetHeight * 0.2F, planetWidth,
                                planetHeight };
        SDL_RenderTexture( mRenderer, mPlanetImages[ imageIndex ], nullptr, &planet );

        const SDL_FRect frame{ window.mX, window.mY, window.mWidth, window.mHeight };
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        drawFilledRect( frame, { kPanelColor.r, kPanelColor.g, kPanelColor.b, 225 } );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
        SDL_SetRenderDrawColor( mRenderer, kButtonLineColor.r, kButtonLineColor.g, kButtonLineColor.b, 255 );
        SDL_RenderRect( mRenderer, &frame );
    }

    void Renderer::drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight )
    {
        const UiRect& window  = screen.windowRect();
        const float   centerX = window.mX + window.mWidth * 0.5F;
        drawMenuWindow( window, state.mOptions.mHomeworldType, screenWidth, screenHeight );
        drawMenuTitle( window );

        for( const StartOptionRow& row : screen.rows() )
        {
            const std::string name  = optionName( row.mOption );
            const float       textY = row.mRect.mY + ( row.mRect.mHeight - textHeight( TextSize::Large ) ) * 0.5F;
            drawText( row.mRect.mX, textY, name, kLabelColor, TextSize::Large );

            // The value is centred between the row's two arrows.
            float left  = 0.0F;
            float right = 0.0F;
            for( const StartButton& button : screen.buttons() )
            {
                if( button.mAction != StartAction::ChangeOption || button.mOption != row.mOption )
                    continue;
                if( button.mDirection < 0 )
                    left = button.mRect.mX + button.mRect.mWidth;
                else
                    right = button.mRect.mX;
            }
            drawCenteredText( ( left + right ) * 0.5F, textY, optionValue( state.mOptions, row.mOption ), kTextColor, TextSize::Large );
        }

        for( const StartButton& button : screen.buttons() )
        {
            const bool      hovered = state.mHoveredButton && state.mHoveredButton->isSameAs( button );
            const SDL_FRect rect{ button.mRect.mX, button.mRect.mY, button.mRect.mWidth, button.mRect.mHeight };
            if( button.mAction == StartAction::ChangeOption )
            {
                constexpr float kArrowSize = 24.0F;
                drawIcon( button.mDirection < 0 ? Icon::Previous : Icon::Next, rect.x + ( rect.w - kArrowSize ) * 0.5F,
                          rect.y + ( rect.h - kArrowSize ) * 0.5F, kArrowSize, hovered ? kTextColor : kAccentColor );
                continue;
            }

            std::string text;
            switch( button.mAction )
            {
                case StartAction::ChangeOption: break;
                case StartAction::RandomSeed: text = "Random"; break;
                case StartAction::ToggleFullscreen: text = state.mFullscreen ? "Windowed" : "Fullscreen"; break;
                case StartAction::ContinueMatch: text = "Continue"; break;
                case StartAction::NewMatch: text = "New game"; break;
                case StartAction::Quit: text = "Quit"; break;
                case StartAction::SaveMatch: text = "Save"; break;
                case StartAction::LoadMatch: text = "Load"; break;
                case StartAction::Options: text = "Options"; break;
                case StartAction::Multiplayer: text = "Multiplayer"; break;
            }
            if( isLocked( button.mAction ) )
            {
                constexpr float kGap  = 8.0F;
                const float     left  = rect.x + ( rect.w - textWidth( text, TextSize::Large ) - kGap - kSoonTagWidth ) * 0.5F;
                const float     textY = rect.y + ( rect.h - textHeight( TextSize::Large ) ) * 0.5F;
                drawButtonShape( rect, kButtonMutedColor, kPanelLineColor );
                drawText( left, textY, text, kDisabledColor, TextSize::Large );
                drawSoonTag( left + textWidth( text, TextSize::Large ) + kGap, rect.y + rect.h * 0.5F );
                continue;
            }
            const bool confirming = state.mConfirming == button.mAction;
            const bool small      = button.mAction == StartAction::RandomSeed || button.mAction == StartAction::ToggleFullscreen;
            drawMenuButton( button.mRect, confirming ? "Sure?" : text, small ? TextSize::Normal : TextSize::Large, hovered,
                            confirming ? kWarningColor : kTextColor );
        }

        const float hintY = window.mY + window.mHeight - 142.0F;
        if( !state.mError.empty() )
            drawCenteredText( centerX, hintY, state.mError, kWarningColor );
        else if( state.mConfirming )
            drawCenteredText( centerX, hintY, "The running match will be lost unless you save it. Click again to confirm.", kNoticeColor );
        else if( state.mHoveredOption )
            drawCenteredText( centerX, hintY, optionDescription( state.mOptions, *state.mHoveredOption ), kLabelColor );
        SDL_RenderPresent( mRenderer );
    }

} // namespace gm
