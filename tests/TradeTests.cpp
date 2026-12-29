// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "ui/TradeWindow.hpp"
#include "world/Buildings.hpp"

namespace gm::test
{
    namespace
    {

        // The player's homeworld is busy and can buy from a neutral planet.
        struct Market
        {
            TestMatch     mMatch;
            std::uint32_t mNeutralId{ mMatch.neutralFaction() };
            std::uint32_t mSellerId{ mMatch.homeworld( mNeutralId ).mId };
            std::uint32_t mHomeId{ mMatch.homeworld( kPlayer ).mId };

            Market()
            {
                mMatch.revealGalaxy();
                mMatch.setRelation( kPlayer, mNeutralId, Attitude::Friendly );
                mMatch.setRelation( kOpponent, mNeutralId, Attitude::Friendly );
                mMatch.order( kPlayer, mHomeId, BuildingType::Laboratory );
                sell( mNeutralId, mSellerId, own( mSellerId ) * 0.5 );
            }

            bool sell( std::uint32_t factionId, std::uint32_t planetId, double amount )
            {
                return mMatch.mRules.execute( mMatch.mWorld, SetTradeOffer{ factionId, planetId, amount } );
            }

            bool set( double amount, std::uint32_t receiverId = 0 )
            {
                return mMatch.mRules.execute( mMatch.mWorld,
                                              SetTradeRoute{ kPlayer, mSellerId, receiverId == 0 ? mHomeId : receiverId, amount } );
            }
            double own( std::uint32_t planetId )
            {
                return economy::colonyOutput( mMatch.mWorld, *mMatch.mWorld.findPlanet( planetId ) ).mIndustry;
            }
            double offer()
            {
                return trade::offeredIndustry( mMatch.mWorld, *mMatch.mWorld.findPlanet( mSellerId ) );
            }
            trade::RouteState state()
            {
                return trade::routeStates( mMatch.mWorld ).at( 0 );
            }
        };

        void testEnd( TestRunner& runner )
        {
            Market market;
            market.set( 1.0 );
            diplomacy::startWar( market.mMatch.mWorld, kPlayer, market.mNeutralId );
            runner.checkNear( market.state().mAmount, 0.0, "war stops the trade at once" );
            market.mMatch.advance( 0.25 );
            runner.check( market.mMatch.mWorld.mTradeRoutes.empty(), "and ends the route" );
            runner.check( !market.set( 1.0 ), "enemies do not trade" );
            market.mMatch.setRelation( kPlayer, market.mNeutralId, Attitude::Neutral );
            runner.check( !market.set( 1.0 ), "neither do neutral factions" );

            Market lost;
            lost.set( 1.0 );
            lost.mMatch.homeworld( kPlayer ).mOwnerFactionId = kOpponent;
            lost.mMatch.mRules.updateConstruction( lost.mMatch.mWorld, 0.25 );
            runner.check( lost.mMatch.mWorld.mTradeRoutes.empty(), "a route does not pass to a conqueror" );
        }

        void testExchange( TestRunner& runner )
        {
            Market market;
            market.mMatch.order( market.mNeutralId, market.mSellerId, BuildingType::Laboratory );
            const double amount = 2.0;
            runner.check( market.set( amount ), "a neutral planet sells industry" );
            Faction&     player        = market.mMatch.faction( kPlayer );
            Faction&     neutral       = market.mMatch.faction( market.mNeutralId );
            const double playerBefore  = player.mResources.mCredits;
            const double neutralBefore = neutral.mResources.mCredits;
            const double seconds       = 4.0;
            // Only this step, so that no other income gets in the way.
            market.mMatch.mRules.updateConstruction( market.mMatch.mWorld, seconds );
            const double price = amount * trade::kPricePerPoint * seconds;
            runner.checkNear( market.mMatch.queue( market.mHomeId ).at( 0 ).mAccumulatedIndustry,
                              ( market.own( market.mHomeId ) + amount ) * seconds, "bought industry speeds up construction" );
            runner.checkNear( market.mMatch.queue( market.mSellerId ).at( 0 ).mAccumulatedIndustry,
                              ( market.own( market.mSellerId ) - amount ) * seconds, "the seller gives it up" );
            runner.checkNear( player.mResources.mCredits, playerBefore - price, "the buyer pays" );
            runner.checkNear( neutral.mResources.mCredits, neutralBefore + price, "the seller gets the same credits" );
            runner.checkNear( trade::creditBalance( market.mMatch.mWorld, kPlayer ), -amount * trade::kPricePerPoint,
                              "the balance shows the running costs" );

            runner.check( market.set( 1.0 ) && market.mMatch.mWorld.mTradeRoutes.size() == 1, "a second order changes the route" );
            runner.check( market.set( 0.0 ) && market.mMatch.mWorld.mTradeRoutes.empty(), "an amount of 0 ends it" );
        }

