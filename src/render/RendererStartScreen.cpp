// Start screen part of Renderer.

// library includes
#include <algorithm>
#include <cmath>
#include <string>

// project includes
#include "render/Renderer.hpp"

namespace gm
{
    namespace
    {

        constexpr SDL_Color kTextColor{ 235, 238, 245, 255 };
        constexpr SDL_Color kLabelColor{ 140, 150, 185, 255 };
        constexpr SDL_Color kWarningColor{ 255, 95, 80, 255 };
        constexpr SDL_Color kNoticeColor{ 255, 210, 70, 255 };

        constexpr float kGlyphSize = static_cast<float>( SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE );

    } // namespace

    void Renderer::drawMenuButton( const UiRect& rect, const std::string& text, int scale, bool hovered, SDL_Color color )
    {
        const SDL_FRect area{ rect.mX, rect.mY, rect.mWidth, rect.mHeight };
        if( hovered )
            SDL_SetRenderDrawColor( mRenderer, 60, 75, 150, 255 );
        else
            SDL_SetRenderDrawColor( mRenderer, 30, 36, 72, 255 );
        SDL_RenderFillRect( mRenderer, &area );
        SDL_SetRenderDrawColor( mRenderer, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( mRenderer, &area );
        drawScaledText( area.x + area.w * 0.5F, area.y + ( area.h - kGlyphSize * static_cast<float>( scale ) ) * 0.5F, scale, text, color );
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

        drawScaledText( window.mX + window.mWidth * 0.5F, window.mY - 62.0F, 5, "GALAXY MASTER", kTextColor );

        const SDL_FRect frame{ window.mX, window.mY, window.mWidth, window.mHeight };
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_SetRenderDrawColor( mRenderer, 12, 14, 34, 225 );
        SDL_RenderFillRect( mRenderer, &frame );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
        SDL_SetRenderDrawColor( mRenderer, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( mRenderer, &frame );
    }

    void Renderer::drawScaledText( float centerX, float y, int scale, const std::string& text, SDL_Color color )
    {
        const float factor = static_cast<float>( scale );
        const float width  = static_cast<float>( text.size() ) * kGlyphSize * factor;
        SDL_SetRenderScale( mRenderer, mScale * factor, mScale * factor );
        drawText( std::round( ( centerX - width * 0.5F ) / factor ), y / factor, text, color );
        SDL_SetRenderScale( mRenderer, mScale, mScale );
    }

    void Renderer::drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight )
    {
        const UiRect& window  = screen.windowRect();
        const float   centerX = window.mX + window.mWidth * 0.5F;
        drawMenuWindow( window, state.mOptions.mHomeworldType, screenWidth, screenHeight );

        for( const StartOptionRow& row : screen.rows() )
        {
            const std::string name  = optionName( row.mOption );
            const float       textY = row.mRect.mY + ( row.mRect.mHeight - 2.0F * kGlyphSize ) * 0.5F;
            drawScaledText( row.mRect.mX + static_cast<float>( name.size() ) * kGlyphSize, textY, 2, name, kLabelColor );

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
            drawScaledText( ( left + right ) * 0.5F, textY, 2, optionValue( state.mOptions, row.mOption ), kTextColor );
        }

        for( const StartButton& button : screen.buttons() )
        {
            const bool      hovered = state.mHoveredButton && state.mHoveredButton->isSameAs( button );
            const SDL_FRect rect{ button.mRect.mX, button.mRect.mY, button.mRect.mWidth, button.mRect.mHeight };
            if( button.mAction == StartAction::ChangeOption )
            {
                SDL_Texture* arrow = button.mDirection < 0 ? ( hovered ? mInterface.mArrowLeftHover : mInterface.mArrowLeft )
                                                           : ( hovered ? mInterface.mArrowRightHover : mInterface.mArrowRight );
                SDL_RenderTexture( mRenderer, arrow, nullptr, &rect );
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
            }
            const bool confirming = state.mConfirming == button.mAction;
            const bool small      = button.mAction == StartAction::RandomSeed || button.mAction == StartAction::ToggleFullscreen;
            drawMenuButton( button.mRect, confirming ? "Sure?" : text, small ? 1 : 2, hovered, confirming ? kWarningColor : kTextColor );
        }

        const float hintY = window.mY + window.mHeight - 142.0F;
        if( !state.mError.empty() )
            drawScaledText( centerX, hintY, 1, state.mError, kWarningColor );
        else if( state.mConfirming )
            drawScaledText( centerX, hintY, 1, "The running match will be lost unless you save it. Click again to confirm.", kNoticeColor );
        else if( state.mHoveredOption )
            drawScaledText( centerX, hintY, 1, optionDescription( state.mOptions, *state.mHoveredOption ), kLabelColor );
        SDL_RenderPresent( mRenderer );
    }

} // namespace gm
