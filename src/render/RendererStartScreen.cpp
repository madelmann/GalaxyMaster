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

    void Renderer::drawScaledText( float centerX, float y, int scale, const std::string& text, SDL_Color color )
    {
        const float factor = static_cast<float>( scale );
        const float width  = static_cast<float>( text.size() ) * kGlyphSize * factor;
        SDL_SetRenderScale( renderer_, factor, factor );
        drawText( std::round( ( centerX - width * 0.5F ) / factor ), y / factor, text, color );
        SDL_SetRenderScale( renderer_, 1.0F, 1.0F );
    }

    void Renderer::drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight )
    {
        SDL_SetRenderDrawColor( renderer_, 5, 8, 20, 255 );
        SDL_RenderClear( renderer_ );
        Camera starCamera;
        starCamera.screenWidth  = screenWidth;
        starCamera.screenHeight = screenHeight;
        drawStars( starCamera );

        const UiRect& window  = screen.windowRect();
        const float   centerX = window.x + window.width * 0.5F;

        // The chosen homeworld rises behind the window.
        const std::size_t imageIndex   = static_cast<std::size_t>( state.options.homeworldType );
        const float       planetHeight = window.height * 1.25F;
        const float       planetWidth  = planetHeight * planetImageAspect_[ imageIndex ];
        const SDL_FRect planet{ window.x + window.width - planetWidth * 0.55F, window.y - planetHeight * 0.2F, planetWidth, planetHeight };
        SDL_RenderTexture( renderer_, planetImages_[ imageIndex ], nullptr, &planet );

        drawScaledText( centerX, window.y - 62.0F, 5, "GALAXY MASTER", kTextColor );

        const SDL_FRect frame{ window.x, window.y, window.width, window.height };
        SDL_SetRenderDrawBlendMode( renderer_, SDL_BLENDMODE_BLEND );
        SDL_SetRenderDrawColor( renderer_, 12, 14, 34, 225 );
        SDL_RenderFillRect( renderer_, &frame );
        SDL_SetRenderDrawBlendMode( renderer_, SDL_BLENDMODE_NONE );
        SDL_SetRenderDrawColor( renderer_, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( renderer_, &frame );

        for( const StartOptionRow& row : screen.rows() )
        {
            const std::string name  = optionName( row.option );
            const float       textY = row.rect.y + ( row.rect.height - 2.0F * kGlyphSize ) * 0.5F;
            drawScaledText( row.rect.x + static_cast<float>( name.size() ) * kGlyphSize, textY, 2, name, kLabelColor );

            // The value is centred between the row's two arrows.
            float left  = 0.0F;
            float right = 0.0F;
            for( const StartButton& button : screen.buttons() )
            {
                if( button.action != StartAction::ChangeOption || button.option != row.option )
                    continue;
                if( button.direction < 0 )
                    left = button.rect.x + button.rect.width;
                else
                    right = button.rect.x;
            }
            drawScaledText( ( left + right ) * 0.5F, textY, 2, optionValue( state.options, row.option ), kTextColor );
        }

        for( const StartButton& button : screen.buttons() )
        {
            const bool      hovered = state.hoveredButton && state.hoveredButton->isSameAs( button );
            const SDL_FRect rect{ button.rect.x, button.rect.y, button.rect.width, button.rect.height };
            if( button.action == StartAction::ChangeOption )
            {
                SDL_Texture* arrow = button.direction < 0 ? ( hovered ? interface_.arrowLeftHover : interface_.arrowLeft )
                                                          : ( hovered ? interface_.arrowRightHover : interface_.arrowRight );
                SDL_RenderTexture( renderer_, arrow, nullptr, &rect );
                continue;
            }

            if( hovered )
                SDL_SetRenderDrawColor( renderer_, 60, 75, 150, 255 );
            else
                SDL_SetRenderDrawColor( renderer_, 30, 36, 72, 255 );
            SDL_RenderFillRect( renderer_, &rect );
            SDL_SetRenderDrawColor( renderer_, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
            SDL_RenderRect( renderer_, &rect );

            std::string text;
            switch( button.action )
            {
                case StartAction::ChangeOption: break;
                case StartAction::RandomSeed: text = "Random"; break;
                case StartAction::ContinueMatch: text = "Continue"; break;
                case StartAction::NewMatch: text = "New game"; break;
                case StartAction::Quit: text = "Quit"; break;
            }
            const bool confirming = state.confirming == button.action;
            const int  scale      = button.action == StartAction::RandomSeed ? 1 : 2;
            drawScaledText( rect.x + rect.w * 0.5F, rect.y + ( rect.h - kGlyphSize * static_cast<float>( scale ) ) * 0.5F, scale,
                            confirming ? "Sure?" : text, confirming ? kWarningColor : kTextColor );
        }

        const float hintY = window.y + window.height - 90.0F;
        if( !state.error.empty() )
            drawScaledText( centerX, hintY, 1, state.error, kWarningColor );
        else if( state.confirming )
            drawScaledText( centerX, hintY, 1, "The running match will be lost. Click again to confirm.", kNoticeColor );
        else if( state.hoveredOption )
            drawScaledText( centerX, hintY, 1, optionDescription( *state.hoveredOption ), kLabelColor );
        SDL_RenderPresent( renderer_ );
    }

} // namespace gm
