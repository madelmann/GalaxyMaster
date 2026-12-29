// library includes
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>

// project includes
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "world/Exploration.hpp"

namespace gm::trade
{
    namespace
    {

        constexpr double kNegligible = 1e-9; // Rounding errors of sums, per second.

        // One faction's part in the research exchange, per second.
        struct ResearchPartner
        {
            double mOwn{ 0.0 };
            double mOffer{ 0.0 };
            double mCredits{ 0.0 }; // What it can still spend.
            double mBought{ 0.0 };
            double mSold{ 0.0 };
            bool   mResearches{ false };

            double available() const
            {
                return std::max( std::min( mOffer, mOwn + mBought ) - mSold, 0.0 );
            }
        };

        bool areFriends( const WorldState& world, const Faction& first, const Faction& second )
        {
            return first.mId != second.mId && diplomacy::standing( world, first.mId, second.mId ) == diplomacy::Standing::Friendly;
        }

        // Cuts the wishes of factions that research nothing down to what others want from
        // them. This can in turn cut the wishes of the factions that they buy from.
        void dropUselessPurchases( const std::vector<ResearchRoute>& routes, const std::map<std::uint32_t, ResearchPartner>& partners,
                                   std::vector<double>& wanted )
        {
            bool changed = true;
            for( std::size_t round = 0; changed && round <= routes.size(); ++round )
            {
                changed = false;
                for( const auto& [ factionId, partner ] : partners )
                {
                    if( partner.mResearches )
                        continue;
                    double demand = 0.0;
                    for( std::size_t i = 0; i < routes.size(); ++i )
                        demand += routes[ i ].mSellerFactionId == factionId ? wanted[ i ] : 0.0;
                    double useful = std::max( std::min( demand, partner.mOffer ) - partner.mOwn, 0.0 );
                    for( std::size_t i = 0; i < routes.size(); ++i )
                    {
                        if( routes[ i ].mBuyerFactionId != factionId )
                            continue;
                        changed     = changed || wanted[ i ] > useful;
                        wanted[ i ] = std::min( wanted[ i ], useful );
                        useful -= wanted[ i ];
                    }
                }
            }
        }

    } // namespace

    double askingPrice( const WorldState& world, const ResearchRoute& route )
    {
        const Faction* seller = world.findFaction( route.mSellerFactionId );
        return seller ? seller->mResearchPrice : 0.0;
    }

    double askingPrice( const WorldState& world, const TradeRoute& route )
    {
        const Planet* seller = world.findPlanet( route.mSellerPlanetId );
        return seller ? seller->mIndustryPrice : 0.0;
    }

