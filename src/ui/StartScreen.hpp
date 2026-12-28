#pragma once

// library includes
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/MatchSetup.hpp"
#include "ui/BottomPanel.hpp"

namespace gm
{

    enum class StartOption
    {
        Homeworld,
        Opponents,
        GalaxySize,
        Credits,
        Seed,
    };

    enum class StartAction
    {
        ChangeOption,
        RandomSeed,
        ContinueMatch,
        NewMatch,
        Quit,
    };

    struct StartButton
    {
        StartAction action;
        UiRect      rect;
        StartOption option{ StartOption::Homeworld }; // For ChangeOption.
        int         direction{ 0 };                   // For ChangeOption: -1 or 1.

        bool isSameAs( const StartButton& other ) const
        {
            return action == other.action && option == other.option && direction == other.direction;
        }
    };

    struct StartOptionRow
    {
        StartOption option;
        UiRect      rect;
    };

    struct StartScreenState
    {
        MatchOptions               options;
        std::optional<StartButton> hoveredButton;
        std::optional<StartOption> hoveredOption;
        // Leaving a running match needs a second click on the same button.
        std::optional<StartAction> confirming;
        bool                       matchRunning{ false };
        std::string                error;
    };

    void        changeOption( MatchOptions& options, StartOption option, int direction );
    std::string optionName( StartOption option );
    std::string optionValue( const MatchOptions& options, StartOption option );
    std::string optionDescription( StartOption option );

    // Geometry and hit-testing of the start screen.
    class StartScreen
    {
     public:
        void                       layout( int screenWidth, int screenHeight, bool matchRunning );
        std::optional<StartButton> hitTest( float screenX, float screenY ) const;
        std::optional<StartOption> optionAt( float screenX, float screenY ) const;

        const UiRect& windowRect() const
        {
            return windowRect_;
        }
        const std::vector<StartOptionRow>& rows() const
        {
            return rows_;
        }
        const std::vector<StartButton>& buttons() const
        {
            return buttons_;
        }

     private:
        UiRect                      windowRect_{};
        std::vector<StartOptionRow> rows_;
        std::vector<StartButton>    buttons_;
    };

} // namespace gm
