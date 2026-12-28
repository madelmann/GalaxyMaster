// library includes
#include <algorithm>
#include <array>
#include <cmath>

// project includes
#include "ui/StartScreen.hpp"

namespace gm
{
    namespace
    {

        constexpr float kWindowWidth   = 620.0F;
        constexpr float kWindowHeight  = 390.0F;
        constexpr float kTitleHeight   = 90.0F; // Space above the window.
        constexpr float kPadding       = 20.0F;
        constexpr float kRowHeight     = 44.0F;
        constexpr float kArrowWidth    = 20.0F;
        constexpr float kArrowHeight   = 40.0F;
        constexpr float kValueLeft     = 230.0F; // Left arrow, relative to the window.
        constexpr float kValueRight    = 480.0F; // End of the right arrow.
        constexpr float kActionHeight  = 40.0F;
        constexpr float kActionSpacing = 12.0F;

        constexpr std::array<StartOption, 5> kOptions{
            StartOption::Homeworld, StartOption::Opponents, StartOption::GalaxySize, StartOption::Credits, StartOption::Seed,
        };

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
        }

        // Steps through an enumeration with count values and wraps around.
        template <typename T>
        T cycled( T value, int direction, int count )
        {
            return static_cast<T>( ( static_cast<int>( value ) + direction + count ) % count );
        }

    } // namespace

    void changeOption( MatchOptions& options, StartOption option, int direction )
    {
        switch( option )
        {
            case StartOption::Homeworld:
                options.homeworldType = cycled( options.homeworldType, direction, static_cast<int>( kPlanetBiomeCount ) );
                break;
            case StartOption::Opponents: options.opponents = cycled( options.opponents, direction, kMaxOpponents + 1 ); break;
            case StartOption::GalaxySize: options.galaxySize = cycled( options.galaxySize, direction, 3 ); break;
            case StartOption::Credits: options.startingCredits = cycled( options.startingCredits, direction, 3 ); break;
            case StartOption::Seed:
                // Seeds run from 1 to the maximum and wrap around.
                if( direction < 0 )
                    options.galaxySeed = options.galaxySeed <= 1 ? kMaxGalaxySeed : options.galaxySeed - 1;
                else
                    options.galaxySeed = options.galaxySeed >= kMaxGalaxySeed ? 1 : options.galaxySeed + 1;
                break;
        }
    }

    std::string optionName( StartOption option )
    {
        switch( option )
        {
            case StartOption::Homeworld: return "Homeworld";
            case StartOption::Opponents: return "Opponents";
            case StartOption::GalaxySize: return "Galaxy";
            case StartOption::Credits: return "Credits";
            case StartOption::Seed: return "Seed";
        }
        return {};
    }

    std::string optionValue( const MatchOptions& options, StartOption option )
    {
        switch( option )
        {
            case StartOption::Homeworld: return planetTypeName( options.homeworldType );
            case StartOption::Opponents: return options.opponents == 0 ? "None" : std::to_string( options.opponents );
            case StartOption::GalaxySize:
                switch( options.galaxySize )
                {
                    case GalaxySize::Small: return "Small";
                    case GalaxySize::Medium: return "Medium";
                    case GalaxySize::Large: return "Large";
                }
                break;
            case StartOption::Credits: return std::to_string( std::lround( creditAmount( options.startingCredits ) ) );
            case StartOption::Seed: return std::to_string( options.galaxySeed );
        }
        return {};
    }

    std::string optionDescription( StartOption option )
    {
        switch( option )
        {
            case StartOption::Homeworld: return "Your species' home biome. It decides which planets suit your colonies.";
            case StartOption::Opponents: return "Computer players, each with a different home biome.";
            case StartOption::GalaxySize:
                return "Small has " + std::to_string( planetCount( GalaxySize::Small ) ) + " planets, medium "
                       + std::to_string( planetCount( GalaxySize::Medium ) ) + " and large "
                       + std::to_string( planetCount( GalaxySize::Large ) ) + ".";
            case StartOption::Credits: return "Starting credits for every player.";
            case StartOption::Seed: return "The same seed and settings always create the same galaxy.";
        }
        return {};
    }

    void StartScreen::layout( int screenWidth, int screenHeight, bool matchRunning )
    {
        const float width  = static_cast<float>( screenWidth );
        const float height = static_cast<float>( screenHeight );
        const float top    = std::max( ( height - kWindowHeight - kTitleHeight ) * 0.5F, 0.0F ) + kTitleHeight;
        windowRect_        = { std::round( ( width - kWindowWidth ) * 0.5F ), std::round( top ), kWindowWidth, kWindowHeight };

        rows_.clear();
        buttons_.clear();
        float y = windowRect_.y + kPadding;
        for( StartOption option : kOptions )
        {
            rows_.push_back( { option, { windowRect_.x + kPadding, y, kWindowWidth - 2.0F * kPadding, kRowHeight } } );
            const float arrowY = y + ( kRowHeight - kArrowHeight ) * 0.5F;
            buttons_.push_back(
            { StartAction::ChangeOption, { windowRect_.x + kValueLeft, arrowY, kArrowWidth, kArrowHeight }, option, -1 } );
            buttons_.push_back(
            { StartAction::ChangeOption, { windowRect_.x + kValueRight - kArrowWidth, arrowY, kArrowWidth, kArrowHeight }, option, 1 } );
            if( option == StartOption::Seed )
            {
                buttons_.push_back( { StartAction::RandomSeed, { windowRect_.x + kValueRight + 16.0F, y + 10.0F, 88.0F, 24.0F } } );
            }
            y += kRowHeight;
        }

        std::vector<StartAction> actions;
        if( matchRunning )
            actions.push_back( StartAction::ContinueMatch );
        actions.push_back( StartAction::NewMatch );
        actions.push_back( StartAction::Quit );
        const float count       = static_cast<float>( actions.size() );
        const float actionWidth = ( kWindowWidth - 2.0F * kPadding - kActionSpacing * ( count - 1.0F ) ) / count;
        float       x           = windowRect_.x + kPadding;
        for( StartAction action : actions )
        {
            buttons_.push_back( { action, { x, windowRect_.y + kWindowHeight - kPadding - kActionHeight, actionWidth, kActionHeight } } );
            x += actionWidth + kActionSpacing;
        }
    }

    std::optional<StartButton> StartScreen::hitTest( float screenX, float screenY ) const
    {
        for( const StartButton& button : buttons_ )
        {
            if( contains( button.rect, screenX, screenY ) )
                return button;
        }
        return std::nullopt;
    }

    std::optional<StartOption> StartScreen::optionAt( float screenX, float screenY ) const
    {
        for( const StartOptionRow& row : rows_ )
        {
            if( contains( row.rect, screenX, screenY ) )
                return row.option;
        }
        return std::nullopt;
    }

} // namespace gm
