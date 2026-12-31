#pragma once

// library includes
#include <optional>
#include <vector>

// project includes
#include "ui/BottomPanel.hpp"

namespace gm
{

    enum class ResultAction
    {
        Continue, // Go on with the match, as a spectator after a defeat.
        MainMenu,
    };

    struct ResultButton
    {
        ResultAction mAction;
        UiRect       mRect;
    };

    // Geometry and hit-testing of the window that announces the end of a match.
    class ResultScreen
    {
     public:
        const std::vector<ResultButton>& buttons() const
        {
            return mButtons;
        }
        std::optional<ResultAction> hitTest( float screenX, float screenY ) const;
        void                        layout( int screenWidth, int screenHeight );
        const UiRect&               windowRect() const
        {
            return mWindowRect;
        }

     private:
        std::vector<ResultButton> mButtons;
        UiRect                    mWindowRect{};
    };

} // namespace gm
