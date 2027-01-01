// library includes
#include <algorithm>
#include <array>
#include <cmath>

// project includes
#include "core/Economy.hpp"
#include "ui/StartScreen.hpp"

namespace gm
{
    namespace
    {

        constexpr float kWindowWidth   = 620.0F;
        constexpr float kWindowHeight  = 502.0F;
        constexpr float kTitleHeight   = 90.0F; // Space above the window.
        constexpr float kPadding       = 20.0F;
        constexpr float kRowHeight     = 40.0F;
        constexpr float kArrowWidth    = 20.0F;
        constexpr float kArrowHeight   = 40.0F;
        constexpr float kValueLeft     = 230.0F; // Left arrow, relative to the window.
        constexpr float kValueRight    = 480.0F; // End of the right arrow.
        constexpr float kActionHeight  = 40.0F;
        constexpr float kActionSpacing = 12.0F;

        constexpr std::array<StartOption, 7> kOptions{
            StartOption::Homeworld,  StartOption::Opponents, StartOption::Behaviour, StartOption::Difficulty,
            StartOption::GalaxySize, StartOption::Credits,   StartOption::Seed,
        };

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.mX && x < rect.mX + rect.mWidth && y >= rect.mY && y < rect.mY + rect.mHeight;
        }

        // Steps through an enumeration with count values and wraps around.
        template <typename T>
        T cycled( T value, int direction, int count )
        {
            return static_cast<T>( ( static_cast<int>( value ) + direction + count ) % count );
        }

