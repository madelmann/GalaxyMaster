// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "ui/SaveScreen.hpp"

namespace gm
{
    namespace
    {

        constexpr float kWindowWidth  = 620.0F;
        constexpr float kWindowHeight = 486.0F; // Like the start screen, which it replaces.
        constexpr float kTitleHeight  = 90.0F;  // Space above the window.
        constexpr float kPadding      = 20.0F;
        constexpr float kHeadingSpace = 36.0F;
        constexpr float kRowHeight    = 44.0F;
        constexpr float kRowSpacing   = 5.0F;
        constexpr float kBackWidth    = 185.0F;
        constexpr float kBackHeight   = 40.0F;

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.mX && x < rect.mX + rect.mWidth && y >= rect.mY && y < rect.mY + rect.mHeight;
        }

        std::string counted( std::uint32_t count, const std::string& noun )
        {
            return std::to_string( count ) + " " + noun + ( count == 1 ? "" : "s" );
        }

    } // namespace

    bool canChoose( SaveScreenMode mode, const SaveSlot& slot )
    {
        return mode == SaveScreenMode::Load ? slot.mSummary.has_value() : slot.mIndex != kAutosaveSlot && slot.mIndex != kQuicksaveSlot;
    }

    bool SaveScreen::isOnBack( float screenX, float screenY ) const
    {
        return contains( mBackRect, screenX, screenY );
    }

    void SaveScreen::layout( int screenWidth, int screenHeight )
    {
        const float width  = static_cast<float>( screenWidth );
        const float height = static_cast<float>( screenHeight );
        const float top    = std::max( ( height - kWindowHeight - kTitleHeight ) * 0.5F, 0.0F ) + kTitleHeight;
        mWindowRect        = { std::round( ( width - kWindowWidth ) * 0.5F ), std::round( top ), kWindowWidth, kWindowHeight };

        mRows.clear();
        float            y = mWindowRect.mY + kPadding + kHeadingSpace;
        std::vector<int> slots{ kAutosaveSlot, kQuicksaveSlot };
        for( int slot = 0; slot < kSaveSlots; ++slot )
        {
            if( slot != kAutosaveSlot && slot != kQuicksaveSlot )
                slots.push_back( slot );
        }
        for( const int slot : slots )
        {
            mRows.push_back( { slot, { mWindowRect.mX + kPadding, y, kWindowWidth - 2.0F * kPadding, kRowHeight } } );
            y += kRowHeight + kRowSpacing;
        }
        mBackRect = { mWindowRect.mX + ( kWindowWidth - kBackWidth ) * 0.5F, mWindowRect.mY + kWindowHeight - kPadding - kBackHeight,
                      kBackWidth, kBackHeight };
    }

    std::optional<int> SaveScreen::slotAt( float screenX, float screenY ) const
    {
        for( const SaveSlotRow& row : mRows )
        {
            if( contains( row.mRect, screenX, screenY ) )
                return row.mSlot;
        }
        return std::nullopt;
    }

    std::string slotDescription( const SaveSlot& slot )
    {
        if( !slot.mSummary )
            return slot.isEmpty() ? "Empty" : slot.mError;
        const auto minutes = static_cast<std::uint32_t>( std::max( slot.mSummary->mElapsedSeconds, 0.0 ) / 60.0 );
        return std::string( planetTypeName( slot.mSummary->mHomeworldType ) ) + ", " + counted( minutes, "minute" ) + ", "
               + counted( slot.mSummary->mPlanets, "planet" ) + ", " + counted( slot.mSummary->mOpponents, "opponent" );
    }

    std::string slotName( int slot )
    {
        return slot == kAutosaveSlot ? "Autosave" : slot == kQuicksaveSlot ? "Quicksave" : "Slot " + std::to_string( slot );
    }

} // namespace gm
