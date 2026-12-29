// library includes
#include <algorithm>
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

        bool isConstructing( const WorldState& world, std::uint32_t planetId )
        {
            // An empty queue has no entry in its map.
            return world.mConstructionQueues.contains( planetId )
                   || std::any_of( world.mShipQueues.begin(), world.mShipQueues.end(),
                                   [ planetId ]( const auto& entry ) { return entry.second.front().mPlanetId == planetId; } );
        }

    } // namespace

    bool canBuyFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId )
    {
        const Faction* buyer  = world.findFaction( factionId );
        const Planet*  planet = world.findPlanet( planetId );
        const Faction* seller = planet ? world.findFaction( planet->mOwnerFactionId ) : nullptr;
        return buyer && seller && seller->mIsNeutral && seller->mId != factionId && hasDiscovered( *buyer, planetId )
               && diplomacy::standing( world, factionId, seller->mId ) == diplomacy::Standing::Friendly;
    }

    double creditBalance( const WorldState& world, std::uint32_t factionId )
    {
        const std::vector<RouteState> states  = routeStates( world );
        double                        balance = 0.0;
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            const double credits = states[ i ].mAmount * kPricePerPoint;
            if( world.mTradeRoutes[ i ].mBuyerFactionId == factionId )
                balance -= credits;
            if( world.mTradeRoutes[ i ].mSellerFactionId == factionId )
                balance += credits;
        }
        return balance;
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

    bool isValid( const WorldState& world, const TradeRoute& route )
    {
        const Planet* receiver = world.findPlanet( route.mReceiverPlanetId );
        const Planet* seller   = world.findPlanet( route.mSellerPlanetId );
        return receiver && seller && receiver->mOwnerFactionId == route.mBuyerFactionId && seller->mOwnerFactionId == route.mSellerFactionId
               && canBuyFrom( world, route.mBuyerFactionId, route.mSellerPlanetId );
    }

    double offeredIndustry( const WorldState& world, const Planet& planet )
    {
        return economy::colonyOutput( world, planet ).mIndustry * kOfferShare;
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
            if( !isValid( world, route ) || !isConstructing( world, route.mReceiverPlanetId ) )
            {
                state.mLimit = RouteLimit::NoConstruction;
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
                if( state.mAmount > maximum )
                    state = { maximum, limit };
            };
            limitTo( offered, RouteLimit::Offer );
            limitTo( space, RouteLimit::Receiver );
            limitTo( available / kPricePerPoint, RouteLimit::Credits );
            offered -= state.mAmount;
            space -= state.mAmount;
            available -= state.mAmount * kPricePerPoint;
        }
        return states;
    }

} // namespace gm::trade
