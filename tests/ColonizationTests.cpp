// library includes
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"

namespace gm::test
{

    void testColonization( TestRunner& runner )
    {
        TestMatch match;
        for( const Planet& planet : match.mWorld.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == 0 )
                runner.check( !match.mRules.canColonize( match.mWorld, kPlayer, planet.mId ),
                              "an undiscovered planet cannot be colonized" );
        }

        // A colony ship discovers planets like any other ship.
        const Vec2          home   = match.homeworld( kPlayer ).mPosition;
        const std::uint32_t ship   = match.addShip( kPlayer, ShipType::ColonyShip, home );
        const auto          find   = [ & ]( std::uint32_t shipId ) { return match.mWorld.findShip( shipId ); };
        const auto          settle = [ & ]( std::uint32_t factionId, std::uint32_t shipId, std::uint32_t planetId ) {
            return match.mRules.execute( match.mWorld, ColonizePlanet{ factionId, shipId, planetId } );
        };
        match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { ship }, { 300.0, 0.0 } } );
        match.advance( 300.0 / find( ship )->mSpeed + 1.0 );
        runner.check( match.faction( kPlayer ).mDiscoveredPlanetIds.size() > 1, "a colony ship discovers planets too" );

        match.revealGalaxy();
        const std::uint32_t planetId = match.freePlanet();
        const Planet&       planet   = *match.mWorld.findPlanet( planetId );
        const std::uint32_t scout    = match.addShip( kPlayer, ShipType::Scout, home );
        const std::uint32_t rival    = match.addShip( kOpponent, ShipType::ColonyShip, home );
        runner.check( !settle( kPlayer, scout, planetId ), "a scout cannot found a colony" );
        runner.check( !settle( kPlayer, rival, planetId ), "a player cannot use an opponent's colony ship" );
        runner.check( !settle( kPlayer, ship, match.homeworld( kOpponent ).mId ), "a homeworld cannot be colonized" );
        runner.check( !settle( kPlayer, ship, 9999 ), "an unknown planet cannot be colonized" );

        // A different order cancels the colonization.
        runner.check( settle( kPlayer, ship, planetId ), "a colony ship can be sent to a free planet" );
        runner.check( planet.mOwnerFactionId == 0, "the colony is not founded before the ship arrives" );
        match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { ship }, planet.mPosition } );
        while( find( ship ) && find( ship )->mHasDestination )
            match.advance( 1.0 );
        const bool stillThere = find( ship ) != nullptr;
        runner.check( stillThere && planet.mOwnerFactionId == 0, "a ship that is only moved there founds nothing" );
        if( !stillThere )
            return;

        const double credits                                = match.faction( kPlayer ).mResources.mCredits;
        const double income                                 = economy::empireOutput( match.mWorld, kPlayer ).mCredits;
        match.mWorld.findPlanet( planetId )->mIndustryOffer = 5.0; // Left by a former owner.
        match.mWorld.findPlanet( planetId )->mIndustryPrice = 5.0;
        settle( kPlayer, ship, planetId );
        match.mRules.updateShips( match.mWorld, 0.25 );
        runner.check( planet.mOwnerFactionId == kPlayer, "the colony is founded on arrival" );
        runner.check( !find( ship ), "the colony ship is used up" );
        runner.check( planet.mIndustryOffer == 0.0 && planet.mIndustryPrice == kDefaultTradePrice,
                      "a new owner has not offered anything yet" );
        runner.checkNear( match.faction( kPlayer ).mResources.mCredits, credits, "founding a colony costs no credits" );
        runner.check( match.buildingCount( planetId, BuildingType::CommandCenter ) == 1, "a colony starts with a command centre" );
        runner.check( economy::empireOutput( match.mWorld, kPlayer ).mCredits > income, "a colony raises the income" );
        runner.check( match.order( kPlayer, planetId, BuildingType::Windtrap ), "the player can build on the colony" );
        runner.check( !settle( kOpponent, rival, planetId ), "an owned planet cannot be colonized" );

        // Two ships race for the same planet.
        const std::uint32_t contested = match.freePlanet();
        const Planet&       prize     = *match.mWorld.findPlanet( contested );
        const std::uint32_t near      = match.addShip( kPlayer, ShipType::ColonyShip, prize.mPosition + Vec2{ prize.mRadius + 5.0, 0.0 } );
        const std::uint32_t late = match.addShip( kOpponent, ShipType::ColonyShip, prize.mPosition + Vec2{ prize.mRadius + 50.0, 0.0 } );
        runner.check( settle( kPlayer, near, contested ) && settle( kOpponent, late, contested ), "both may try" );
        match.advance( 20.0 );
        runner.check( prize.mOwnerFactionId == kPlayer, "the first ship gets the planet" );
        runner.check( find( late ) && !find( late )->mHasDestination && find( late )->mTargetPlanetId == 0,
                      "the late ship survives and waits for new orders" );

        if( const Ship* loser = find( late ) )
        {
            const double distance = std::hypot( loser->mPosition.mX - prize.mPosition.mX, loser->mPosition.mY - prize.mPosition.mY );
            runner.check( distance > prize.mRadius - loser->mSpeed * 0.5, "the late ship stops at the rim" );
        }

        // The scout is the ship for exploring.
        runner.check( shipDefinition( ShipType::Scout )->mSpeed > shipDefinition( ShipType::ColonyShip )->mSpeed
                      && shipDefinition( ShipType::Scout )->mSensorRange > shipDefinition( ShipType::ColonyShip )->mSensorRange,
                      "scouts are faster and see farther than colony ships" );
    }

} // namespace gm::test
