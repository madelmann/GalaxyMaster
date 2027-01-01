// library includes
#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

// project includes
#include "render/Renderer.hpp"

namespace gm
{
    namespace
    {


        constexpr float kDetailsLeft = 170.0F; // Relative to the row.

        // In the player's time zone, or empty if it is unknown.
        std::string dateText( std::int64_t secondsSince1970 )
        {
            SDL_DateTime date{};
            if( !SDL_TimeToDateTime( SDL_SECONDS_TO_NS( secondsSince1970 ), &date, true ) )
                return {};
            std::array<char, 64> text{};
            std::snprintf( text.data(), text.size(), "%04d-%02d-%02d %02d:%02d", date.year, date.month, date.day, date.hour, date.minute );
            return text.data();
        }

    } // namespace

    void Renderer::drawSaveScreen( const SaveScreen& screen, const SaveScreenState& state, PlanetType planetType, int screenWidth,
                                   int screenHeight )
    {
        const UiRect& window  = screen.windowRect();
        const float   centerX = window.mX + window.mWidth * 0.5F;
        drawMenuWindow( window, planetType, screenWidth, screenHeight );
        drawMenuTitle( window );
        const bool isSaving = state.mMode == SaveScreenMode::Save;
        drawCenteredText( centerX, window.mY + 24.0F, isSaving ? "Save the match" : "Load a match", kTextColor, TextSize::Large );

        for( const SaveSlotRow& row : screen.rows() )
        {
            if( static_cast<std::size_t>( row.mSlot ) >= state.mSlots.size() )
                continue;
            const SaveSlot& slot       = state.mSlots[ static_cast<std::size_t>( row.mSlot ) ];
            const bool      enabled    = canChoose( state.mMode, slot );
            const bool      confirming = state.mConfirmingSlot == row.mSlot;
            drawMenuButton( row.mRect, "", TextSize::Normal, enabled && state.mHoveredSlot == row.mSlot, kTextColor );

            const std::string name = confirming ? "Sure?" : slotName( row.mSlot );
            drawText( row.mRect.mX + 12.0F, row.mRect.mY + ( row.mRect.mHeight - textHeight( TextSize::Large ) ) * 0.5F, name,
                      confirming ? kWarningColor
                      : enabled  ? kTextColor
                                 : kDisabledColor,
                      TextSize::Large );
            const float left = row.mRect.mX + kDetailsLeft;
            const float y    = row.mRect.mY + ( slot.mSummary ? 10.0F : ( row.mRect.mHeight - textHeight( TextSize::Normal ) ) * 0.5F );
            drawText( left, y, slotDescription( slot ), !slot.mError.empty() ? kWarningColor : enabled ? kTextColor : kDisabledColor );
            if( slot.mSummary )
                drawText( left, y + 16.0F, dateText( slot.mSummary->mSavedAt ), kLabelColor );
        }

        const float messageY = screen.backRect().mY - 18.0F;
        if( state.mConfirmingSlot )
            drawCenteredText( centerX, messageY,
                              isSaving ? "This slot will be overwritten. Click again to confirm."
                                       : "The running match will be lost. Click again to confirm.",
                              kNoticeColor );
        else if( !state.mMessage.empty() )
            drawCenteredText( centerX, messageY, state.mMessage, state.mIsError ? kWarningColor : kNoticeColor );
        drawMenuButton( screen.backRect(), "Back", TextSize::Large, state.mBackHovered, kTextColor );
        SDL_RenderPresent( mRenderer );
    }

} // namespace gm
