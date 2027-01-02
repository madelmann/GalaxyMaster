// library includes
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "render/BuildingLights.hpp"
#include "render/Smoke.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/SpecialSites.hpp"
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
            const Vec2          site     = *match.mRules.findBuildingSite( match.mWorld, kPlayer, planetId, BuildingType::TradingPost );
            const auto place = [ & ]( std::uint32_t factionId, std::uint32_t namedPlanetId, const Vec2& position, BuildingType type ) {
                return match.mRules.execute( match.mWorld, PlaceBuilding{ factionId, namedPlanetId, position, type } );
            };

            runner.check( !place( kOpponent, planetId, site, BuildingType::TradingPost ), "nobody can build on another player's planet" );
            runner.check( !place( kPlayer, match.homeworld( kOpponent ).mId, site, BuildingType::TradingPost ),
                          "the position must be on the named planet" );
            // The iron mine has the trading post's footprint, so only the lock can refuse it.
            runner.check( !place( kPlayer, planetId, site, BuildingType::IronMine ), "a locked building cannot be ordered" );
            runner.check( !place( kPlayer, planetId, site, BuildingType::CommandCenter ), "a planet has only one command centre" );
            const Vec2 center = match.positionOf( planetId, match.mWorld.mBuildings[ planetId ].front() );
            runner.check( !place( kPlayer, planetId, center, BuildingType::TradingPost ), "buildings cannot overlap" );

            // Water anywhere under the footprint blocks a site.
            PlanetMap&      map = match.mWorld.mPlanetMaps.at( planetId );
            const PlanetMap dry = map;
            int             x   = 0;
            int             y   = 0;
            planetMapTileAtWorldPosition( match.homeworld( kPlayer ), map, site, x, y );
            const TileOffset corner                          = buildingDefinition( BuildingType::TradingPost )->mSurface.mFootprint.front();
            map.at( x + corner.mX, y + corner.mY ).mPassable = false;
            runner.check( !place( kPlayer, planetId, site, BuildingType::TradingPost ), "water blocks a building" );
            map = dry;

            match.faction( kPlayer ).mResources.mCredits = 0.0;
            runner.check( !place( kPlayer, planetId, site, BuildingType::TradingPost ), "a player without credits cannot build" );
            match.faction( kPlayer ).mResources.mCredits = 1.0;
            runner.check( place( kPlayer, planetId, site, BuildingType::TradingPost ), "with credits the same order is accepted" );
            runner.check( !place( kPlayer, planetId, site, BuildingType::TradingPost ), "a queued order already occupies its site" );

            while( match.queue( planetId ).size() < WorldRules::kMaxBuildQueueLength )
            {
                if( !match.order( kPlayer, planetId, BuildingType::TradingPost ) )
                    break;
            }
            runner.check( WorldRules::isBuildQueueFull( match.mWorld, planetId ), "the queue can be filled" );
            runner.check( !match.order( kPlayer, planetId, BuildingType::TradingPost ), "a full queue takes no more orders" );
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

        void testSpecialSites( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t planetId = match.homeworld( kPlayer ).mId;
            const Planet&       planet   = match.homeworld( kPlayer );
            PlanetMap&          map      = match.mWorld.mPlanetMaps.at( planetId );
            const auto          siteOf   = [ & ]( SiteKind kind ) {
                return *std::find_if( map.mSites.begin(), map.mSites.end(),
                                                 [ kind ]( const SpecialSite& site ) { return site.mKind == kind; } );
            };
            const SpecialSite power   = siteOf( SiteKind::PowerSource );
            const Vec2        middle  = planetMapTileCenter( planet, map, power.mTileX, power.mTileY );
            const auto        preview = [ & ]( BuildingType type, const Vec2& position ) {
                return *match.mRules.previewBuilding( match.mWorld, kPlayer, position, type );
            };
            runner.check( preview( BuildingType::Windtrap, middle ).mCanPlace, "a power plant can stand on a power source in the water" );
            runner.check( !preview( BuildingType::TradingPost, middle ).mCanPlace
                          && !preview( BuildingType::DrillingTower, middle ).mCanPlace,
                          "other buildings cannot" );
            // From every tile of the site the building moves to where it gets the bonus.
            bool isMoved = true;
            for( const TileOffset& offset : siteArea( power ).mFootprint )
            {
                const Vec2 position = planetMapTileCenter( planet, map, power.mTileX + offset.mX, power.mTileY + offset.mY );
                isMoved = isMoved && matchingSite( map, preview( BuildingType::Windtrap, position ).mBuilding, SiteKind::PowerSource );
            }
            runner.check( isMoved, "a building moves onto the site under the pointer" );

            runner.check( match.order( kPlayer, planetId, BuildingType::Windtrap )
                          && matchingSite( map, match.queue( planetId ).front().mBuilding, SiteKind::PowerSource ),
                          "a matching site is the first choice" );
            // A building without a matching site leaves them free.
            match.order( kPlayer, planetId, BuildingType::TradingPost );
            const BuildingInstance& post = match.queue( planetId ).back().mBuilding;
            runner.check( std::none_of( map.mSites.begin(), map.mSites.end(),
                                        [ &post ]( const SpecialSite& site ) { return footprintsOverlap( post, siteArea( site ) ); } ),
                          "other buildings keep special sites free" );
            // Without the site the same place is just water.
            const Vec2 taken = match.positionOf( planetId, match.queue( planetId ).front().mBuilding );
            match.mWorld.mConstructionQueues.clear();
            map.mSites.clear();
            runner.check( !preview( BuildingType::Windtrap, taken ).mCanPlace, "elsewhere water blocks power plants, too" );
        }

    } // namespace

    namespace
    {

        void testReplacing( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t planetId = match.homeworld( kPlayer ).mId;
            match.faction( kPlayer ).mTechnologies.push_back(
            buildingDefinition( BuildingType::FusionReactor )->mRequiredTechnology.value() );
            match.faction( kPlayer ).mResources.mCredits = 10000.0;
            const BuildingInstance windtrap              = match.addBuilding( planetId, BuildingType::Windtrap );
            const Vec2             position              = match.positionOf( planetId, windtrap );
            const auto             preview               = [ & ]( BuildingType type ) {
                return *match.mRules.previewBuilding( match.mWorld, kPlayer, position, type );
            };
            runner.check( !preview( BuildingType::Windtrap ).mCanPlace, "nothing replaces its own kind" );
            runner.check( !preview( BuildingType::LargeStarport ).mCanPlace, "nothing replaces an unrelated building" );

            runner.check( match.mRules.execute( match.mWorld, PlaceBuilding{ kPlayer, planetId, position, BuildingType::FusionReactor } ),
                          "a stronger variant is ordered over a weaker one" );
            runner.check( match.buildingCount( planetId, BuildingType::Windtrap ) == 1, "the old one works meanwhile" );
            runner.check( !preview( BuildingType::FusionReactor ).mCanPlace, "it is replaced only once" );
            match.faction( kPlayer ).mShortcuts.mInstantBuildings                     = true;
            match.mWorld.mConstructionQueues[ planetId ].front().mAccumulatedIndustry = buildingDefinition( BuildingType::FusionReactor )
                                                                                        ->mIndustryRequired;
            match.advance( 0.25 );
            runner.check( match.buildingCount( planetId, BuildingType::Windtrap ) == 0
                          && match.buildingCount( planetId, BuildingType::FusionReactor ) == 1,
                          "and makes way when the new one is complete" );
        }

        void testSmoke( TestRunner& runner )
        {
            runner.check( damageSmoke( 0.0 ) == 0.0 && damageSmoke( 0.1 ) == 0.0, "light damage does not smoke" );
            runner.check( damageSmoke( 0.8 ) > damageSmoke( 0.4 ) && damageSmoke( 0.4 ) > 0.0, "heavier damage smokes more" );
            runner.check( smokePuffs( 1, 3.0, 0.0 ).empty(), "no smoke without strength" );
            const std::vector<SmokePuff> puffs = smokePuffs( 1, 3.0, 0.5 );
            const std::vector<SmokePuff> again = smokePuffs( 1, 3.0, 0.5 );
            const std::vector<SmokePuff> later = smokePuffs( 1, 3.5, 0.5 );
            runner.check( !puffs.empty() && again.size() == puffs.size() && later.size() == puffs.size(), "a column keeps its clouds" );
            runner.check( again.front().mY == puffs.front().mY && later.front().mY != puffs.front().mY,
                          "the clouds move with the time, and only with it" );
            for( const SmokePuff& puff : puffs )
                runner.check( puff.mY <= 0.0 && puff.mOpacity >= 0.0 && puff.mOpacity <= 1.0 && puff.mRadius > 0.0,
                              "clouds rise from their source" );
        }

        void testLights( TestRunner& runner )
        {
            // Every building that can be built has lights on both kinds of pictures.
            for( int i = 0; i <= static_cast<int>( BuildingType::CannonTower ) + 8; ++i )
            {
                const auto type = static_cast<BuildingType>( i );
                if( !buildingDefinition( type ) || type == BuildingType::Barracks )
                    continue;
                for( const bool isAlien : { false, true } )
                {
                    runner.check( !buildingLights( type, isAlien ).empty(), "a building has lights" );
                    for( const BuildingLight& light : buildingLights( type, isAlien ) )
                        runner.check( light.mX >= 0.0F && light.mX <= 1.0F && light.mY >= 0.0F && light.mY <= 1.0F,
                                      "the lights lie on the picture" );
                }
            }
            // The times at which each light of a building comes on, in one minute.
            const auto flashes = []( std::span<const BuildingLight> lights, bool isBuildingShip ) {
                std::vector<std::pair<double, std::size_t>> found;
                for( std::size_t i = 0; i < lights.size(); ++i )
                {
                    for( int step = 1; step < 6000; ++step )
                    {
                        if( lightBrightness( lights, i, step * 0.01, 1, isBuildingShip ) > 0.0
                            && lightBrightness( lights, i, ( step - 1 ) * 0.01, 1, isBuildingShip ) == 0.0 )
                            found.emplace_back( step * 0.01, i );
                    }
                }
                std::ranges::sort( found );
                return found;
            };
            const auto isEven = []( const std::vector<std::pair<double, std::size_t>>& found ) {
                for( std::size_t i = 2; i < found.size(); ++i )
                {
                    const double gap = found[ i ].first - found[ i - 1 ].first;
                    if( std::abs( gap - ( found[ 1 ].first - found[ 0 ].first ) ) > 0.03 )
                        return false;
                }
                return found.size() > 2;
            };

            const auto tower = buildingLights( BuildingType::DrillingTower, false );
            runner.check( isEven( flashes( tower, false ) ), "the lamps of a building take turns at even intervals" );

            const auto starport = buildingLights( BuildingType::Starport, false );
            const auto idle     = flashes( starport, false );
            const auto busy     = flashes( starport, true );
            const auto isRed    = [ & ]( const auto& flash ) { return starport[ flash.second ].mColor == LightColor::Red; };
            runner.check( std::ranges::none_of( idle, isRed ), "the red lamps of an idle Starport are dark" );
            runner.check( std::ranges::any_of( busy, isRed ), "the red lamps run while a ship is built" );
            runner.check( isEven( idle ) && isEven( busy ), "the lamps of the Starport run at even intervals" );
            // Counterclockwise on the screen, where y points down.
            for( std::size_t i = 1; i < idle.size(); ++i )
            {
                const BuildingLight& from = starport[ idle[ i - 1 ].second ];
                const BuildingLight& to   = starport[ idle[ i ].second ];
                runner.check( ( from.mX - 0.5F ) * ( to.mY - 0.36F ) - ( from.mY - 0.36F ) * ( to.mX - 0.5F ) < 0.0F,
                              "the lamps of the Starport run counterclockwise" );
            }

            const auto reactor  = buildingLights( BuildingType::FusionReactor, false );
            bool       together = reactor.size() == 2;
            for( double seconds = 0.0; together && seconds < 12.0; seconds += 0.05 )
                together = lightBrightness( reactor, 0, seconds, 1, false ) == lightBrightness( reactor, 1, seconds, 1, false );
            runner.check( together, "the core and the top of the reactor glow as one" );
        }

    } // namespace

    void testConstruction( TestRunner& runner )
    {
        testReplacing( runner );
        testSmoke( runner );
        testLights( runner );
        testProgress( runner );
        testRefusedOrders( runner );
        testCancelling( runner );
        testDebugShortcuts( runner );
        testPrices( runner );
        testDemolishing( runner );
        testSpecialSites( runner );
    }

} // namespace gm::test
