// library includes
#include <cmath>

// project includes
#include "ui/ResultScreen.hpp"

namespace gm
{
    namespace
    {

        constexpr float kWindowWidth  = 540.0F;
        constexpr float kWindowHeight = 210.0F;
        constexpr float kPadding      = 20.0F;
        constexpr float kButtonHeight = 40.0F;

    } // namespace

    std::optional<ResultAction> ResultScreen::hitTest( float screenX, float screenY ) const
    {
        for( const ResultButton& button : mButtons )
        {
            const UiRect& rect = button.mRect;
            if( screenX >= rect.mX && screenX < rect.mX + rect.mWidth && screenY >= rect.mY && screenY < rect.mY + rect.mHeight )
                return button.mAction;
        }
        return std::nullopt;
    }

    void ResultScreen::layout( int screenWidth, int screenHeight )
    {
        mWindowRect = { std::round( ( static_cast<float>( screenWidth ) - kWindowWidth ) * 0.5F ),
                        std::round( ( static_cast<float>( screenHeight ) - kWindowHeight ) * 0.5F ), kWindowWidth, kWindowHeight };

        const float width = ( kWindowWidth - 3.0F * kPadding ) * 0.5F;
        const float y     = mWindowRect.mY + kWindowHeight - kPadding - kButtonHeight;
        mButtons          = {
            { ResultAction::Continue, { mWindowRect.mX + kPadding, y, width, kButtonHeight } },
            { ResultAction::MainMenu, { mWindowRect.mX + 2.0F * kPadding + width, y, width, kButtonHeight } },
        };
    }

} // namespace gm