    bool canBuyFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId )
    {
        const Faction* buyer  = world.findFaction( factionId );
        const Planet*  planet = world.findPlanet( planetId );
        const Faction* seller = planet ? world.findFaction( planet->mOwnerFactionId ) : nullptr;
        return buyer && seller && areFriends( world, *buyer, *seller )
               && ( hasDiscovered( *buyer, planetId ) || diplomacy::knowsPlanetOf( world, *seller, factionId ) );
    }

    bool canBuyResearchFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerId )
    {
        const Faction* buyer  = world.findFaction( factionId );
        const Faction* seller = world.findFaction( sellerId );
        return buyer && seller && !buyer->mIsDefeated && !seller->mIsDefeated && areFriends( world, *buyer, *seller )
               && ( diplomacy::knowsPlanetOf( world, *buyer, sellerId ) || diplomacy::knowsPlanetOf( world, *seller, factionId ) );
    }

    double creditBalance( const WorldState& world, std::uint32_t factionId )
    {
        double     balance = 0.0;
        const auto add     = [ & ]( const auto& routes, const std::vector<RouteState>& states ) {
            for( std::size_t i = 0; i < states.size(); ++i )
            {
                const double credits = states[ i ].mAmount * states[ i ].mPrice;
                if( routes[ i ].mBuyerFactionId == factionId )
                    balance -= credits;
                if( routes[ i ].mSellerFactionId == factionId )
                    balance += credits;
            }
        };
        add( world.mTradeRoutes, routeStates( world ) );
        add( world.mResearchRoutes, researchRouteStates( world ) );
        return balance;
    }

    const ResearchRoute* findResearchRoute( const WorldState& world, std::uint32_t buyerFactionId, std::uint32_t sellerFactionId )
    {
        const auto it = std::find_if( world.mResearchRoutes.begin(), world.mResearchRoutes.end(), [ & ]( const ResearchRoute& route ) {
            return route.mBuyerFactionId == buyerFactionId && route.mSellerFactionId == sellerFactionId;
        } );
        return it == world.mResearchRoutes.end() ? nullptr : &*it;
    }

    const TradeRoute* findRoute( const WorldState& world, std::uint32_t buyerFactionId, std::uint32_t sellerPlanetId )
    {
        const auto it = std::find_if( world.mTradeRoutes.begin(), world.mTradeRoutes.end(), [ & ]( const TradeRoute& route ) {
            return route.mBuyerFactionId == buyerFactionId && route.mSellerPlanetId == sellerPlanetId;
        } );
        return it == world.mTradeRoutes.end() ? nullptr : &*it;
    }

    double industryBalance( const WorldState& world, std::uint32_t planetId )
    {
        const std::vector<RouteState> states  = routeStates( world );
        double                        balance = 0.0;
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            if( world.mTradeRoutes[ i ].mReceiverPlanetId == planetId )
                balance += states[ i ].mAmount;
            if( world.mTradeRoutes[ i ].mSellerPlanetId == planetId )
                balance -= states[ i ].mAmount;
        }
        return balance;
    }

    bool isConstructing( const WorldState& world, std::uint32_t planetId )
    {
        // An empty queue has no entry in its map.
        return world.mConstructionQueues.contains( planetId )
               || std::any_of( world.mShipQueues.begin(), world.mShipQueues.end(),
                               [ planetId ]( const auto& entry ) { return entry.second.front().mPlanetId == planetId; } );
    }

    bool isPrice( double price )
    {
        return std::isfinite( price ) && price >= kMinPrice && price <= kMaxPrice;
    }

    bool isValid( const WorldState& world, const ResearchRoute& route )
    {
        return canBuyResearchFrom( world, route.mBuyerFactionId, route.mSellerFactionId );
    }

    bool isValid( const WorldState& world, const TradeRoute& route )
    {
        const Planet* receiver = world.findPlanet( route.mReceiverPlanetId );
        const Planet* seller   = world.findPlanet( route.mSellerPlanetId );
        return receiver && seller && receiver->mOwnerFactionId == route.mBuyerFactionId && seller->mOwnerFactionId == route.mSellerFactionId
               && canBuyFrom( world, route.mBuyerFactionId, route.mSellerPlanetId );
    }

    double offeredIndustry( const WorldState& world, const Planet& planet )
    {
        return std::min( planet.mIndustryOffer, economy::colonyOutput( world, planet ).mIndustry );
    }

    double offeredResearch( const WorldState& world, const Faction& faction )
    {
        const std::vector<RouteState> states    = researchRouteStates( world );
        double                        available = economy::empireOutput( world, faction.mId ).mResearch;
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            if( world.mResearchRoutes[ i ].mBuyerFactionId == faction.mId )
                available += states[ i ].mAmount;
        }
        return std::min( faction.mResearchOffer, available );
    }

    double researchBalance( const WorldState& world, std::uint32_t factionId )
    {
        const std::vector<RouteState> states  = researchRouteStates( world );
        double                        balance = 0.0;
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            if( world.mResearchRoutes[ i ].mBuyerFactionId == factionId )
                balance += states[ i ].mAmount;
            if( world.mResearchRoutes[ i ].mSellerFactionId == factionId )
                balance -= states[ i ].mAmount;
        }
        return balance;
    }

    std::vector<RouteState> researchRouteStates( const WorldState& world )
    {
        const std::vector<ResearchRoute>&        routes = world.mResearchRoutes;
        std::vector<RouteState>                  states( routes.size() );
        std::vector<double>                      wanted( routes.size(), 0.0 );
        std::map<std::uint32_t, ResearchPartner> partners;
        for( std::size_t i = 0; i < routes.size(); ++i )
        {
            if( !isValid( world, routes[ i ] ) )
                continue;
            states[ i ].mPrice = askingPrice( world, routes[ i ] );
            wanted[ i ]        = states[ i ].mPrice <= routes[ i ].mAcceptedPrice ? routes[ i ].mAmount : 0.0;
            for( const std::uint32_t factionId : { routes[ i ].mBuyerFactionId, routes[ i ].mSellerFactionId } )
            {
                if( partners.contains( factionId ) )
                    continue;
                const Faction& faction = *world.findFaction( factionId );
                // At most the whole stock per second, like for industry.
                partners[ factionId ] = { economy::empireOutput( world, factionId ).mResearch,
                                          faction.mResearchOffer,
                                          faction.mResources.mCredits,
                                          0.0,
                                          0.0,
                                          faction.mCurrentResearch.has_value() };
            }
        }
        dropUselessPurchases( routes, partners, wanted );

        // Older routes are served first. What has been bought can be sold on in the next
        // round, whatever the order of the routes.
        bool moved = true;
        for( std::size_t round = 0; moved && round <= routes.size(); ++round )
        {
            moved = false;
            for( std::size_t i = 0; i < routes.size(); ++i )
            {
                if( wanted[ i ] <= 0.0 )
                    continue;
                ResearchPartner& buyer  = partners.at( routes[ i ].mBuyerFactionId );
                ResearchPartner& seller = partners.at( routes[ i ].mSellerFactionId );
                const double     amount = std::min(
                { wanted[ i ] - states[ i ].mAmount, seller.available(), std::max( buyer.mCredits, 0.0 ) / states[ i ].mPrice } );
                if( amount <= kNegligible )
                    continue;
                states[ i ].mAmount += amount;
                buyer.mBought += amount;
                buyer.mCredits -= amount * states[ i ].mPrice;
                seller.mSold += amount;
                moved = true;
            }
        }
        for( std::size_t i = 0; i < routes.size(); ++i )
        {
            if( states[ i ].mAmount >= routes[ i ].mAmount - kNegligible )
                continue;
            if( states[ i ].mPrice > routes[ i ].mAcceptedPrice )
            {
                states[ i ].mLimit = RouteLimit::Price;
                continue;
            }
            const auto buyer   = partners.find( routes[ i ].mBuyerFactionId );
            states[ i ].mLimit = states[ i ].mAmount >= wanted[ i ] - kNegligible                   ? RouteLimit::NoResearch
                                 : buyer != partners.end() && buyer->second.mCredits <= kNegligible ? RouteLimit::Credits
                                                                                                    : RouteLimit::Offer;
        }
        return states;
    }

    std::vector<RouteState> routeStates( const WorldState& world )
    {
        std::map<std::uint32_t, double> credits;  // What each buyer can spend per second.
        std::map<std::uint32_t, double> offers;   // Left on each selling planet.
        std::map<std::uint32_t, double> capacity; // Left on each receiving planet.
        std::vector<RouteState>         states;
        states.reserve( world.mTradeRoutes.size() );
        for( const TradeRoute& route : world.mTradeRoutes )
        {
            RouteState&   state    = states.emplace_back();
            const Planet* seller   = world.findPlanet( route.mSellerPlanetId );
            const Planet* receiver = world.findPlanet( route.mReceiverPlanetId );
            state.mPrice           = askingPrice( world, route );
            if( !isValid( world, route ) || !isConstructing( world, route.mReceiverPlanetId ) )
            {
                state.mLimit = RouteLimit::NoConstruction;
                continue;
            }
            if( state.mPrice > route.mAcceptedPrice )
            {
                state.mLimit = RouteLimit::Price;
                continue;
            }
            // Spending at most the whole stock per second slows a route down gradually
            // when credits run short, so that trade alone never uses up the last ones.
            const double stock     = world.findFaction( route.mBuyerFactionId )->mResources.mCredits;
            double&      available = credits.try_emplace( route.mBuyerFactionId, stock ).first->second;
            double&      offered   = offers.try_emplace( route.mSellerPlanetId, offeredIndustry( world, *seller ) ).first->second;
            const double own       = economy::colonyOutput( world, *receiver ).mIndustry;
            double&      space     = capacity.try_emplace( route.mReceiverPlanetId, own * kReceiverShare ).first->second;

            state.mAmount      = route.mAmount;
            const auto limitTo = [ &state ]( double maximum, RouteLimit limit ) {
                if( state.mAmount <= maximum )
                    return;
                state.mAmount = maximum;
                state.mLimit  = limit;
            };
            limitTo( offered, RouteLimit::Offer );
            limitTo( space, RouteLimit::Receiver );
            limitTo( available / state.mPrice, RouteLimit::Credits );
            offered -= state.mAmount;
            space -= state.mAmount;
            available -= state.mAmount * state.mPrice;
        }
        return states;
    }

    const Planet* seatOf( const WorldState& world, std::uint32_t factionId )
    {
        const Faction* faction   = world.findFaction( factionId );
        const Planet*  homeworld = faction ? world.findPlanet( faction->mHomeworldId ) : nullptr;
        if( homeworld && homeworld->mOwnerFactionId == factionId )
            return homeworld;
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        const auto                 it      = std::find_if( planets.begin(), planets.end(),
                                                           [ & ]( const Planet& planet ) { return faction && planet.mOwnerFactionId == factionId; } );
        return it == planets.end() ? nullptr : &*it;
    }

} // namespace gm::trade
