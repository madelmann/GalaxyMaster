// library includes
#include <optional>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        void testCancelling( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t planetId = match.homeworld( kPlayer ).mId;
            match.order( kPlayer, planetId, BuildingType::Windtrap );
            match.order( kPlayer, planetId, BuildingType::DrillingTower );
            match.advance( 2.0 );
            const ConstructionOrder first  = match.queue( planetId )[ 0 ];
            const std::uint32_t     second = match.queue( planetId )[ 1 ].mId;
            const Vec2              site   = match.positionOf( planetId, first.mBuilding );

            runner.check( !match.mRules.execute( match.mWorld, CancelConstruction{ kOpponent, planetId, first.mId } ),
                          "an opponent cannot cancel the player's order" );
            runner.check( match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, planetId, first.mId } ),
                          "the player can cancel the order in progress" );
            runner.check( match.queue( planetId ).size() == 1 && match.queue( planetId )[ 0 ].mId == second, "the next order moves up" );
            runner.check( match.mRules.execute( match.mWorld, PlaceBuilding{ kPlayer, planetId, site, BuildingType::Windtrap } ),
                          "a cancelled order frees its site" );
            runner.check( !match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, planetId, first.mId } ),
                          "an order cannot be cancelled twice" );
        }

        void testDemolishing( TestRunner& runner )
        {
            TestMatch              match;
            const std::uint32_t    planetId = match.homeworld( kPlayer ).mId;
            const BuildingInstance center   = match.mWorld.mBuildings[ planetId ].front();
            const BuildingInstance windtrap = match.addBuilding( planetId, BuildingType::Windtrap );
            const Vec2             site     = match.positionOf( planetId, windtrap );
            const double           credits  = match.faction( kPlayer ).mResources.mCredits;

            runner.check( !match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, match.positionOf( planetId, center ) } ),
                          "the command centre cannot be demolished" );
            runner.check( !match.mRules.execute( match.mWorld, DemolishBuilding{ kOpponent, site } ),
                          "an opponent cannot demolish the player's building" );
            runner.check( match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, site } ), "the player can demolish a building" );
            runner.check( match.buildingCount( planetId, BuildingType::Windtrap ) == 0, "a demolished building is gone" );
            runner.checkNear( match.faction( kPlayer ).mResources.mCredits, credits, "demolishing gives no refund" );

            match.order( kPlayer, planetId, BuildingType::Windtrap );
            const Vec2 unfinished = match.positionOf( planetId, match.queue( planetId )[ 0 ].mBuilding );
            runner.check( match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, unfinished } ) && match.queue( planetId ).empty(),
                          "demolishing an unfinished building removes its order" );
        }

        void testProgress( TestRunner& runner )
        {
            TestMatch     match;
            const Planet& planet  = match.homeworld( kPlayer );
            const double  credits = match.faction( kPlayer ).mResources.mCredits;
            const double  seconds = buildingDefinition( BuildingType::Windtrap )->mIndustryRequired
                                   / economy::colonyOutput( match.mWorld, planet ).mIndustry;
            runner.check( match.order( kPlayer, planet.mId, BuildingType::Windtrap ), "a building can be ordered" );
            runner.check( match.order( kPlayer, planet.mId, BuildingType::Windtrap ), "a second one can wait in the queue" );
            runner.checkNear( match.faction( kPlayer ).mResources.mCredits, credits, "ordering costs no credits" );
            const std::uint32_t orderId = match.queue( planet.mId ).front().mId;

            match.advance( seconds - 0.5 );
            runner.check( match.buildingCount( planet.mId, BuildingType::Windtrap ) == 0, "a building is not finished early" );
            runner.checkNear( match.queue( planet.mId ).back().mAccumulatedIndustry, 0.0, "a waiting order makes no progress" );
            match.advance( 1.0 );
            runner.check( match.buildingCount( planet.mId, BuildingType::Windtrap ) == 1, "industry finishes the building in time" );
            runner.check( match.mWorld.findBuilding( planet.mId, orderId ) != nullptr, "a finished building keeps its ID" );
            runner.check( match.queue( planet.mId ).size() == 1, "a finished order leaves the queue" );
        }

        void testRefusedOrders( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t planetId = match.homeworld( kPlayer ).mId;
            const Vec2          site     = *match.mRules.findBuildingSite( match.mWorld, kPlayer, planetId, BuildingType::Windtrap );
            const auto place = [ & ]( std::uint32_t factionId, std::uint32_t namedPlanetId, const Vec2& position, BuildingType type ) {
                return match.mRules.execute( match.mWorld, PlaceBuilding{ factionId, namedPlanetId, position, type } );
            };

            runner.check( !place( kOpponent, planetId, site, BuildingType::Windtrap ), "nobody can build on another player's planet" );
            runner.check( !place( kPlayer, match.homeworld( kOpponent ).mId, site, BuildingType::Windtrap ),
                          "the position must be on the named planet" );
            // The iron mine has the windtrap's footprint, so only the lock can refuse it.
            runner.check( !place( kPlayer, planetId, site, BuildingType::IronMine ), "a locked building cannot be ordered" );
            runner.check( !place( kPlayer, planetId, site, BuildingType::CommandCenter ), "a planet has only one command centre" );
            const Vec2 center = match.positionOf( planetId, match.mWorld.mBuildings[ planetId ].front() );
            runner.check( !place( kPlayer, planetId, center, BuildingType::Windtrap ), "buildings cannot overlap" );

            // Water anywhere under the footprint blocks a site.
            PlanetMap&      map = match.mWorld.mPlanetMaps.at( planetId );
            const PlanetMap dry = map;
            int             x   = 0;
            int             y   = 0;
            planetMapTileAtWorldPosition( match.homeworld( kPlayer ), map, site, x, y );
            const TileOffset corner                          = buildingDefinition( BuildingType::Windtrap )->mSurface.mFootprint.front();
            map.at( x + corner.mX, y + corner.mY ).mPassable = false;
            runner.check( !place( kPlayer, planetId, site, BuildingType::Windtrap ), "water blocks a building" );
            map = dry;

            match.faction( kPlayer ).mResources.mCredits = 0.0;
            runner.check( !place( kPlayer, planetId, site, BuildingType::Windtrap ), "a player without credits cannot build" );
            match.faction( kPlayer ).mResources.mCredits = 1.0;
            runner.check( place( kPlayer, planetId, site, BuildingType::Windtrap ), "with credits the same order is accepted" );
            runner.check( !place( kPlayer, planetId, site, BuildingType::Windtrap ), "a queued order already occupies its site" );

            while( match.queue( planetId ).size() < WorldRules::kMaxBuildQueueLength )
            {
                if( !match.order( kPlayer, planetId, BuildingType::Windtrap ) )
                    break;
            }
            runner.check( WorldRules::isBuildQueueFull( match.mWorld, planetId ), "the queue can be filled" );
            runner.check( !match.order( kPlayer, planetId, BuildingType::Windtrap ), "a full queue takes no more orders" );
        }

        void testPrices( TestRunner& runner )
        {
            TestMatch                 match;
            const std::uint32_t       home     = match.homeworld( kPlayer ).mId;
            const BuildingDefinition& refinery = *buildingDefinition( BuildingType::Refinery );
            double&                   credits  = match.faction( kPlayer ).mResources.mCredits;
            credits                            = refinery.mPrice * 2.0;
            runner.check( !match.order( kPlayer, home, refinery.mType ) && credits == refinery.mPrice * 2.0,
                          "a locked building costs nothing" );
            match.faction( kPlayer ).mTechnologies = { Technology::Mining, Technology::HeavyIndustry };
            credits                                = refinery.mPrice - 1.0;
            runner.check( !match.order( kPlayer, home, refinery.mType ), "no building without the credits for its price" );
            credits = refinery.mPrice;
            runner.check( match.order( kPlayer, home, refinery.mType ), "the last credits can pay for a building" );
            runner.checkNear( credits, 0.0, "the price is paid with the order" );
            runner.check( match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, home, match.queue( home ).front().mId } ),
                          "a paid building can be cancelled" );
            runner.checkNear( credits, refinery.mPrice, "a cancelled building is refunded" );
            credits = refinery.mPrice;

            match.order( kPlayer, home, refinery.mType );
            const Vec2 site = match.positionOf( home, match.queue( home ).front().mBuilding );
            match.mRules.execute( match.mWorld, DemolishBuilding{ kPlayer, site } );
            runner.checkNear( credits, refinery.mPrice, "demolishing an unfinished building refunds it too" );
            credits = refinery.mPrice;

            match.faction( kPlayer ).mShortcuts.mFreeOrders = true;
            match.order( kPlayer, home, refinery.mType );
            runner.checkNear( credits, refinery.mPrice, "with the debug shortcut a building is free" );
            match.mRules.execute( match.mWorld, CancelConstruction{ kPlayer, home, match.queue( home ).front().mId } );
            runner.checkNear( credits, refinery.mPrice, "and gives no refund" );
        }

        // Each shortcut works for its owner alone and does not bring another one along.
        void testDebugShortcuts( TestRunner& runner )
        {
            constexpr double kStep = 1.0 / 60.0;
            for( int shortcut = 0; shortcut < 5; ++shortcut )
            {
                TestMatch match;
                Faction&  player  = match.faction( kPlayer );
                player.mShortcuts = { shortcut == 1, shortcut == 2, shortcut == 3, shortcut == 4 };
                const auto isOn = [ shortcut ]( int number, std::uint32_t factionId ) { return shortcut == number && factionId == kPlayer; };
                for( const std::uint32_t factionId : { kPlayer, kOpponent } )
                {
                    Faction&            faction    = match.faction( factionId );
                    const std::uint32_t planetId   = match.homeworld( factionId ).mId;
                    const std::uint32_t starportId = match.addBuilding( planetId, BuildingType::Starport ).mId;
                    faction.mTechnologies          = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
                    const double before            = faction.mResources.mCredits;
                    runner.check( match.order( factionId, planetId, BuildingType::Windtrap )
                                  && match.mRules.execute( match.mWorld, BuildShip{ factionId, planetId, starportId, ShipType::Scout } ),
                                  "orders are given as usual" );
                    runner.check( ( faction.mResources.mCredits == before ) == isOn( 4, factionId ), "only free orders cost nothing" );
                    match.advance( kStep, kStep );
                    runner.check( ( match.buildingCount( planetId, BuildingType::Windtrap ) == 1 ) == isOn( 1, factionId ),
                                  "only instant buildings are completed at once" );
                    runner.check( match.mWorld.mShipQueues.contains( starportId ) != isOn( 2, factionId ),
                                  "only instant ships are completed at once" );

                    faction.mTechnologies = {};
                    runner.check( !match.mRules.execute( match.mWorld, SelectResearch{ factionId, Technology::Rocketry } ),
                                  "no shortcut skips required technologies" );
                    match.mRules.execute( match.mWorld, SelectResearch{ factionId, Technology::Mining } );
                    runner.check( hasTechnology( faction, Technology::Mining ) == isOn( 3, factionId )
                                  && faction.mCurrentResearch.has_value() != isOn( 3, factionId ) && faction.mResearchPoints == 0.0,
                                  "only instant research is completed at once" );
                }
                runner.check( !match.order( kPlayer, match.homeworld( kPlayer ).mId, BuildingType::CommandCenter ),
                              "all other rules still apply" );
            }
        }

    } // namespace

    void testConstruction( TestRunner& runner )
    {
        testProgress( runner );
        testRefusedOrders( runner );
        testCancelling( runner );
        testDebugShortcuts( runner );
        testPrices( runner );
        testDemolishing( runner );
    }

} // namespace gm::test
