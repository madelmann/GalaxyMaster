#pragma once

// library includes
#include <SDL3/SDL.h>

// The colours and text sizes of the interface and of the menus.
namespace gm
{

    // --- Texts ---
    inline constexpr SDL_Color kTextColor{ 230, 240, 247, 255 };
    inline constexpr SDL_Color kLabelColor{ 139, 166, 186, 255 };
    inline constexpr SDL_Color kDisabledColor{ 104, 128, 148, 255 };
    inline constexpr SDL_Color kOwnColor{ 127, 224, 160, 255 };
    inline constexpr SDL_Color kWarningColor{ 255, 110, 92, 255 };
    inline constexpr SDL_Color kNoticeColor{ 255, 178, 92, 255 };
    inline constexpr SDL_Color kFriendColor{ 105, 190, 255, 255 };

    // --- Shapes ---
    inline constexpr SDL_Color kAccentColor{ 95, 201, 232, 255 }; // Icons and what can be chosen.
    inline constexpr SDL_Color kPanelColor{ 12, 23, 36, 255 };
    inline constexpr SDL_Color kPanelLineColor{ 44, 74, 99, 255 };
    inline constexpr SDL_Color kButtonColor{ 23, 50, 74, 255 };
    inline constexpr SDL_Color kButtonHoverColor{ 38, 82, 116, 255 };
    inline constexpr SDL_Color kButtonMutedColor{ 15, 30, 45, 255 };
    inline constexpr SDL_Color kButtonLineColor{ 58, 101, 133, 255 };
    inline constexpr SDL_Color kEmphasisColor{ 255, 154, 61, 255 }; // Asks for the player's attention.
    inline constexpr SDL_Color kEmphasisHoverColor{ 255, 184, 112, 255 };
    inline constexpr SDL_Color kEmphasisTextColor{ 27, 18, 6, 255 };

    // --- Text sizes ---
    enum class TextSize
    {
        Small,
        Normal,
        Large, // Buttons and rows of the menus.
        Title,
    };

    // The size of the font in pixels.
    constexpr float fontSize( TextSize size )
    {
        switch( size )
        {
            case TextSize::Small: return 11.0F;
            case TextSize::Normal: return 13.0F;
            case TextSize::Large: return 21.0F;
            case TextSize::Title: return 46.0F;
        }
        return 0.0F;
    }

    // The height that the layout reserves for a line. The capital letters stand in its middle.
    constexpr float textHeight( TextSize size )
    {
        switch( size )
        {
            case TextSize::Small:
            case TextSize::Normal: return 8.0F;
            case TextSize::Large: return 16.0F;
            case TextSize::Title: return 40.0F;
        }
        return 0.0F;
    }

} // namespace gm