        void testLimits( TestRunner& runner )
        {
            Market market;
            market.set( 1000.0 );
            runner.checkNear( market.state().mAmount, market.offer(), "no more is traded than the seller offers" );
            runner.check( market.state().mLimit == trade::RouteLimit::Offer, "and the route says why" );

            // A receiver that produces next to nothing itself.
            market.mMatch.homeworld( kPlayer ).mIndustryRichness = 0.1;
            runner.checkNear( market.state().mAmount, market.own( market.mHomeId ) * trade::kReceiverShare,
                              "a planet can only receive a share of its own industry" );
            runner.check( market.state().mLimit == trade::RouteLimit::Receiver, "and the route says that too" );
            market.mMatch.homeworld( kPlayer ).mIndustryRichness = 1.0;

            // Two buyers share one offer.
            market.mMatch.order( kOpponent, market.mMatch.homeworld( kOpponent ).mId, BuildingType::Laboratory );
            market.mMatch.mRules.execute( market.mMatch.mWorld,
                                          SetTradeRoute{ kOpponent, market.mSellerId, market.mMatch.homeworld( kOpponent ).mId, 1000.0 } );
            const std::vector<trade::RouteState> states = trade::routeStates( market.mMatch.mWorld );
            runner.check( states.size() == 2 && states[ 0 ].mAmount + states[ 1 ].mAmount <= market.offer() + 1e-9,
                          "nothing is sold twice" );
        }

        void testPauses( TestRunner& runner )
        {
            Market idle;
            idle.set( 1.0 );
            idle.mMatch.mWorld.mConstructionQueues.clear();
            const double credits = idle.mMatch.faction( kPlayer ).mResources.mCredits;
            idle.mMatch.mRules.updateConstruction( idle.mMatch.mWorld, 1.0 );
            runner.checkNear( idle.mMatch.faction( kPlayer ).mResources.mCredits, credits, "without construction nothing is paid" );
            runner.check( idle.state().mLimit == trade::RouteLimit::NoConstruction && idle.mMatch.mWorld.mTradeRoutes.size() == 1,
                          "the route only pauses" );

            Market poor;
            poor.set( 1000.0 );
            Faction& buyer            = poor.mMatch.faction( kPlayer );
            buyer.mResources.mCredits = 1.0;
            runner.check( poor.state().mLimit == trade::RouteLimit::Credits, "few credits slow the trade down" );
            for( int step = 0; step < 40; ++step )
                poor.mMatch.mRules.updateConstruction( poor.mMatch.mWorld, 0.25 );
            runner.check( buyer.mResources.mCredits > 0.0, "trade alone never uses up the last credits" );
            buyer.mResources.mCredits = 0.0;
            runner.checkNear( poor.state().mAmount, 0.0, "without credits the route pauses" );
        }

        void testOffers( TestRunner& runner )
        {
            Market              market;
            WorldState&         world   = market.mMatch.mWorld;
            const std::uint32_t rivalId = market.mMatch.homeworld( kOpponent ).mId;
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            market.mMatch.order( kOpponent, rivalId, BuildingType::Laboratory );
            runner.check( !market.sell( kPlayer, rivalId, 1.0 ) && !market.sell( kPlayer, market.mHomeId, -1.0 )
                          && !market.sell( kPlayer, market.mHomeId, std::nan( "" ) ),
                          "only real amounts of an own planet can be offered" );
            runner.check( market.sell( kPlayer, market.mHomeId, 2.0 ), "the player can offer industry" );
            runner.check( market.mMatch.mRules.execute( world, SetTradeRoute{ kOpponent, market.mHomeId, rivalId, 1000.0 } ),
                          "and a friendly opponent buys it" );
            runner.checkNear( market.state().mAmount, 2.0, "but no more than is offered" );
            runner.checkNear( trade::creditBalance( world, kPlayer ), 2.0 * trade::kPricePerPoint, "which earns credits" );
            market.sell( kPlayer, market.mHomeId, 1000.0 );
            runner.checkNear( trade::offeredIndustry( world, market.mMatch.homeworld( kPlayer ) ), market.own( market.mHomeId ),
                              "a planet cannot sell more than it produces" );

            runner.check( tradeOffers( world, kPlayer ) == std::vector<std::uint32_t>{ market.mHomeId }, "the window lists own planets" );
            market.sell( kPlayer, market.mHomeId, 0.0 );
            runner.check( !adjustedOffer( world, kPlayer, market.mHomeId, -1 ), "an offer cannot be negative" );
            int steps = 0;
            while( const std::optional<SetTradeOffer> offer = adjustedOffer( world, kPlayer, market.mHomeId, 1 ) )
            {
                market.mMatch.mRules.execute( world, *offer );
                if( ++steps > 1000 )
                    break;
            }
            runner.check( steps > 0 && steps < 1000 && market.mMatch.homeworld( kPlayer ).mIndustryOffer >= market.own( market.mHomeId ),
                          "it can be raised to the output" );
        }

