// library includes
#include <algorithm>
#include <cmath>
#include <utility>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/TradeWindow.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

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

            bool sell( std::uint32_t factionId, std::uint32_t planetId, double amount, double price = kDefaultTradePrice )
            {
                return mMatch.mRules.execute( mMatch.mWorld, SetTradeOffer{ factionId, planetId, amount, price } );
            }

            bool set( double amount, std::uint32_t receiverId = 0, double price = kDefaultTradePrice )
            {
                return mMatch.mRules.execute( mMatch.mWorld,
                                              SetTradeRoute{ kPlayer, mSellerId, receiverId == 0 ? mHomeId : receiverId, amount, price } );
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

        void testDiscovery( TestRunner& runner )
        {
            Market              market;
            WorldState&         world   = market.mMatch.mWorld;
            Faction&            player  = market.mMatch.faction( kPlayer );
            Faction&            rival   = market.mMatch.faction( kOpponent );
            const std::uint32_t rivalId = market.mMatch.homeworld( kOpponent ).mId;
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            const auto trades = [ & ]() {
                const bool buys  = trade::canBuyFrom( world, kPlayer, rivalId ) && trade::canBuyResearchFrom( world, kPlayer, kOpponent );
                const bool sells = trade::canBuyFrom( world, kOpponent, market.mHomeId )
                                   && trade::canBuyResearchFrom( world, kOpponent, kPlayer );
                const bool any = trade::canBuyFrom( world, kPlayer, rivalId ) || trade::canBuyResearchFrom( world, kPlayer, kOpponent )
                                 || trade::canBuyFrom( world, kOpponent, market.mHomeId )
                                 || trade::canBuyResearchFrom( world, kOpponent, kPlayer );
                return std::pair( buys && sells, any );
            };
            const std::vector<std::uint32_t> known = player.mDiscoveredPlanetIds;
            rival.mDiscoveredPlanetIds             = { rivalId };
            runner.check( trades().first, "who has discovered a friend can buy from it and sell to it" );
            player.mDiscoveredPlanetIds = { market.mHomeId };
            runner.check( !trades().second, "nobody trades while neither has discovered the other" );
            runner.check( !market.mMatch.mRules.execute( world, SetResearchRoute{ kPlayer, kOpponent, 1.0, 10.0 } ),
                          "the rules refuse such an exchange" );
            rival.mDiscoveredPlanetIds = known;
            runner.check( trades().first, "being discovered is enough too" );
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Neutral );
            runner.check( !trades().second, "but only friends trade" );
        }

        void testNeutralBuyer( TestRunner& runner )
        {
            Market              market;
            WorldState&         world    = market.mMatch.mWorld;
            Faction&            neutral  = market.mMatch.faction( market.mNeutralId );
            const std::uint32_t planet   = market.mSellerId;
            neutral.mDiscoveredPlanetIds = { planet };
            neutral.mResources.mCredits  = 100000.0;
            market.sell( kPlayer, market.mHomeId, 2.0 );
            // Research is traded in whole points, more than some command centres yield.
            market.mMatch.addBuilding( market.mHomeId, BuildingType::Laboratory );
            market.mMatch.mRules.execute( world, SetResearchOffer{ kPlayer, 1.0, 1.0 } );
            const auto think = [ & ]() {
                NeutralAI ai;
                ai.configure( market.mNeutralId, planet, AIProfile::Neutral );
                for( const GameCommand& command : ai.update( world, market.mMatch.mRules, 2.0 ) )
                    runner.check( market.mMatch.mRules.execute( world, command ), "a neutral faction only gives orders the rules allow" );
            };
            think();
            think();
            const TradeRoute* route = trade::findRoute( world, market.mNeutralId, market.mHomeId );
            runner.check( route && route->mReceiverPlanetId == planet, "a neutral planet that builds buys industry from whoever found it" );
            runner.check( trade::findResearchRoute( world, market.mNeutralId, kPlayer ), "and research" );
            const double before = market.mMatch.faction( kPlayer ).mResources.mCredits;
            market.mMatch.mRules.updateConstruction( world, 1.0 );
            runner.check( market.mMatch.faction( kPlayer ).mResources.mCredits > before, "for which it pays" );
            neutral.mResources.mCredits = 10.0;
            think();
            runner.check( !trade::findRoute( world, market.mNeutralId, market.mHomeId ), "it stops when its credits run short" );
        }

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
            const double price = amount * kDefaultTradePrice * seconds;
            runner.checkNear( market.mMatch.queue( market.mHomeId ).at( 0 ).mAccumulatedIndustry,
                              ( market.own( market.mHomeId ) + amount ) * seconds, "bought industry speeds up construction" );
            runner.checkNear( market.mMatch.queue( market.mSellerId ).at( 0 ).mAccumulatedIndustry,
                              ( market.own( market.mSellerId ) - amount ) * seconds, "the seller gives it up" );
            runner.checkNear( player.mResources.mCredits, playerBefore - price, "the buyer pays" );
            runner.checkNear( neutral.mResources.mCredits, neutralBefore + price, "the seller gets the same credits" );
            runner.checkNear( trade::creditBalance( market.mMatch.mWorld, kPlayer ), -amount * kDefaultTradePrice,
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

        void testNotices( TestRunner& runner )
        {
            Market      market;
            WorldState& world = market.mMatch.mWorld;
            NoticeLog   log;
            log.catchUp( world, kPlayer );
            const auto update = [ & ]( double seconds = 0.0 ) -> const std::vector<Notice>& {
                log.update( world, kPlayer, seconds );
                return log.notices();
            };
            const NoticeSubject purchase{ NoticeTopic::Purchase, market.mNeutralId, market.mSellerId };
            const double        amount = std::floor( market.offer() );
            const auto          ask    = [ & ]( double price ) { market.sell( market.mNeutralId, market.mSellerId, amount, price ); };
            const auto          shows  = [ & ]( NoticeType type, const NoticeSubject& subject ) {
                return log.notices().size() == 1 && log.notices()[ 0 ].mType == type && log.notices()[ 0 ].mSubject == subject;
            };

            market.set( amount );
            runner.check( update().empty(), "a running purchase needs no message" );
            ask( 2.0 );
            update();
            runner.check( shows( NoticeType::Important, purchase ), "a risen price is reported with its planet" );
            update( 1000.0 );
            runner.check( shows( NoticeType::Important, purchase ), "and stays" );
            log.dismiss( log.notices().empty() ? 0 : log.notices()[ 0 ].mId );
            runner.check( update( 1000.0 ).empty(), "a dismissed message does not come back" );
            ask( 3.0 );
            runner.check( update().size() == 1, "unless the price changes again" );
            market.set( amount, 0, 3.0 );
            runner.check( update().empty(), "it disappears when the price is accepted" );

            NoticeLog loaded;
            ask( 4.0 );
            loaded.catchUp( world, kPlayer );
            loaded.update( world, kPlayer, 1.0 );
            runner.check( loaded.notices().empty(), "a loaded match does not repeat what is known" );
            market.set( amount, 0, 4.0 );
            update();

            // Credits around zero.
            Faction& player            = market.mMatch.faction( kPlayer );
            player.mResources.mCredits = 0.0;
            update();
            runner.check( shows( NoticeType::Important, { NoticeTopic::Purchase } ), "missing credits are reported" );
            log.dismiss( log.notices().empty() ? 0 : log.notices()[ 0 ].mId );
            for( int i = 0; i < 10; ++i )
            {
                player.mResources.mCredits = i % 2 == 0 ? 10000.0 : 0.0;
                update( 5.0 );
            }
            runner.check( log.notices().empty(), "but not again and again" );
            player.mResources.mCredits = 10000.0;
            update( 1000.0 );
            player.mResources.mCredits = 0.0;
            runner.check( update().size() == 1, "a later shortage is new" );
            player.mResources.mCredits = 10000.0;
            runner.check( update( 1000.0 ).empty(), "its message disappears with it" );

            // The player as seller.
            const std::uint32_t rivalId = market.mMatch.homeworld( kOpponent ).mId;
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            update();
            update( 1000.0 );
            market.sell( kPlayer, market.mHomeId, 2.0 );
            const auto buy = [ & ]( double wanted ) {
                market.mMatch.mRules.execute( world, SetTradeRoute{ kOpponent, market.mHomeId, rivalId, wanted } );
            };
            buy( 1.0 );
            update();
            runner.check( shows( NoticeType::Info, { NoticeTopic::IndustrySale, kOpponent } ), "a new buyer is reported" );
            runner.check( update( 10.0 ).empty(), "for a while" );
            buy( 0.0 );
            update( 10.0 );
            buy( 1.0 );
            runner.check( update().empty(), "a buyer who pauses is not new" );
            buy( 0.0 );
            update( 1000.0 );
            buy( 1.0 );
            runner.check( update().size() == 1, "after a long time it is" );
            market.mMatch.mRules.execute( world, SetResearchOffer{ kPlayer, 1.0, 1.0 } );
            market.mMatch.mRules.execute( world, SetResearchRoute{ kOpponent, kPlayer, 1.0, 1.0 } );
            runner.check( update().size() == 2, "research has its own message" );

            ask( 5.0 );
            update();
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Hostile );
            update();
            runner.check( !log.notices().empty() && log.notices()[ 0 ].mType == NoticeType::Urgent, "urgent messages come first" );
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
            runner.checkNear( trade::creditBalance( world, kPlayer ), 2.0 * kDefaultTradePrice, "which earns credits" );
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
            market.mMatch.faction( kPlayer ).mDiscoveredPlanetIds           = { market.mHomeId };
            market.mMatch.faction( market.mNeutralId ).mDiscoveredPlanetIds = { market.mSellerId };
            runner.check( !market.set( 1.0 ) && tradePartners( market.mMatch.mWorld, kPlayer ).empty(),
                          "a partner has to be discovered first" );
        }

        void testPrices( TestRunner& runner )
        {
            Market      market;
            WorldState& world = market.mMatch.mWorld;
            for( const double price : { 0.0, trade::kMinPrice - 0.5, trade::kMaxPrice + 1.0, std::nan( "" ) } )
                runner.check( !market.sell( market.mNeutralId, market.mSellerId, 4.0, price ) && !market.set( 1.0, 0, price ),
                              "only prices within the limits are allowed" );
            market.sell( market.mNeutralId, market.mSellerId, 4.0, 3.0 );
            market.set( 2.0, 0, 2.0 );
            runner.check( market.state().mAmount == 0.0 && market.state().mLimit == trade::RouteLimit::Price,
                          "nobody pays more than they have accepted" );
            const std::optional<SetTradeRoute> accept = adjustedTrade( world, kPlayer, market.mSellerId, 1, 0 );
            runner.check( accept && accept->mPrice == 3.0 && accept->mAmount == 2.0, "a step up accepts the new price first" );
            const std::optional<SetTradeRoute> less = adjustedTrade( world, kPlayer, market.mSellerId, -1, 0 );
            runner.check( less && less->mPrice == 2.0, "a step down does not accept it" );
            market.mMatch.mRules.execute( world, *accept );
            runner.checkNear( market.state().mAmount, 2.0, "then the route runs again" );
            runner.checkNear( trade::creditBalance( world, kPlayer ), -6.0, "at the new price" );
            const double before = market.mMatch.faction( kPlayer ).mResources.mCredits;
            market.mMatch.mRules.updateConstruction( world, 0.5 );
            runner.checkNear( market.mMatch.faction( kPlayer ).mResources.mCredits, before - 3.0, "which the buyer pays" );
            market.sell( market.mNeutralId, market.mSellerId, 4.0, 1.0 );
            runner.checkNear( trade::creditBalance( world, kPlayer ), -2.0, "a lower price counts at once" );
            market.mMatch.faction( kPlayer ).mResources.mCredits = 3.0;
            market.sell( market.mNeutralId, market.mSellerId, 4.0, 3.0 );
            runner.checkNear( market.state().mAmount, 1.0, "a high price uses up few credits sooner" );

            const auto price = [ & ]( int steps ) {
                const std::optional<SetTradeOffer> order = adjustedPrice( world, kPlayer, market.mHomeId, steps );
                return order && market.mMatch.mRules.execute( world, *order );
            };
            market.sell( kPlayer, market.mHomeId, 2.0 );
            int steps = 0;
            while( steps < 100 && price( 1 ) )
                ++steps;
            const Planet& home = market.mMatch.homeworld( kPlayer );
            runner.check( home.mIndustryPrice == trade::kMaxPrice && home.mIndustryOffer == 2.0,
                          "the window raises the price up to the limit" );
            const std::optional<SetTradeOffer> offer = adjustedOffer( world, kPlayer, market.mHomeId, 1 );
            runner.check( offer && offer->mPrice == trade::kMaxPrice, "a new amount keeps the price" );
            while( price( -1 ) )
                --steps;
            runner.check( steps == 0 && home.mIndustryPrice == trade::kMinPrice, "and lowers it again" );
        }

        void testPriceComparison( TestRunner& runner )
        {
            Market              market;
            WorldState&         world   = market.mMatch.mWorld;
            const std::uint32_t rivalId = market.mMatch.homeworld( kOpponent ).mId;
            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            market.mMatch.faction( kOpponent ).mResources.mCredits = 100000.0;
            market.mMatch.order( kOpponent, rivalId, BuildingType::Laboratory );
            // It can receive so little that one seller is enough.
            market.mMatch.homeworld( kOpponent ).mIndustryRichness = 0.25;
            const auto think                                       = [ & ]( std::uint32_t factionId, AIProfile profile ) {
                NeutralAI ai;
                ai.configure( factionId, market.mMatch.homeworld( factionId ).mId, profile, 0.0 );
                for( const GameCommand& command : ai.update( world, market.mMatch.mRules, 2.0 ) )
                    runner.check( market.mMatch.mRules.execute( world, command ), "the AI only gives orders the rules allow" );
            };
            const auto buysFrom = [ & ]( std::uint32_t planetId ) { return trade::findRoute( world, kOpponent, planetId ) != nullptr; };
            market.sell( market.mNeutralId, market.mSellerId, 0.0 );
            market.sell( kPlayer, market.mHomeId, 2.0, trade::kMaxPrice );
            think( kOpponent, AIProfile::Settler );
            runner.check( !buysFrom( market.mHomeId ), "an AI does not pay any price" );
            market.sell( kPlayer, market.mHomeId, 2.0, 2.0 );
            think( kOpponent, AIProfile::Settler );
            runner.check( buysFrom( market.mHomeId ), "but a fair one" );
            market.sell( market.mNeutralId, market.mSellerId, 6.0, 1.0 );
            think( kOpponent, AIProfile::Settler );
            think( kOpponent, AIProfile::Settler );
            runner.check( buysFrom( market.mSellerId ) && !buysFrom( market.mHomeId ), "it changes to a cheaper seller" );
            const std::size_t routes = world.mTradeRoutes.size();
            for( int i = 0; i < 6; ++i )
            {
                think( kOpponent, AIProfile::Settler );
                runner.check( buysFrom( market.mSellerId ) && world.mTradeRoutes.size() >= routes, "and stays there" );
            }
            market.sell( market.mNeutralId, market.mSellerId, 6.0, trade::kMaxPrice );
            think( kOpponent, AIProfile::Settler );
            runner.check( !buysFrom( market.mSellerId ), "it leaves a seller that becomes too dear" );

            const auto asked = [ & ]( AIProfile profile ) {
                think( kOpponent, profile );
                return market.mMatch.homeworld( kOpponent ).mIndustryPrice;
            };
            runner.check( asked( AIProfile::Conqueror ) > asked( AIProfile::Settler ) && asked( AIProfile::Settler ) > trade::kMinPrice,
                          "opponents ask different prices" );
            think( market.mNeutralId, AIProfile::Neutral );
            runner.check( market.mMatch.homeworld( market.mNeutralId ).mIndustryPrice == trade::kMinPrice,
                          "neutral planets are the cheapest" );
        }

        // Three factions that are friends and produce much research.
        struct ResearchMarket
        {
            TestMatch     mMatch;
            std::uint32_t mNeutralId{ mMatch.neutralFaction() };

            ResearchMarket()
            {
                mMatch.revealGalaxy();
                for( const std::uint32_t factionId : { kPlayer, kOpponent, mNeutralId } )
                {
                    for( int i = 0; i < 4; ++i )
                        mMatch.addBuilding( mMatch.homeworld( factionId ).mId, BuildingType::Laboratory );
                    mMatch.faction( factionId ).mCurrentResearch    = Technology::Mining;
                    mMatch.faction( factionId ).mResources.mCredits = 1000.0;
                }
                mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
                mMatch.setRelation( kPlayer, mNeutralId, Attitude::Friendly );
                mMatch.setRelation( kOpponent, mNeutralId, Attitude::Friendly );
            }

            double amount( std::uint32_t buyerId, std::uint32_t sellerId )
            {
                const ResearchRoute* route = trade::findResearchRoute( mMatch.mWorld, buyerId, sellerId );
                return route ? trade::researchRouteStates(
                               mMatch.mWorld )[ static_cast<std::size_t>( route - mMatch.mWorld.mResearchRoutes.data() ) ]
                               .mAmount
                             : 0.0;
            }
            bool buy( std::uint32_t buyerId, std::uint32_t sellerId, double amount, double price = kDefaultTradePrice )
            {
                return mMatch.mRules.execute( mMatch.mWorld, SetResearchRoute{ buyerId, sellerId, amount, price } );
            }
            bool offer( std::uint32_t factionId, double amount, double price = kDefaultTradePrice )
            {
                return mMatch.mRules.execute( mMatch.mWorld, SetResearchOffer{ factionId, amount, price } );
            }
            double own( std::uint32_t factionId )
            {
                return economy::empireOutput( mMatch.mWorld, factionId ).mResearch;
            }
        };

        void testResearchExchange( TestRunner& runner )
        {
            ResearchMarket market;
            WorldState&    world = market.mMatch.mWorld;
            runner.check( !market.offer( kPlayer, -1.0 ) && !market.offer( kPlayer, std::nan( "" ) )
                          && !market.buy( kPlayer, kOpponent, -1.0 ) && !market.buy( kPlayer, kOpponent, std::nan( "" ) )
                          && !market.buy( kPlayer, kOpponent, 0.0 ) && !market.buy( kPlayer, kPlayer, 1.0 ),
                          "only real amounts of research from others can be traded" );
            market.offer( kOpponent, 2.0 );
            runner.check( market.buy( kPlayer, kOpponent, 5.0 ), "friends sell research" );
            runner.checkNear( market.amount( kPlayer, kOpponent ), 2.0, "only the smaller amount is traded" );

            Faction&     player  = market.mMatch.faction( kPlayer );
            Faction&     rival   = market.mMatch.faction( kOpponent );
            const double seconds = 3.0;
            // What both earn without the trade.
            const double playerIncome = economy::empireOutput( world, kPlayer ).mCredits * seconds;
            const double rivalIncome  = economy::empireOutput( world, kOpponent ).mCredits * seconds;
            const double playerBefore = player.mResources.mCredits;
            const double rivalBefore  = rival.mResources.mCredits;
            const double price        = 2.0 * kDefaultTradePrice * seconds;
            runner.checkNear( trade::creditBalance( world, kPlayer ) * seconds, -price, "the balance shows the costs" );
            market.mMatch.mRules.updateEconomy( world, seconds );
            runner.checkNear( player.mResearchPoints, ( market.own( kPlayer ) + 2.0 ) * seconds, "the buyer researches faster" );
            runner.checkNear( rival.mResearchPoints, ( market.own( kOpponent ) - 2.0 ) * seconds, "the seller slower" );
            runner.checkNear( player.mResources.mCredits, playerBefore + playerIncome - price, "the buyer pays" );
            runner.checkNear( rival.mResources.mCredits, rivalBefore + rivalIncome + price, "the seller gets the same credits" );

            market.offer( kOpponent, 1000.0 );
            market.buy( kPlayer, kOpponent, 1000.0 );
            runner.checkNear( market.amount( kPlayer, kOpponent ), market.own( kOpponent ), "nobody sells more than there is" );
            player.mResources.mCredits = 1.0;
            runner.check( market.amount( kPlayer, kOpponent ) <= 1.0 / kDefaultTradePrice + 1e-9
                          && trade::researchRouteStates( world )[ 0 ].mLimit == trade::RouteLimit::Credits,
                          "nobody buys on credit" );
            player.mResources.mCredits = 1000.0;
            player.mCurrentResearch    = std::nullopt;
            runner.check( market.amount( kPlayer, kOpponent ) == 0.0
                          && trade::researchRouteStates( world )[ 0 ].mLimit == trade::RouteLimit::NoResearch,
                          "without a current research nothing is bought" );

            market.mMatch.setRelation( kPlayer, kOpponent, Attitude::Neutral );
            market.mMatch.mRules.updateEconomy( world, 1.0 );
            runner.check( world.mResearchRoutes.empty() && !market.buy( kPlayer, kOpponent, 1.0 ),
                          "the exchange ends with the friendship" );
        }

        void testResearchOpponents( TestRunner& runner )
        {
            ResearchMarket market;
            WorldState&    world = market.mMatch.mWorld;
            const auto     think = [ & ]( std::uint32_t factionId, AIProfile profile ) {
                NeutralAI ai;
                ai.configure( factionId, market.mMatch.homeworld( factionId ).mId, profile, 0.0 );
                for( const GameCommand& command : ai.update( world, market.mMatch.mRules, 2.0 ) )
                    runner.check( market.mMatch.mRules.execute( world, command ), "the AI only gives orders the rules allow" );
            };
            think( market.mNeutralId, AIProfile::Neutral );
            const double neutralOffer = market.mMatch.faction( market.mNeutralId ).mResearchOffer;
            runner.check( neutralOffer > 0.0 && neutralOffer < market.own( market.mNeutralId ),
                          "neutral factions sell a part of their research" );
            market.mMatch.faction( kOpponent ).mResources.mCredits = 100000.0;
            market.offer( kPlayer, 5.0 );
            think( kOpponent, AIProfile::Settler );
            runner.check( market.amount( kOpponent, kPlayer ) > 0.0, "an AI buys research from its friends" );
            think( kOpponent, AIProfile::Settler );
            runner.check( market.amount( kOpponent, market.mNeutralId ) > 0.0
                          && market.amount( kOpponent, market.mNeutralId ) <= neutralOffer * 0.5,
                          "and leaves some of a neutral faction's offer to others" );
            const Faction& rival = market.mMatch.faction( kOpponent );
            runner.check( rival.mResearchOffer > 0.0 && rival.mResearchOffer < market.own( kOpponent ), "it keeps most of its own" );
            for( const std::uint32_t factionId : { kOpponent, market.mNeutralId } )
            {
                const double offer = market.mMatch.faction( factionId ).mResearchOffer;
                runner.check( offer == std::floor( offer ), "the AI offers whole numbers" );
            }
            for( const ResearchRoute& route : world.mResearchRoutes )
                runner.check( route.mAmount == std::floor( route.mAmount ), "and buys them" );

            market.mMatch.faction( kOpponent ).mResources.mCredits = 10.0;
            think( kOpponent, AIProfile::Settler );
            runner.check( !trade::findResearchRoute( world, kOpponent, kPlayer ), "it stops buying when credits run short" );
            Faction& finished            = market.mMatch.faction( kOpponent );
            finished.mResources.mCredits = 1000.0;
            finished.mCurrentResearch    = std::nullopt;
            for( const TechnologyDefinition& technology : technologyDefinitions() )
                finished.mTechnologies.push_back( technology.mTechnology );
            think( kOpponent, AIProfile::Settler );
            runner.check( world.mResearchRoutes.empty() && finished.mResearchOffer > market.own( kOpponent ) - 1.0,
                          "an AI that has researched everything sells all and buys nothing" );
        }

        void testResearchPrices( TestRunner& runner )
        {
            ResearchMarket market;
            WorldState&    world = market.mMatch.mWorld;
            for( const double price : { 0.0, trade::kMaxPrice + 1.0, std::nan( "" ) } )
                runner.check( !market.offer( kPlayer, 1.0, price ) && !market.buy( kPlayer, kOpponent, 1.0, price ),
                              "research has the same limits for its price" );

            // Bought cheaply from the neutral faction and sold on for more.
            market.offer( market.mNeutralId, 2.0, 1.0 );
            market.mMatch.faction( kPlayer ).mCurrentResearch = std::nullopt;
            const double own                                  = market.own( kPlayer );
            market.offer( kPlayer, own + 2.0, 3.0 );
            market.buy( kPlayer, market.mNeutralId, 2.0, 1.0 );
            market.buy( kOpponent, kPlayer, own + 2.0, 3.0 );
            runner.checkNear( trade::creditBalance( world, kPlayer ), ( own + 2.0 ) * 3.0 - 2.0, "resale makes a profit" );
            const double before = market.mMatch.faction( kPlayer ).mResources.mCredits;
            const double income = economy::empireOutput( world, kPlayer ).mCredits;
            market.mMatch.mRules.updateEconomy( world, 1.0 );
            runner.checkNear( market.mMatch.faction( kPlayer ).mResources.mCredits, before + income + ( own + 2.0 ) * 3.0 - 2.0,
                              "that is really paid" );

            market.offer( kPlayer, own + 2.0, 4.0 );
            const auto routeState = [ & ]( std::size_t index ) { return trade::researchRouteStates( world ).at( index ); };
            runner.check( market.amount( kOpponent, kPlayer ) == 0.0 && routeState( 1 ).mLimit == trade::RouteLimit::Price,
                          "a higher price has to be accepted" );
            runner.checkNear( market.amount( kPlayer, market.mNeutralId ), 0.0, "until then the reseller buys nothing either" );
            const std::optional<SetResearchRoute> less = adjustedResearchTrade( world, kOpponent, kPlayer, -1 );
            runner.check( less && less->mPrice == 3.0, "a step down does not accept it" );
            const std::optional<SetResearchRoute> accept = adjustedResearchTrade( world, kOpponent, kPlayer, 1 );
            runner.check( accept && accept->mPrice == 4.0 && accept->mAmount == own + 2.0, "a step up accepts it" );
            market.mMatch.mRules.execute( world, *accept );
            runner.checkNear( market.amount( kOpponent, kPlayer ), own + 2.0, "then the exchange runs again" );
            const std::optional<SetResearchOffer> dearer = adjustedResearchPrice( world, kPlayer, 1 );
            runner.check( dearer && dearer->mPrice == 5.0 && dearer->mAmount == own + 2.0, "the window changes only the price" );
        }

        void testResearchResale( TestRunner& runner )
        {
            // The neutral faction sells to the player, who sells on to the opponent. The order
            // in which the routes were made must not matter.
            for( const bool customerFirst : { false, true } )
            {
                ResearchMarket market;
                WorldState&    world = market.mMatch.mWorld;
                market.offer( market.mNeutralId, 1000.0 );
                Faction& player         = market.mMatch.faction( kPlayer );
                player.mCurrentResearch = std::nullopt;
                const double own        = market.own( kPlayer );
                market.offer( kPlayer, own + 3.0 );
                if( customerFirst )
                    market.buy( kOpponent, kPlayer, own + 2.0 );
                market.buy( kPlayer, market.mNeutralId, 5.0 );
                if( !customerFirst )
                    market.buy( kOpponent, kPlayer, own + 2.0 );
                runner.checkNear( market.amount( kPlayer, market.mNeutralId ), 2.0,
                                  "without a research of its own it only buys what it sells on" );
                runner.checkNear( market.amount( kOpponent, kPlayer ), own + 2.0, "bought research can be sold on" );
                runner.checkNear( trade::creditBalance( world, kPlayer ), own * kDefaultTradePrice, "and the seller earns its own part" );
                double sum = 0.0;
                for( const std::uint32_t factionId : { kPlayer, kOpponent, market.mNeutralId } )
                    sum += trade::researchBalance( world, factionId );
                runner.checkNear( sum, 0.0, "nothing is created or lost" );
                player.mCurrentResearch = Technology::Mining;
                runner.checkNear( market.amount( kPlayer, market.mNeutralId ), 5.0, "with one it buys everything it wants" );
            }

            // Two factions that only pass research on to each other.
            ResearchMarket circle;
            for( const std::uint32_t factionId : { kPlayer, kOpponent } )
            {
                circle.offer( factionId, 1000.0 );
                circle.buy( factionId, factionId == kPlayer ? kOpponent : kPlayer, 1000.0 );
            }
            runner.checkNear( trade::researchBalance( circle.mMatch.mWorld, kPlayer )
                              + trade::researchBalance( circle.mMatch.mWorld, kOpponent ),
                              0.0, "a circle creates nothing either" );
            const double before = circle.own( kPlayer ) + circle.own( kOpponent );
            circle.mMatch.mRules.updateEconomy( circle.mMatch.mWorld, 1.0 );
            runner.checkNear( circle.mMatch.faction( kPlayer ).mResearchPoints + circle.mMatch.faction( kOpponent ).mResearchPoints, before,
                              "and loses nothing" );
        }

        void testResearchWindow( TestRunner& runner )
        {
            ResearchMarket market;
            WorldState&    world = market.mMatch.mWorld;
            runner.check( offerRows( world, kPlayer ).size() == 2 && offerRows( world, kPlayer ).front() == TradeRow{ kPlayer, 0 },
                          "the page for selling lists the research and the planets" );
            const auto sellsResearch = [ & ]() {
                const std::vector<TradeRow> rows = purchaseRows( world, kPlayer );
                return std::find( rows.begin(), rows.end(), TradeRow{ kOpponent, 0 } ) != rows.end();
            };
            runner.check( !sellsResearch(), "without an offer there is nothing to buy" );
            market.offer( kOpponent, 1.8 );
            runner.check( sellsResearch(), "the page for buying lists research that is offered" );

            int steps = 0;
            while( const std::optional<SetResearchRoute> order = adjustedResearchTrade( world, kPlayer, kOpponent, 1 ) )
            {
                market.mMatch.mRules.execute( world, *order );
                if( ++steps > 100 )
                    break;
            }
            runner.check( steps == 2 && world.mResearchRoutes.front().mAmount == 2.0,
                          "the amount is raised to the offer in whole numbers" );
            runner.checkNear( market.amount( kPlayer, kOpponent ), 1.8, "and then all of it is bought" );
            market.offer( kOpponent, 0.0 );
            runner.check( sellsResearch(), "a route stays visible while nothing is offered" );
            while( const std::optional<SetResearchRoute> order = adjustedResearchTrade( world, kPlayer, kOpponent, -1 ) )
                market.mMatch.mRules.execute( world, *order );
            runner.check( world.mResearchRoutes.empty(), "reducing the amount to 0 ends the route" );

            runner.check( !adjustedResearchOffer( world, kPlayer, -1 ), "an offer cannot be negative" );
            steps = 0;
            while( const std::optional<SetResearchOffer> order = adjustedResearchOffer( world, kPlayer, 1 ) )
            {
                market.mMatch.mRules.execute( world, *order );
                if( ++steps > 100 )
                    break;
            }
            runner.check( steps <= 100 && market.mMatch.faction( kPlayer ).mResearchOffer >= market.own( kPlayer ),
                          "it can be raised to the output" );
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
        testDiscovery( runner );
        testEnd( runner );
        testExchange( runner );
        testLimits( runner );
        testNeutralBuyer( runner );
        testNotices( runner );
        testOffers( runner );
        testOpponents( runner );
        testPartners( runner );
        testPauses( runner );
        testPrices( runner );
        testPriceComparison( runner );
        testResearchExchange( runner );
        testResearchOpponents( runner );
        testResearchPrices( runner );
        testResearchResale( runner );
        testResearchWindow( runner );
        testWindow( runner );
    }

} // namespace gm::test
