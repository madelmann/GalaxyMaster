#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

// A trade route moves industry from one planet to another and credits the other way.
// Nothing is created or lost. How much flows is derived on demand, like all output.
namespace gm::trade
{

    inline constexpr double kPricePerPoint = 1.0; // Credits for one point of industry.
    inline constexpr double kReceiverShare = 1.0; // Of its own industry that a planet can receive on top.

    // What keeps a route from moving the wanted amount.
    enum class RouteLimit
    {
        None,
        NoConstruction, // The receiving planet has nothing to build.
        Offer,
        Receiver,
        Credits,
    };

    struct RouteState
    {
        double     mAmount{ 0.0 }; // Industry per second.
        RouteLimit mLimit{ RouteLimit::None };
    };

    // Whether the faction may buy from this planet: it has discovered the planet, and it is
    // friends with the owner.
    bool canBuyFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId );
    // Credits per second that the faction gains or, if negative, pays.
    double creditBalance( const WorldState& world, std::uint32_t factionId );
    // The faction's route from this planet, or null.
    const TradeRoute* findRoute( const WorldState& world, std::uint32_t buyerFactionId, std::uint32_t sellerPlanetId );
    // Industry per second that the planet gains or, if negative, gives away.
    double industryBalance( const WorldState& world, std::uint32_t planetId );
    // Whether anything is built on the planet that industry could be used for.
    bool isConstructing( const WorldState& world, std::uint32_t planetId );
    // Whether both planets still belong to the partners, and these are still friendly.
    bool isValid( const WorldState& world, const TradeRoute& route );
    // Industry per second that the planet sells to all buyers together: what its owner
    // offers, but no more than it produces.
    double offeredIndustry( const WorldState& world, const Planet& planet );
    // What every route moves now, in the order of WorldState::mTradeRoutes. Older routes
    // are served first.
    std::vector<RouteState> routeStates( const WorldState& world );

} // namespace gm::trade