        void testOpponents( TestRunner& runner )
        {
            Market              market;
            WorldState&         world   = market.mMatch.mWorld;
            const std::uint32_t rivalId = market.mMatch.homeworld( kOpponent ).mId;
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            market.mMatch.faction( kOpponent ).mResources.mCredits = 100000.0;
            market.sell( market.mNeutralId, market.mSellerId, 0.0 );
            market.sell( kPlayer, market.mHomeId, 5.0 );
            const auto think = [ & ]() {
                NeutralAI ai;
                ai.configure( kOpponent, rivalId, AIProfile::Settler, 0.0 );
                for( const GameCommand& command : ai.update( world, market.mMatch.mRules, 2.0 ) )
                    runner.check( market.mMatch.mRules.execute( world, command ), "the AI only gives orders the rules allow" );
            };
            think();
            runner.checkNear( trade::offeredIndustry( world, market.mMatch.homeworld( kOpponent ) ), market.own( rivalId ),
                              "an idle planet of the AI offers all its industry" );
            think();
            const TradeRoute* route = trade::findRoute( world, kOpponent, market.mHomeId );
            runner.check( route && route->mReceiverPlanetId == rivalId, "an AI that builds buys from its friends" );
            think();
            runner.check( trade::offeredIndustry( world, market.mMatch.homeworld( kOpponent ) ) < market.own( rivalId ),
                          "and keeps most of its own industry" );
            market.sell( market.mNeutralId, market.mSellerId, 4.0 );
            think();
            runner.check( trade::findRoute( world, kOpponent, market.mSellerId ), "a second seller can supply the same planet" );
            market.mMatch.faction( kOpponent ).mResources.mCredits = 10.0;
            think();
            runner.check( !trade::findRoute( world, kOpponent, market.mHomeId ), "it stops buying when credits run short" );
        }

        void testPartners( TestRunner& runner )
        {
            Market market;
            runner.check( !market.set( -1.0 ) && !market.set( std::nan( "" ) ) && !market.set( 0.0 ), "only real amounts start a route" );
            runner.check( !market.set( 1.0, market.mMatch.homeworld( kOpponent ).mId ), "the receiver must be an own planet" );
            runner.check( !market.mMatch.mRules.execute(
                          market.mMatch.mWorld, SetTradeRoute{ kPlayer, market.mMatch.homeworld( kOpponent ).mId, market.mHomeId, 1.0 } ),
                          "opponents at war do not sell" );
            market.mMatch.faction( kPlayer ).mDiscoveredPlanetIds = { market.mHomeId };
            runner.check( !market.set( 1.0 ) && tradePartners( market.mMatch.mWorld, kPlayer ).empty(),
                          "a partner has to be discovered first" );
        }

        void testWindow( TestRunner& runner )
        {
            Market      market;
            WorldState& world = market.mMatch.mWorld;
            runner.check( !tradePartners( world, kPlayer ).empty(), "the window lists the neutral planets" );
            const auto step = [ & ]( int amount, int receiver ) {
                const std::optional<SetTradeRoute> order = adjustedTrade( world, kPlayer, market.mSellerId, amount, receiver );
                return order && market.mMatch.mRules.execute( world, *order );
            };
            runner.check( !step( -1, 0 ) && !step( 0, 1 ), "without a route there is nothing to reduce or send elsewhere" );
            int steps = 0;
            while( steps < 100 && step( 1, 0 ) )
                ++steps;
            const SetTradeRoute full = currentTrade( world, kPlayer, market.mSellerId );
            runner.check( steps > 0 && steps < 100 && full.mAmount >= market.offer() && full.mAmount < market.offer() + 1.0,
                          "the amount can be raised to the offer" );
            runner.check( full.mReceiverPlanetId == market.mHomeId, "a new route goes to the homeworld" );
            runner.check( !step( 0, 1 ), "with one planet there is no other receiver" );

            const std::uint32_t colonyId                  = market.mMatch.freePlanet();
            world.findPlanet( colonyId )->mOwnerFactionId = kPlayer;
            runner.check( step( 0, 1 ) && currentTrade( world, kPlayer, market.mSellerId ).mReceiverPlanetId == colonyId,
                          "the route can go to a colony" );
            runner.check( step( 0, 1 ) && currentTrade( world, kPlayer, market.mSellerId ).mReceiverPlanetId == market.mHomeId,
                          "after the last planet follows the first" );
            while( step( -1, 0 ) )
                --steps;
            runner.check( steps == 0 && world.mTradeRoutes.empty(), "reducing the amount to 0 ends the route" );
        }

    } // namespace

    void testTrade( TestRunner& runner )
    {
        testEnd( runner );
        testExchange( runner );
        testLimits( runner );
        testOffers( runner );
        testOpponents( runner );
        testPartners( runner );
        testPauses( runner );
        testWindow( runner );
    }

} // namespace gm::test
