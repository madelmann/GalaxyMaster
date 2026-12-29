// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "navigation/Movement.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"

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
            match.faction( kPlayer ).mResources.mCredits = -1.0;
            runner.check( !order( kPlayer, port ), "no ships while in debt" );
            match.faction( kPlayer ).mResources.mCredits = 1000.0;

            runner.check( order( kPlayer, port ), "a Starport takes orders for scouts" );
            runner.check( shipQueue( port ) == 1 && match.queue( home ).empty(), "a ship waits in the queue of its Starport" );
            const std::uint32_t orderId = match.mWorld.mShipQueues.at( port ).front().mId;
            runner.check( !match.mRules.execute( match.mWorld, CancelConstruction{ kOpponent, home, orderId } ),
                          "an opponent cannot cancel a ship" );
            runner.check( match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, home, orderId } ) && shipQueue( port ) == 0,
                          "a ship order can be cancelled" );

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
            runner.check( distance( first.mPosition, planet.mPosition ) > planet.mRadius
                          && distance( first.mPosition, planet.mPosition ) < planet.mRadius + scout.mSensorRange,
                          "a new ship starts beside its planet" );
            runner.check( distance( first.mPosition, second.mPosition ) > scout.mRadius, "waiting ships do not cover each other" );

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

            match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, match.positionOf( home, starport ) } );
            runner.check( shipQueue( port ) == 0 && shipQueue( otherPort ) == 1, "demolishing a Starport ends only its own orders" );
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
            while( match.mWorld.mShips[ 1 ].mHasDestination )
            {
                match.advance( 0.25 );
                const double gap = distance( match.mWorld.mShips[ 1 ].mPosition, target->mPosition ) - target->mRadius;
                tooEarly         = tooEarly || ( hasDiscovered( player, target->mId ) && gap > scout.mSensorRange + scout.mSpeed );
            }
            runner.check( hasDiscovered( player, target->mId ), "a ship discovers the planet it flies to" );
            runner.check( !tooEarly, "a planet stays hidden until a ship comes near" );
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

    } // namespace

    void testShips( TestRunner& runner )
    {
        testShipConstruction( runner );
        testDiscovery( runner );
        testMovement( runner );
    }

} // namespace gm::test
