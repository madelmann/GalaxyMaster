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
        Behaviour,
        Difficulty,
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
        SaveMatch,
        LoadMatch,
        Options,
        Multiplayer, // Cannot be chosen yet.
    };

    struct StartButton
    {
        StartAction mAction;
        UiRect      mRect;
        StartOption mOption{ StartOption::Homeworld }; // For ChangeOption.
        int         mDirection{ 0 };                   // For ChangeOption: -1 or 1.

        bool isSameAs( const StartButton& other ) const
        {
            return mAction == other.mAction && mOption == other.mOption && mDirection == other.mDirection;
        }
    };

    struct StartOptionRow
    {
        StartOption mOption;
        UiRect      mRect;
    };

    struct StartScreenState
    {
        MatchOptions               mOptions;
        std::optional<StartButton> mHoveredButton;
        std::optional<StartOption> mHoveredOption;
        // Leaving a running match needs a second click on the same button.
        std::optional<StartAction> mConfirming;
        bool                       mMatchRunning{ false };
        std::string                mError;
    };

    bool        isLocked( StartAction action );
    void        changeOption( MatchOptions& options, StartOption option, int direction );
    std::string optionName( StartOption option );
    std::string optionValue( const MatchOptions& options, StartOption option );
    std::string optionDescription( const MatchOptions& options, StartOption option );

    // Geometry and hit-testing of the start screen.
    class StartScreen
    {
     public:
        // --- Geometry ---
        const std::vector<StartButton>& buttons() const
        {
            return mButtons;
        }
        void                               layout( int screenWidth, int screenHeight, bool matchRunning );
        const std::vector<StartOptionRow>& rows() const
        {
            return mRows;
        }
        const UiRect& windowRect() const
        {
            return mWindowRect;
        }
        // Where the window is at this screen size. The other menus keep the background that
        // belongs to it, so that nothing behind them moves.
        static UiRect windowRectAt( int screenWidth, int screenHeight );

        // --- Hit-testing ---
        std::optional<StartButton> hitTest( float screenX, float screenY ) const;
        std::optional<StartOption> optionAt( float screenX, float screenY ) const;

     private:
        // One row of buttons that share the width of the window.
        void layoutActions( const std::vector<StartAction>& actions, float y );

        std::vector<StartButton>    mButtons;
        std::vector<StartOptionRow> mRows;
        UiRect                      mWindowRect{};
    };

} // namespace gm
