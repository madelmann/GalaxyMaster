// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "navigation/Movement.hpp"

namespace gm::test
{

    void testShips( TestRunner& runner )
    {
        TestMatch match;
        for( const std::uint32_t factionId : { kPlayer, kOpponent } )
        {
            Ship ship;
            ship.mId                        = factionId;
            ship.mFactionId                 = factionId;
            match.mWorld.mShips[ ship.mId ] = ship;
        }
        const Vec2 destination{ 300.0, 400.0 };
        Ship&      own     = match.mWorld.mShips[ kPlayer ];
        Ship&      foreign = match.mWorld.mShips[ kOpponent ];

        runner.check( !match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { foreign.mId }, destination } ),
                      "a player cannot move an opponent's ship" );
        runner.check( match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { own.mId, foreign.mId, 99 }, destination } ),
                      "a mixed order moves the player's own ship" );
        runner.check( own.mHasDestination && !foreign.mHasDestination, "only the own ship gets the destination" );

        navigation::updateShip( own, 1.0 );
        runner.checkNear( own.mPosition.mX * own.mPosition.mX + own.mPosition.mY * own.mPosition.mY, own.mSpeed * own.mSpeed,
                          "a ship covers its speed in one second" );
        for( int second = 0; second < 60; ++second )
            navigation::updateShip( own, 1.0 );
        runner.check( !own.mHasDestination, "a ship stops at its destination" );
        runner.checkNear( own.mPosition.mX, destination.mX, "the ship arrives exactly (x)" );
        runner.checkNear( own.mPosition.mY, destination.mY, "the ship arrives exactly (y)" );
    }

} // namespace gm::test