        // The strengths and weaknesses of the species that lives there.
        std::string homeworldDescription( PlanetType type )
        {
            const economy::PlanetYield traits = economy::speciesTraits( { planetTypeName( type ), type } );
            std::string                text;
            const auto                 add = [ &text ]( const std::string& name, double factor ) {
                const int change = static_cast<int>( std::lround( ( factor - 1.0 ) * 100.0 ) );
                if( change != 0 )
                    text += ( text.empty() ? "" : ", " ) + name + ( change > 0 ? " +" : " " ) + std::to_string( change ) + "%";
            };
            add( "Industry", traits.mIndustry );
            add( "Research", traits.mResearch );
            add( "Credits", traits.mCredits );
            switch( type )
            {
                case PlanetType::Thea: return text + ". Its planets have special sites of every kind.";
                case PlanetType::Desert: return text + ". Its planets have many crystal fields for research.";
                case PlanetType::Vulcanic: return text + ". Its planets have many ore veins, but no crystal fields.";
                case PlanetType::Ice: return text + ". Its planets have many power sources.";
            }
            return text;
        }

    } // namespace

    void changeOption( MatchOptions& options, StartOption option, int direction )
    {
        switch( option )
        {
            case StartOption::Homeworld:
                options.mHomeworldType = cycled( options.mHomeworldType, direction, static_cast<int>( kPlanetBiomeCount ) );
                break;
            case StartOption::Opponents: options.mOpponents = cycled( options.mOpponents, direction, kMaxOpponents + 1 ); break;
            case StartOption::Behaviour: {
                // Mixed comes before the profiles.
                const int choice = cycled( options.mOpponentProfile ? static_cast<int>( *options.mOpponentProfile ) + 1 : 0, direction,
                                           kOpponentProfileCount + 1 );
                options.mOpponentProfile = choice == 0 ? std::nullopt : std::optional( static_cast<AIProfile>( choice - 1 ) );
                break;
            }
            case StartOption::Difficulty: options.mDifficulty = cycled( options.mDifficulty, direction, kDifficultyCount ); break;
            case StartOption::GalaxySize: options.mGalaxySize = cycled( options.mGalaxySize, direction, 3 ); break;
            case StartOption::Credits: options.mStartingCredits = cycled( options.mStartingCredits, direction, 3 ); break;
            case StartOption::Seed:
                // Seeds run from 1 to the maximum and wrap around.
                if( direction < 0 )
                    options.mGalaxySeed = options.mGalaxySeed <= 1 ? kMaxGalaxySeed : options.mGalaxySeed - 1;
                else
                    options.mGalaxySeed = options.mGalaxySeed >= kMaxGalaxySeed ? 1 : options.mGalaxySeed + 1;
                break;
        }
    }

    bool isLocked( StartAction action )
    {
        return action == StartAction::Multiplayer;
    }

    std::string optionDescription( const MatchOptions& options, StartOption option )
    {
        switch( option )
        {
            case StartOption::Homeworld: return homeworldDescription( options.mHomeworldType );
            case StartOption::Opponents: return "Computer players, each with a different home biome.";
            case StartOption::Behaviour: return "Settlers only fight back, defenders fortify, conquerors attack.";
            case StartOption::Difficulty: return "How early and how strongly opponents attack, and how they adapt.";
            case StartOption::GalaxySize:
                return "Small has " + std::to_string( planetCount( GalaxySize::Small ) ) + " planets, medium "
                       + std::to_string( planetCount( GalaxySize::Medium ) ) + " and large "
                       + std::to_string( planetCount( GalaxySize::Large ) ) + ".";
            case StartOption::Credits: return "Starting credits for every player.";
            case StartOption::Seed: return "The same seed and settings always create the same galaxy.";
        }
        return {};
    }

    std::string optionName( StartOption option )
    {
        switch( option )
        {
            case StartOption::Homeworld: return "Homeworld";
            case StartOption::Opponents: return "Opponents";
            case StartOption::Behaviour: return "Behaviour";
            case StartOption::Difficulty: return "Difficulty";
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
            case StartOption::Homeworld: return planetTypeName( options.mHomeworldType );
            case StartOption::Opponents: return options.mOpponents == 0 ? "None" : std::to_string( options.mOpponents );
            case StartOption::Behaviour:
                if( !options.mOpponentProfile )
                    return "Mixed";
                switch( *options.mOpponentProfile )
                {
                    case AIProfile::Settler: return "Settlers";
                    case AIProfile::Defender: return "Defenders";
                    case AIProfile::Conqueror: return "Conquerors";
                    case AIProfile::Neutral: break;
                }
                break;
            case StartOption::Difficulty:
                switch( options.mDifficulty )
                {
                    case Difficulty::Easy: return "Easy";
                    case Difficulty::Normal: return "Normal";
                    case Difficulty::Hard: return "Hard";
                }
                break;
            case StartOption::GalaxySize:
                switch( options.mGalaxySize )
                {
                    case GalaxySize::Small: return "Small";
                    case GalaxySize::Medium: return "Medium";
                    case GalaxySize::Large: return "Large";
                }
                break;
            case StartOption::Credits: return std::to_string( std::lround( creditAmount( options.mStartingCredits ) ) );
            case StartOption::Seed: return std::to_string( options.mGalaxySeed );
        }
        return {};
    }

    std::optional<StartButton> StartScreen::hitTest( float screenX, float screenY ) const
    {
        for( const StartButton& button : mButtons )
        {
            if( !isLocked( button.mAction ) && contains( button.mRect, screenX, screenY ) )
                return button;
        }
        return std::nullopt;
    }

    void StartScreen::layout( int screenWidth, int screenHeight, bool matchRunning )
    {
        mWindowRect = windowRectAt( screenWidth, screenHeight );

        mRows.clear();
        mButtons.clear();
        float y = mWindowRect.mY + kPadding;
        for( StartOption option : kOptions )
        {
            mRows.push_back( { option, { mWindowRect.mX + kPadding, y, kWindowWidth - 2.0F * kPadding, kRowHeight } } );
            const float arrowY = y + ( kRowHeight - kArrowHeight ) * 0.5F;
            mButtons.push_back(
            { StartAction::ChangeOption, { mWindowRect.mX + kValueLeft, arrowY, kArrowWidth, kArrowHeight }, option, -1 } );
            mButtons.push_back(
            { StartAction::ChangeOption, { mWindowRect.mX + kValueRight - kArrowWidth, arrowY, kArrowWidth, kArrowHeight }, option, 1 } );
            if( option == StartOption::Seed )
            {
                mButtons.push_back( { StartAction::RandomSeed, { mWindowRect.mX + kValueRight + 16.0F, y + 10.0F, 88.0F, 24.0F } } );
            }
            y += kRowHeight;
        }

        std::vector<StartAction> actions{ StartAction::NewMatch, StartAction::Multiplayer };
        std::vector<StartAction> saveActions{ StartAction::LoadMatch, StartAction::Options, StartAction::Quit };
        if( matchRunning )
        {
            actions.insert( actions.begin(), StartAction::ContinueMatch );
            saveActions.insert( saveActions.begin(), StartAction::SaveMatch );
        }
        const float bottom = mWindowRect.mY + kWindowHeight - kPadding - kActionHeight;
        layoutActions( actions, bottom - kActionHeight - kActionSpacing );
        layoutActions( saveActions, bottom );
    }

    void StartScreen::layoutActions( const std::vector<StartAction>& actions, float y )
    {
        const float count       = static_cast<float>( actions.size() );
        const float actionWidth = ( kWindowWidth - 2.0F * kPadding - kActionSpacing * ( count - 1.0F ) ) / count;
        float       x           = mWindowRect.mX + kPadding;
        for( StartAction action : actions )
        {
            mButtons.push_back( { action, { x, y, actionWidth, kActionHeight } } );
            x += actionWidth + kActionSpacing;
        }
    }

    std::optional<StartOption> StartScreen::optionAt( float screenX, float screenY ) const
    {
        for( const StartOptionRow& row : mRows )
        {
            if( contains( row.mRect, screenX, screenY ) )
                return row.mOption;
        }
        return std::nullopt;
    }

    UiRect StartScreen::windowRectAt( int screenWidth, int screenHeight )
    {
        const float width  = static_cast<float>( screenWidth );
        const float height = static_cast<float>( screenHeight );
        const float top    = std::max( ( height - kWindowHeight - kTitleHeight ) * 0.5F, 0.0F ) + kTitleHeight;
        return { std::round( ( width - kWindowWidth ) * 0.5F ), std::round( top ), kWindowWidth, kWindowHeight };
    }

} // namespace gm
