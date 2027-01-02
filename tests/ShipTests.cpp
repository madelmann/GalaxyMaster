// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "navigation/Movement.hpp"
#include "render/EngineTrail.hpp"
#include "render/Explosions.hpp"
#include "render/ShipGroups.hpp"
#include "render/ShipHeading.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        double distance( const Vec2& a, const Vec2& b )
        {
            return std::hypot( a.mX - b.mX, a.mY - b.mY );
        }

        void testShipConstruction( TestRunner& runner )
        {
            TestMatch            match;
            const std::uint32_t  home  = match.homeworld( kPlayer ).mId;
            const ShipDefinition scout = *shipDefinition( ShipType::Scout );
            const auto           order = [ & ]( std::uint32_t factionId, std::uint32_t starportId ) {
                return match.mRules.execute( match.mWorld, BuildShip{ factionId, home, starportId, ShipType::Scout } );
            };
            const auto shipQueue = [ & ]( std::uint32_t starportId ) -> std::size_t {
                const auto it = match.mWorld.mShipQueues.find( starportId );
                return it == match.mWorld.mShipQueues.end() ? 0 : it->second.size();
            };

            match.faction( kPlayer ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
            runner.check( !order( kPlayer, 9999 ) && !order( kPlayer, match.mWorld.mBuildings.at( home ).front().mId ),
                          "a ship needs a Starport" );
            const BuildingInstance starport = match.addBuilding( home, BuildingType::Starport );
            const std::uint32_t    port     = starport.mId;
            match.faction( kPlayer ).mTechnologies.clear();
            runner.check( !order( kPlayer, port ), "a ship needs its technology" );
            match.faction( kPlayer ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
            runner.check( !order( kOpponent, port ), "an opponent cannot use the player's Starport" );
            double& credits = match.faction( kPlayer ).mResources.mCredits;
            credits         = scout.mPrice - 1.0;
            runner.check( !order( kPlayer, port ) && credits == scout.mPrice - 1.0, "no ship without the credits for its price" );
            credits = 10000.0;

            runner.check( order( kPlayer, port ), "a Starport takes orders for scouts" );
            runner.check( shipQueue( port ) == 1 && match.queue( home ).empty(), "a ship waits in the queue of its Starport" );
            runner.checkNear( credits, 10000.0 - scout.mPrice, "the price is paid with the order" );
            const std::uint32_t orderId = match.mWorld.mShipQueues.at( port ).front().mId;
            runner.check( !match.mRules.execute( match.mWorld, CancelConstruction{ kOpponent, home, orderId } ),
                          "an opponent cannot cancel a ship" );
            runner.check( match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, home, orderId } ) && shipQueue( port ) == 0,
                          "a ship order can be cancelled" );
            runner.checkNear( credits, 10000.0, "a cancelled ship is refunded" );

            // Each kind of Starport builds its own ships.
            const std::uint32_t largePort          = match.addBuilding( home, BuildingType::LargeStarport ).mId;
            match.faction( kPlayer ).mTechnologies = { Technology::Spaceflight, Technology::HeavyWeapons };
            const auto builds                      = [ & ]( std::uint32_t starportId, ShipType type ) {
                return match.mRules.execute( match.mWorld, BuildShip{ kPlayer, home, starportId, type } );
            };
            runner.check( !builds( largePort, ShipType::Scout ) && !builds( port, ShipType::Battleship )
                          && builds( largePort, ShipType::Battleship ),
                          "battleships come from a Large Starport, scouts do not" );
            match.mWorld.mShipQueues.clear();
            credits = 10000.0;

            const std::size_t buildings = match.mWorld.mBuildings.at( home ).size();
            order( kPlayer, port );
            order( kPlayer, port );
            match.advance( scout.mIndustryRequired * 3.0 );
            runner.check( match.mWorld.mShips.size() == 2 && shipQueue( port ) == 0, "both ships are completed" );
            runner.check( match.mWorld.mBuildings.at( home ).size() == buildings, "a ship leaves no building behind" );
            const Planet& planet = match.homeworld( kPlayer );
            const Ship&   first  = *match.mWorld.findShip( 1 );
            const Ship&   second = *match.mWorld.findShip( 2 );
            runner.check( first.mFactionId == kPlayer && first.mSpeed == scout.mSpeed && first.mSensorRange == scout.mSensorRange,
                          "a new ship has the values of its type" );
            runner.check( distance( first.mPosition, match.positionOf( home, starport ) ) < planet.mRadius * 0.5
                          && distance( first.mPosition, planet.mPosition ) < planet.mRadius,
                          "a new ship starts beside its Starport" );
            for( const BuildingInstance& building : match.mWorld.mBuildings.at( home ) )
                runner.check( distance( first.mPosition, match.positionOf( home, building ) ) > 5.0,
                              "a new ship does not cover a building" );
            runner.check( distance( first.mPosition, second.mPosition ) >= 2.0 * scout.mRadius, "new ships do not overlap" );

            // A second Starport has a queue of its own and shares the industry.
            const std::uint32_t otherPort = match.addBuilding( home, BuildingType::Starport ).mId;
            for( std::size_t i = 0; i < WorldRules::kMaxBuildQueueLength; ++i )
                order( kPlayer, port );
            runner.check( !order( kPlayer, port ), "the queue of a Starport is limited" );
            runner.check( order( kPlayer, otherPort ), "a full Starport does not block another one" );
            runner.check( match.order( kPlayer, home, BuildingType::Windtrap ), "ship orders do not block buildings" );
            const double industry = economy::colonyOutput( match.mWorld, planet ).mIndustry;
            match.mRules.updateConstruction( match.mWorld, 1.0 );
            const auto progress = [ & ]( std::uint32_t starportId ) {
                return match.mWorld.mShipQueues.at( starportId ).front().mAccumulatedIndustry;
            };
            runner.checkNear( progress( port ), industry / 3.0, "all queues get the same share of the industry" );
            runner.checkNear( progress( port ) + progress( otherPort ) + match.queue( home ).front().mAccumulatedIndustry, industry,
                              "several queues do not create industry" );

            const double before = credits;
            match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, match.positionOf( home, starport ) } );
            runner.checkNear( credits - before, static_cast<double>( WorldRules::kMaxBuildQueueLength ) * scout.mPrice,
                              "ships on order are refunded with their Starport" );
            runner.check( shipQueue( port ) == 0 && shipQueue( otherPort ) == 1, "demolishing a Starport ends only its own orders" );
        }

        // How far the closest two ships are apart; negative if they overlap.
        double smallestGap( const WorldState& world )
        {
            double gap = 1.0e9;
            for( const auto& [ firstId, first ] : world.mShips )
            {
                for( const auto& [ secondId, second ] : world.mShips )
                {
                    if( firstId < secondId )
                        gap = std::min( gap, distance( first.mPosition, second.mPosition ) - first.mRadius - second.mRadius );
                }
            }
            return gap;
        }

        void testCollisions( TestRunner& runner )
        {
            constexpr double kTolerance = 1.0e-6;
            const auto       isMoving   = []( const auto& entry ) { return entry.second.mHasDestination; };
            // Runs the match until all ships have stopped and returns the smallest gap.
            const auto sail = [ & ]( TestMatch& match, double seconds, double step = 1.0 / 60.0 ) {
                double gap = smallestGap( match.mWorld );
                for( double time = 0.0; time < seconds && std::any_of( match.mWorld.mShips.begin(), match.mWorld.mShips.end(), isMoving );
                     time += step )
                {
                    match.mRules.updateShips( match.mWorld, step );
                    gap = std::min( gap, smallestGap( match.mWorld ) );
                }
                return gap;
            };
            const auto allStopped = [ & ]( const TestMatch& match ) {
                return std::none_of( match.mWorld.mShips.begin(), match.mWorld.mShips.end(), isMoving );
            };
            const double reach = 2.0 * shipDefinition( ShipType::Fighter )->mRadius;

            {
                TestMatch                  match;
                std::vector<std::uint32_t> fleet;
                for( int i = 0; i < 19; ++i )
                    fleet.push_back( match.addShip( kPlayer, ShipType::Fighter, { -190.0 + 20.0 * i, 0.0 } ) );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, fleet, { 0.0, 120.0 } } );
                double goalGap = 1.0e9;
                for( const std::uint32_t a : fleet )
                {
                    for( const std::uint32_t b : fleet )
                    {
                        if( a < b )
                            goalGap = std::min(
                            goalGap, distance( match.mWorld.findShip( a )->mDestination, match.mWorld.findShip( b )->mDestination ) );
                    }
                }
                runner.check( goalGap >= reach, "every ship of a group gets a place of its own" );
                runner.check( sail( match, 120.0 ) >= -kTolerance, "a fleet moves without overlapping" );
                runner.check( allStopped( match ), "a fleet arrives" );

                // The ship in the middle is surrounded by the others.
                const auto middle = std::min_element( fleet.begin(), fleet.end(), [ & ]( std::uint32_t a, std::uint32_t b ) {
                    const Vec2 centre{ 0.0, 120.0 };
                    return distance( match.mWorld.findShip( a )->mPosition, centre )
                           < distance( match.mWorld.findShip( b )->mPosition, centre );
                } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { *middle }, { 0.0, -120.0 } } );
                runner.check( sail( match, 60.0 ) >= -kTolerance && allStopped( match ), "ships make way for one from their midst" );
                runner.checkNear( match.mWorld.findShip( *middle )->mPosition.mY, -120.0, "it gets out" );
            }
            {
                // One behind the other: the first has to leave room for the others.
                TestMatch                  match;
                std::vector<std::uint32_t> column;
                for( int i = 0; i < 4; ++i )
                    column.push_back( match.addShip( kPlayer, ShipType::Fighter, { -2.0 * reach * i, 0.0 } ) );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, column, { 80.0, 0.0 } } );
                std::vector<Vec2> places;
                for( const std::uint32_t id : column )
                    places.push_back( match.mWorld.findShip( id )->mDestination );
                sail( match, 60.0 );
                bool inPlace = true;
                for( std::size_t i = 0; i < column.size(); ++i )
                    inPlace = inPlace && distance( match.mWorld.findShip( column[ i ] )->mPosition, places[ i ] ) < kTolerance;
                runner.check( inPlace, "late arrivals do not push the others off their places" );
            }
            {
                TestMatch           match;
                const std::uint32_t first  = match.addShip( kPlayer, ShipType::Fighter, {} );
                const std::uint32_t second = match.addShip( kPlayer, ShipType::Fighter, { 100.0, 0.0 } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { second }, {} } );
                runner.check( distance( match.mWorld.findShip( second )->mDestination, {} ) >= reach, "a taken place is not used twice" );
                sail( match, 60.0 );
                runner.checkNear( distance( match.mWorld.findShip( first )->mPosition, {} ), 0.0,
                                  "an arriving ship leaves waiting ones alone" );
            }
            {
                // A wall of rivals has to be passed around either end.
                TestMatch match;
                for( int i = -3; i <= 3; ++i )
                    match.addShip( kOpponent, ShipType::Scout, { 0.0, 17.0 * i } );
                const std::uint32_t ship = match.addShip( kPlayer, ShipType::ColonyShip, { -60.0, 1.0 } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { ship }, { 60.0, 1.0 } } );
                runner.check( sail( match, 60.0 ) >= -kTolerance, "a ship does not cross rivals" );
                runner.checkNear( match.mWorld.findShip( ship )->mPosition.mX, 60.0, "it finds the way around them" );
                runner.checkNear( match.mWorld.findShip( 1 )->mPosition.mX, 0.0, "it cannot push rivals aside" );
            }
            {
                // A pocket that is open only on the side the ship comes from.
                TestMatch match;
                for( int i = -2; i <= 2; ++i )
                    match.addShip( kOpponent, ShipType::Fighter, { 30.0, 19.0 * i } );
                for( const double x : { 11.0, -8.0, -27.0 } )
                {
                    match.addShip( kOpponent, ShipType::Fighter, { x, 38.0 } );
                    match.addShip( kOpponent, ShipType::Fighter, { x, -38.0 } );
                }
                const std::uint32_t ship = match.addShip( kPlayer, ShipType::Fighter, { -60.0, 0.0 } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { ship }, { 90.0, 0.0 } } );
                sail( match, 60.0 );
                runner.checkNear( match.mWorld.findShip( ship )->mPosition.mX, 90.0, "a ship finds its way out of a pocket" );
            }
            {
                // A rival stops at the destination while the ship is still on its way.
                TestMatch           match;
                const std::uint32_t ship  = match.addShip( kPlayer, ShipType::Fighter, { -100.0, 0.0 } );
                const std::uint32_t rival = match.addShip( kOpponent, ShipType::Fighter, { 30.0, 0.0 } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { ship }, {} } );
                match.mRules.execute( match.mWorld, MoveShips{ kOpponent, { rival }, {} } );
                sail( match, 15.0 );
                runner.check( allStopped( match ) && distance( match.mWorld.findShip( ship )->mPosition, {} ) < 1.5 * reach,
                              "a ship stops beside its destination if that was taken meanwhile" );
            }
            {
                // Two ships of different factions that fly at each other.
                TestMatch           match;
                const std::uint32_t left  = match.addShip( kPlayer, ShipType::Scout, { -60.0, 0.0 } );
                const std::uint32_t right = match.addShip( kOpponent, ShipType::Scout, { 60.0, 0.0 } );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { left }, { 60.0, 0.0 } } );
                match.mRules.execute( match.mWorld, MoveShips{ kOpponent, { right }, { -60.0, 0.0 } } );
                runner.check( sail( match, 30.0 ) >= -kTolerance && allStopped( match ), "ships that meet head-on pass each other" );
            }
            {
                // Many ships that cross the same area, at the game's own step length.
                TestMatch                  match;
                std::vector<std::uint32_t> ids;
                for( int i = 0; i < 24; ++i )
                    ids.push_back( match.addShip( i % 2 == 0 ? kPlayer : kOpponent, ShipType::Fighter,
                                                  { -100.0 + 40.0 * ( i % 6 ), -60.0 + 40.0 * ( i / 6 ) } ) );
                double gap = 1.0e9;
                for( int round = 0; round < 3; ++round )
                {
                    for( std::size_t i = 0; i < ids.size(); ++i )
                    {
                        const Vec2 goal{ static_cast<double>( ( ids[ i ] * 67 + round * 41 ) % 200 ) - 100.0,
                                         static_cast<double>( ( ids[ i ] * 29 + round * 83 ) % 160 ) - 80.0 };
                        match.mRules.execute( match.mWorld, MoveShips{ i % 2 == 0 ? kPlayer : kOpponent, { ids[ i ] }, goal } );
                    }
                    gap = std::min( gap, sail( match, 120.0 ) );
                    runner.check( allStopped( match ), "all ships find a place in a crowd" );
                }
                runner.check( gap >= -kTolerance, "ships never overlap in a crowd" );
            }
            {
                TestMatch match;
                match.revealGalaxy();
                const std::uint32_t planetId = match.freePlanet();
                const Planet&       planet   = *match.mWorld.findPlanet( planetId );
                match.addShip( kOpponent, ShipType::ColonyShip, planet.mPosition );
                const std::uint32_t settler = match.addShip( kPlayer, ShipType::ColonyShip, planet.mPosition + Vec2{ 80.0, 0.0 } );
                match.mRules.execute( match.mWorld, ColonizePlanet{ kPlayer, settler, planetId } );
                match.advance( 30.0 );
                runner.check( planet.mOwnerFactionId == kPlayer, "a waiting ship does not keep a planet from being colonized" );
            }
        }

        void testExplosions( TestRunner& runner )
        {
            TestMatch              match;
            const Vec2             far{ match.mWorld.mHalfExtent.mX, match.mWorld.mHalfExtent.mY };
            const Vec2             near = match.settlementPosition( match.homeworld( kPlayer ).mId );
            std::vector<Explosion> explosions;
            addExplosions( explosions, { { near, 1.0, kOpponent }, { far, 1.0, kOpponent } }, match.mWorld, kPlayer );
            runner.check( explosions.size() == 1 && explosions.front().mPosition.mX == near.mX, "only explosions in sight are shown" );
            addExplosions( explosions, { { far, 1.0, kPlayer } }, match.mWorld, kPlayer );
            runner.check( explosions.size() == 2, "the player sees every own loss" );
            updateExplosions( explosions, kExplosionSeconds * 0.5 );
            addExplosions( explosions, { { near, 1.0, kOpponent } }, match.mWorld, kPlayer );
            updateExplosions( explosions, kExplosionSeconds * 0.6 );
            runner.check( explosions.size() == 1, "explosions burn out one by one" );

            const std::uint32_t shipId                  = match.addShip( kOpponent, ShipType::Scout, near );
            match.mWorld.findShip( shipId )->mHitPoints = 0.1;
            std::vector<Destruction> destructions;
            for( int step = 0; step < 20 && destructions.empty(); ++step )
                destructions = match.mRules.updateCombat( match.mWorld, 0.25 ).mDestructions;
            runner.check( destructions.size() == 1 && destructions.front().mFactionId == kOpponent && !match.mWorld.findShip( shipId ),
                          "a destroyed ship is reported" );
            runner.check( match.mRules.updateCombat( match.mWorld, 0.25 ).mDestructions.empty(), "but only once" );
        }

        // Zero for a destroyed ship.
        double hitPoints( const TestMatch& match, std::uint32_t shipId )
        {
            const Ship* ship = match.mWorld.findShip( shipId );
            return ship ? ship->mHitPoints : 0.0;
        }

        void testCombat( TestRunner& runner )
        {
            const ShipDefinition warship = *shipDefinition( ShipType::Fighter );
            const ShipDefinition scout   = *shipDefinition( ShipType::Scout );
            const auto           shots   = []( const ShipDefinition& target, const ShipDefinition& shooter ) {
                return std::ceil( target.mHitPoints / shooter.mShotDamage );
            };
            // Out of reach of the homeworld's own weapons and repairs.
            const Vec2 space{ 0.0, kHomeworldRadius + 40.0 };
            runner.check( scout.mWeaponRange == 0.0 && shipDefinition( ShipType::ColonyShip )->mWeaponRange == 0.0,
                          "scouts and colony ships are unarmed" );
            runner.check( warship.mWeaponRange < warship.mSensorRange, "a warship sees what it can hit" );

            {
                TestMatch           match;
                const std::uint32_t own      = match.addShip( kPlayer, ShipType::Fighter, space );
                const std::uint32_t friendId = match.addShip( kPlayer, ShipType::Scout, space + Vec2{ 5.0, 0.0 } );
                const std::uint32_t near     = match.addShip( kOpponent, ShipType::Scout, space + Vec2{ 0.0, warship.mWeaponRange * 0.5 } );
                const std::uint32_t outside  = match.addShip( kOpponent, ShipType::Scout, space + Vec2{ 0.0, warship.mWeaponRange + 1.0 } );
                match.mRules.updateCombat( match.mWorld, 0.25 );
                runner.checkNear( hitPoints( match, near ), scout.mHitPoints - warship.mShotDamage,
                                  "a warship fires at a rival ship in range by itself" );
                match.mRules.updateCombat( match.mWorld, warship.mReloadSeconds * 0.5 );
                runner.checkNear( hitPoints( match, near ), scout.mHitPoints - warship.mShotDamage,
                                  "a warship has to reload between shots" );
                match.advance( shots( scout, warship ) * warship.mReloadSeconds );
                runner.check( !match.mWorld.findShip( near ), "a ship without hit points is destroyed" );
                runner.checkNear( hitPoints( match, outside ), scout.mHitPoints, "ships out of range are safe" );
                runner.checkNear( hitPoints( match, friendId ), scout.mHitPoints, "a warship spares its own side" );
                runner.checkNear( hitPoints( match, own ), warship.mHitPoints, "unarmed ships do not fire back" );
            }
            {
                // Neither side may win only because it comes first in memory.
                TestMatch match;
                match.addShip( kPlayer, ShipType::Fighter, space );
                match.addShip( kOpponent, ShipType::Fighter, space + Vec2{ warship.mWeaponRange * 0.5, 0.0 } );
                match.advance( ( shots( warship, warship ) + 1.0 ) * warship.mReloadSeconds );
                runner.check( match.mWorld.mShips.empty(), "equal warships destroy each other" );
            }
            {
                TestMatch           match;
                const std::uint32_t own      = match.addShip( kPlayer, ShipType::Fighter, space );
                const std::uint32_t ownScout = match.addShip( kPlayer, ShipType::Scout, space );
                const std::uint32_t near     = match.addShip( kOpponent, ShipType::Scout, space + Vec2{ 5.0, 0.0 } );
                const std::uint32_t target   = match.addShip( kOpponent, ShipType::ColonyShip,
                                                              space + Vec2{ warship.mSensorRange - 5.0, 0.0 } );
                const std::uint32_t hidden   = match.addShip( kOpponent, ShipType::Scout, space + Vec2{ 0.0, warship.mSensorRange * 1.5 } );
                const auto          attack   = [ & ]( std::uint32_t factionId, std::uint32_t shipId, std::uint32_t targetId ) {
                    return match.mRules.execute( match.mWorld, AttackShip{ factionId, { shipId }, targetId } );
                };
                runner.check( !attack( kPlayer, ownScout, target ), "an unarmed ship cannot attack" );
                runner.check( !attack( kPlayer, own, ownScout ), "own ships cannot be attacked" );
                runner.check( !attack( kPlayer, own, hidden ), "a ship out of sight cannot be attacked" );
                runner.check( !attack( kOpponent, own, ownScout ), "an opponent cannot command the player's warship" );
                runner.check( attack( kPlayer, own, target ), "a warship can attack a ship in sight" );

                match.mRules.updateShips( match.mWorld, 0.25 );
                runner.check( match.mWorld.findShip( own )->mPosition.mX > 0.0, "an attacking warship pursues its target" );
                match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { own }, space } );
                runner.check( match.mWorld.findShip( own )->mTargetShipId == 0, "a new destination ends the attack" );

                // With both in range, only the chosen one is hit.
                match.mWorld.findShip( own )->mReloadSeconds = 0.0;
                match.mWorld.findShip( target )->mPosition   = space + Vec2{ warship.mWeaponRange * 0.5, 0.0 };
                attack( kPlayer, own, target );
                match.mRules.updateCombat( match.mWorld, 0.25 );
                runner.checkNear( hitPoints( match, near ), scout.mHitPoints, "the chosen target comes before a nearer ship" );
                runner.check( hitPoints( match, target ) < shipDefinition( ShipType::ColonyShip )->mHitPoints, "the chosen target is hit" );

                match.mWorld.findShip( target )->mPosition = space + Vec2{ warship.mSensorRange * 3.0, 0.0 };
                match.mRules.updateShips( match.mWorld, 0.25 );
                const Ship& hunter = *match.mWorld.findShip( own );
                runner.check( hunter.mTargetShipId == 0 && !hunter.mHasDestination, "the attack ends when the target escapes" );
            }
        }

        void testRadar( TestRunner& runner )
        {
            TestMatch     match;
            Faction&      player   = match.faction( kPlayer );
            const Planet& home     = match.homeworld( kPlayer );
            const auto    beyond   = [ & ]( double margin ) { return home.mPosition + Vec2{ home.mRadius + margin, 0.0 }; };
            const auto    sees     = [ & ]( double margin ) { return WorldRules::isInSight( match.mWorld, kPlayer, beyond( margin ) ); };
            const auto    explored = [ & ]() { return std::ranges::count( player.mExplored.mCells, 1 ); };
            const double  limit    = kPlanetSightMargin * kRadarFactor;
            runner.check( sees( kPlanetSightMargin - 1.0 ) && !sees( kPlanetSightMargin + 1.0 ), "a planet sees as far as its margin" );

            const auto before                  = explored();
            player.mTechnologies               = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
            player.mShortcuts.mInstantResearch = true;
            runner.check( match.mRules.execute( match.mWorld, SelectResearch{ kPlayer, Technology::EnhancedRadar } ),
                          "Enhanced Radar follows Spaceflight" );
            runner.check( sees( limit - 1.0 ) && !sees( limit + 1.0 ), "with it planets see farther" );
            runner.check( explored() > before, "and uncover the space around them at once" );
        }

        void testDiscovery( TestRunner& runner )
        {
            for( const GalaxySize size : { GalaxySize::Small, GalaxySize::Medium, GalaxySize::Large } )
            {
                MatchOptions options;
                options.mGalaxySize = size;
                TestMatch match( options );
                for( const std::uint32_t factionId : { kPlayer, kOpponent } )
                {
                    runner.check( match.faction( factionId ).mDiscoveredPlanetIds
                                  == std::vector<std::uint32_t>{ match.homeworld( factionId ).mId },
                                  "at the start everyone only knows their homeworld" );
                }
            }

            TestMatch     match;
            const Planet* target = nullptr;
            for( const Planet& planet : match.mWorld.mGalaxy.planets() )
            {
                if( planet.mOwnerFactionId == 0 && ( !target || distance( planet.mPosition, {} ) > distance( target->mPosition, {} ) ) )
                    target = &planet;
            }
            const ShipDefinition scout = *shipDefinition( ShipType::Scout );
            Ship                 ship;
            ship.mId                 = 1;
            ship.mFactionId          = kPlayer;
            ship.mSpeed              = scout.mSpeed;
            ship.mSensorRange        = scout.mSensorRange;
            match.mWorld.mShips[ 1 ] = ship;
            Faction&   player        = match.faction( kPlayer );
            const auto exploredCells = [ & ]() { return std::count( player.mExplored.mCells.begin(), player.mExplored.mCells.end(), 1 ); };
            const auto before        = exploredCells();

            match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { 1 }, target->mPosition } );
            bool tooEarly = false;
            bool hidden   = false;
            while( match.mWorld.mShips[ 1 ].mHasDestination )
            {
                const bool known = hasDiscovered( player, target->mId );
                match.advance( 0.25 );
                if( !known && hasDiscovered( player, target->mId ) )
                {
                    const ExploredMap& map = player.mExplored;
                    hidden                 = true;
                    for( int y = 0; y < map.mHeight; ++y )
                    {
                        for( int x = 0; x < map.mWidth; ++x )
                        {
                            const Vec2 cell = map.mOrigin + Vec2{ x + 0.5, y + 0.5 } * map.mCellSize;
                            if( isExplored( map, x, y ) && distance( cell, target->mPosition ) < target->mRadius + map.mCellSize * 0.5 )
                                hidden = false;
                        }
                    }
                }
                const double gap = distance( match.mWorld.mShips[ 1 ].mPosition, target->mPosition ) - target->mRadius;
                tooEarly         = tooEarly || ( hasDiscovered( player, target->mId ) && gap > scout.mSensorRange + scout.mSpeed );
            }
            runner.check( hasDiscovered( player, target->mId ), "a ship discovers the planet it flies to" );
            runner.check( !tooEarly, "a planet stays hidden until a ship comes near" );
            runner.check( !hidden, "a newly discovered planet shows from under the fog" );
            runner.check( exploredCells() > before, "a ship uncovers the fog" );
            runner.check( match.faction( kOpponent ).mDiscoveredPlanetIds.size() == 1, "discoveries are not shared" );

            const Vec2 position = match.mWorld.mShips[ 1 ].mPosition;
            runner.check( WorldRules::isInSight( match.mWorld, kPlayer, position ), "a ship sees its surroundings" );
            match.mWorld.mShips.clear();
            runner.check( !WorldRules::isInSight( match.mWorld, kPlayer, position ), "explored space without a ship is out of sight" );
            runner.check( hasDiscovered( player, target->mId ), "a discovered planet stays known" );
        }

        void testMovement( TestRunner& runner )
        {
            TestMatch match;
            for( const std::uint32_t factionId : { kPlayer, kOpponent } )
            {
                Ship ship;
                ship.mId                        = factionId;
                ship.mFactionId                 = factionId;
                ship.mSpeed                     = shipDefinition( ShipType::Scout )->mSpeed;
                match.mWorld.mShips[ ship.mId ] = ship;
            }
            const Vec2 destination{ 180.0, 240.0 };
            Ship&      own     = match.mWorld.mShips[ kPlayer ];
            Ship&      foreign = match.mWorld.mShips[ kOpponent ];

            runner.check( !match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { foreign.mId }, destination } ),
                          "a player cannot move an opponent's ship" );
            runner.check( match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { own.mId, foreign.mId, 99 }, destination } ),
                          "a mixed order moves the player's own ship" );
            runner.check( own.mHasDestination && !foreign.mHasDestination, "only the own ship gets the destination" );

            navigation::updateShip( own, 1.0 );
            runner.checkNear( distance( own.mPosition, {} ), own.mSpeed, "a ship covers its speed in one second" );
            runner.checkNear( own.mHeading.mX, 0.6, "a ship faces its destination (x)" );
            runner.checkNear( own.mHeading.mY, 0.8, "a ship faces its destination (y)" );
            for( int second = 0; second < 60; ++second )
                navigation::updateShip( own, 1.0 );
            runner.check( !own.mHasDestination, "a ship stops at its destination" );
            runner.checkNear( own.mPosition.mX, destination.mX, "the ship arrives exactly (x)" );
            runner.checkNear( own.mPosition.mY, destination.mY, "the ship arrives exactly (y)" );

            match.mRules.execute( match.mWorld, MoveShips{ kPlayer, { own.mId }, { 1.0e6, -1.0e6 } } );
            runner.checkNear( own.mDestination.mX, match.mWorld.mHalfExtent.mX, "ships cannot leave the galaxy (x)" );
            runner.checkNear( own.mDestination.mY, -match.mWorld.mHalfExtent.mY, "ships cannot leave the galaxy (y)" );
        }

        void testShipGroups( TestRunner& runner )
        {
            TestMatch  match;
            Camera     camera;
            const auto groupsAt = [ & ]( double zoom ) {
                camera.mZoom = zoom;
                return shipGroups( match.mWorld, camera );
            };
            const double        gap     = 2.0 * shipDefinition( ShipType::Fighter )->mRadius;
            const std::uint32_t scout   = match.addShip( kPlayer, ShipType::Scout, {} );
            const std::uint32_t warship = match.addShip( kPlayer, ShipType::Fighter, { gap, 0.0 } );
            const std::uint32_t rival   = match.addShip( kOpponent, ShipType::Fighter, { 0.0, gap } );
            const std::uint32_t distant = match.addShip( kPlayer, ShipType::Scout, { 200.0, 0.0 } );
            match.addShip( kOpponent, ShipType::Scout, { -400.0, 0.0 } );

            const std::vector<ShipGroup> far     = groupsAt( camera.mZoomLevels[ 0 ] );
            const auto                   shownBy = [ &far ]( std::uint32_t shipId ) {
                const auto group = std::find_if( far.begin(), far.end(),
                                                                   [ shipId ]( const ShipGroup& it ) { return it.mShips.front()->mId == shipId; } );
                return group == far.end() ? std::size_t{ 0 } : group->mShips.size();
            };
            runner.check( shownBy( warship ) == 2 && shownBy( scout ) == 0, "a warship stands for its group in the galaxy view" );
            runner.check( shownBy( rival ) == 1, "rival ships form groups of their own" );
            runner.check( shownBy( distant ) == 1, "distant ships are not grouped" );
            runner.check( far.size() == 3, "ships out of sight are not shown" );
            runner.check( groupsAt( camera.mZoomLevels[ 1 ] ).size() == 4 && groupsAt( camera.mZoomLevels[ 2 ] ).size() == 4,
                          "every ship is visible after zooming in" );
        }

        // Two fleets of one type each with the same upkeep fight until one is gone. Returns
        // whether the first one wins.
        bool winsFight( ShipType first, ShipType second )
        {
            constexpr double kUpkeep = 6.0;
            TestMatch        match;
            match.revealGalaxy();
            const std::array<ShipType, 2>      types{ first, second };
            const std::array<std::uint32_t, 2> owners{ kPlayer, kOpponent };
            // Far from all planets, so that nothing else takes part.
            const Vec2 corner = match.mWorld.mHalfExtent * -1.0 + Vec2{ 40.0, 40.0 };
            match.mWorld.mBuildings.clear();
            for( std::size_t side = 0; side < types.size(); ++side )
            {
                const int count = static_cast<int>( std::lround( kUpkeep / shipDefinition( types[ side ] )->mUpkeep ) );
                for( int i = 0; i < count; ++i )
                    match.addShip( owners[ side ], types[ side ], corner + Vec2{ 15.0 * static_cast<double>( side ), 5.0 * i } );
            }
            const auto count = [ & ]( std::uint32_t factionId ) {
                return std::count_if( match.mWorld.mShips.begin(), match.mWorld.mShips.end(),
                                      [ factionId ]( const auto& entry ) { return entry.second.mFactionId == factionId; } );
            };
            for( int step = 0; step < 4 * 300 && count( kPlayer ) > 0 && count( kOpponent ) > 0; ++step )
            {
                std::vector<std::pair<std::uint32_t, std::uint32_t>> orders;
                for( const auto& [ shipId, ship ] : match.mWorld.mShips )
                {
                    if( ship.mTargetShipId != 0 )
                        continue;
                    const Ship* target = nullptr;
                    for( const auto& [ otherId, other ] : match.mWorld.mShips )
                    {
                        if( other.mFactionId != ship.mFactionId
                            && ( !target || distance( other.mPosition, ship.mPosition ) < distance( target->mPosition, ship.mPosition ) ) )
                            target = &other;
                    }
                    orders.emplace_back( shipId, target->mId );
                }
                for( const auto& [ shipId, targetId ] : orders )
                    match.mRules.execute( match.mWorld, AttackShip{ match.mWorld.findShip( shipId )->mFactionId, { shipId }, targetId } );
                match.mRules.updateShips( match.mWorld, 0.25 );
                match.mRules.updateCombat( match.mWorld, 0.25 );
            }
            return count( kPlayer ) > 0 && count( kOpponent ) == 0;
        }

        void testCounters( TestRunner& runner )
        {
            const std::array<std::pair<ShipType, ShipType>, 4> circle{ { { ShipType::Fighter, ShipType::Bomber },
                                                                         { ShipType::Bomber, ShipType::Battleship },
                                                                         { ShipType::Battleship, ShipType::Destroyer },
                                                                         { ShipType::Destroyer, ShipType::Fighter } } };
            for( const auto& [ winner, loser ] : circle )
            {
                const std::string names = shipDefinition( winner )->mName + " beats " + shipDefinition( loser )->mName;
                runner.check( winsFight( winner, loser ), names + " at the same upkeep" );
                runner.check( !winsFight( loser, winner ), names + " also when it is attacked" );
            }

            // A fighter fires at the bomber first, although a scout is nearer.
            TestMatch match;
            match.mWorld.mBuildings.clear();
            const std::uint32_t fighter = match.addShip( kPlayer, ShipType::Fighter, {} );
            const std::uint32_t bomber  = match.addShip( kOpponent, ShipType::Bomber, { 0.0, 7.0 } );
            const std::uint32_t scout   = match.addShip( kOpponent, ShipType::Scout, { 4.0, 0.0 } );
            match.mRules.updateCombat( match.mWorld, 0.01 );
            const Ship& shooter = *match.mWorld.findShip( fighter );
            runner.check( match.mWorld.findShip( scout )->mHitPoints == shipDefinition( ShipType::Scout )->mHitPoints
                          && match.mWorld.findShip( bomber )->mHitPoints < shipDefinition( ShipType::Bomber )->mHitPoints
                          && shooter.mReloadSeconds > 0.0,
                          "a ship fires first at what it is strong against" );
        }

        void testShipPictures( TestRunner& runner )
        {
            // Clockwise from up; y grows downwards.
            const auto course = []( int sixteenth ) {
                const double angle = sixteenth * std::numbers::pi / 8.0;
                return Vec2{ std::sin( angle ), -std::cos( angle ) };
            };
            for( int i = 0; i < 16; ++i )
            {
                const ShipPicture full = shipPicture( course( i ), 16 );
                runner.check( full.mPicture == i && full.mTurnDegrees == 0.0, "sixteen pictures are never turned" );
                const ShipPicture half = shipPicture( course( i ), 8 );
                runner.check( half.mPicture == i / 2 && half.mTurnDegrees == ( i % 2 ) * 22.5,
                              "eight pictures are turned for the directions between them" );
            }
            runner.check( isShipPictureCount( 8 ) && isShipPictureCount( 16 ) && !isShipPictureCount( 12 ), "sheets have 8 or 16" );
        }

        void testEngineTrail( TestRunner& runner )
        {
            for( const Vec2 heading : { Vec2{ 1.0, 0.0 }, Vec2{ 0.0, -1.0 }, Vec2{ -0.6, 0.8 } } )
            {
                const std::vector<EngineGlow> glows = engineTrail( heading, 1, 2.0 );
                runner.check( !glows.empty(), "a flying ship has a trail" );
                double last = 0.0;
                for( const EngineGlow& glow : glows )
                {
                    // Measured backwards along the course.
                    const double behind = -( glow.mX * heading.mX + glow.mY * heading.mY );
                    runner.check( behind > last && glow.mRadius > 0.0 && glow.mOpacity >= 0.0 && glow.mOpacity <= 1.0,
                                  "it leads away behind the ship" );
                    last = behind;
                }
            }
            runner.check( engineTrail( { 1.0, 0.0 }, 1, 2.0 ).back().mX != engineTrail( { 1.0, 0.0 }, 1, 2.1 ).back().mX, "it flickers" );
        }

    } // namespace

    void testShips( TestRunner& runner )
    {
        testCounters( runner );
        testShipConstruction( runner );
        testDiscovery( runner );
        testRadar( runner );
        testMovement( runner );
        testCombat( runner );
        testExplosions( runner );
        testCollisions( runner );
        testShipGroups( runner );
        testShipPictures( runner );
        testEngineTrail( runner );
    }

} // namespace gm::test
