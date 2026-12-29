// library includes
#include <algorithm>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ui/ResultScreen.hpp"

namespace gm::test
{
    namespace
    {

        // Takes a faction's planets away, as if they had been conquered.
        void removePlanets( TestMatch& match, std::uint32_t factionId )
        {
            for( const Planet& planet : match.mWorld.mGalaxy.planets() )
            {
                if( planet.mOwnerFactionId == factionId )
                    match.mWorld.findPlanet( planet.mId )->mOwnerFactionId = 0;
            }
        }

        std::size_t shipCount( const TestMatch& match, std::uint32_t factionId )
        {
            const auto& ships = match.mWorld.mShips;
            return static_cast<std::size_t>( std::count_if(
            ships.begin(), ships.end(), [ factionId ]( const auto& entry ) { return entry.second.mFactionId == factionId; } ) );
        }

        void testDefeat( TestRunner& runner )
        {
            TestMatch         match;
            const WorldState& world = match.mWorld;
            match.advance( 60.0 );
            runner.check( world.mWinnerFactionId == 0 && world.resultFor( kPlayer ) == MatchResult::Open, "a match starts undecided" );
            runner.checkNear( world.mElapsedSeconds, 60.0, "the match time is counted" );

            const std::uint32_t settler = match.addShip( kPlayer, ShipType::ColonyShip, { 0.0, 0.0 } );
            match.addShip( kPlayer, ShipType::Warship, { 60.0, 0.0 } );
            removePlanets( match, kPlayer );
            match.advance( 1.0 );
            runner.check( world.resultFor( kPlayer ) == MatchResult::Open, "a colony ship keeps a faction without planets in the match" );
            runner.check( shipCount( match, kPlayer ) == 2, "with all its ships" );

            match.mWorld.mShips.erase( settler );
            match.advance( 1.0 );
            runner.check( world.resultFor( kPlayer ) == MatchResult::Defeat, "without planets and colony ships it is defeated" );
            runner.check( shipCount( match, kPlayer ) == 0, "and loses its other ships" );
            runner.check( world.resultFor( kOpponent ) == MatchResult::Victory, "the last faction wins" );
        }

        void testResultWindow( TestRunner& runner )
        {
            ResultScreen screen;
            screen.layout( 1280, 800 );
            const UiRect& window = screen.windowRect();
            runner.check( window.mX > 0.0F && window.mX + window.mWidth < 1280.0F, "the result window fits the screen" );
            runner.check( !screen.hitTest( window.mX + 2.0F, window.mY + 2.0F ), "only its buttons react" );
            for( const ResultButton& button : screen.buttons() )
            {
                const UiRect& rect = button.mRect;
                runner.check( screen.hitTest( rect.mX + rect.mWidth * 0.5F, rect.mY + rect.mHeight * 0.5F ) == button.mAction,
                              "each button is found under the pointer" );
            }
        }

        void testSeveralOpponents( TestRunner& runner )
        {
            MatchOptions options;
            options.mOpponents = 2;
            TestMatch match( options );
            removePlanets( match, kOpponent );
            match.advance( 1.0 );
            runner.check( match.mWorld.resultFor( kOpponent ) == MatchResult::Defeat && match.mWorld.mWinnerFactionId == 0,
                          "the match goes on while two factions are left" );
            removePlanets( match, kOpponent + 1 );
            match.advance( 1.0 );
            runner.check( !match.faction( match.neutralFaction() ).mIsDefeated, "neutral planets do not have to be conquered" );
            runner.check( match.mWorld.resultFor( kPlayer ) == MatchResult::Victory, "the player wins once all opponents are defeated" );
        }

        void testWithoutOpponents( TestRunner& runner )
        {
            MatchOptions options;
            options.mOpponents = 0;
            TestMatch match( options );
            match.advance( 1.0 );
            runner.check( match.mWorld.resultFor( kPlayer ) == MatchResult::Open, "a match without opponents does not end" );
        }

    } // namespace

    void testOutcome( TestRunner& runner )
    {
        testDefeat( runner );
        testResultWindow( runner );
        testSeveralOpponents( runner );
        testWithoutOpponents( runner );
    }

} // namespace gm::test
