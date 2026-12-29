#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

// A trade route moves industry from one planet to another and credits the other way. A
// research route does the same with research, between two empires.
// Nothing is created or lost. How much flows is derived on demand, like all output.
namespace gm::trade
{

    // Sellers can ask this many credits for one point of industry or research.
    inline constexpr double kMinPrice = 1.0;
    inline constexpr double kMaxPrice = 10.0;

    inline constexpr double kReceiverShare = 1.0; // Of its own industry that a planet can receive on top.

    // What keeps a route from moving the wanted amount.
    enum class RouteLimit
    {
        None,
        NoConstruction, // The receiving planet has nothing to build.
        Offer,
        Receiver,
        Credits,
        NoResearch, // The buyer neither researches anything nor sells the research on.
        Price,      // The seller asks more than the buyer has accepted.
    };

    struct RouteState
    {
        double     mAmount{ 0.0 }; // Industry or research per second.
        double     mPrice{ 0.0 };  // What the seller asks per point now.
        RouteLimit mLimit{ RouteLimit::None };
    };

    // What the seller of the route asks per point now.
    double askingPrice( const WorldState& world, const ResearchRoute& route );
    double askingPrice( const WorldState& world, const TradeRoute& route );
    // Whether the faction may buy from this planet: it is friends with the owner, and has
    // discovered the planet or been discovered by the owner. So whoever finds a faction can
    // buy from it and sell to it, even if that one never explores.
    bool canBuyFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId );
    // Whether the faction may buy research from the other one: they are friends, and at
    // least one has discovered a planet of the other.
    bool canBuyResearchFrom( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerId );
    // Credits per second that the faction gains or, if negative, pays, for all its trade.
    double creditBalance( const WorldState& world, std::uint32_t factionId );
    // The faction's research route from this seller, or null.
    const ResearchRoute* findResearchRoute( const WorldState& world, std::uint32_t buyerFactionId, std::uint32_t sellerFactionId );
    // The faction's route from this planet, or null.
    const TradeRoute* findRoute( const WorldState& world, std::uint32_t buyerFactionId, std::uint32_t sellerPlanetId );
    // Industry per second that the planet gains or, if negative, gives away.
    double industryBalance( const WorldState& world, std::uint32_t planetId );
    // Whether anything is built on the planet that industry could be used for.
    bool isConstructing( const WorldState& world, std::uint32_t planetId );
    // Whether a seller may ask this price.
    bool isPrice( double price );
    // Whether both sides are still in the match and friendly.
    bool isValid( const WorldState& world, const ResearchRoute& route );
    // Whether both planets still belong to the partners, and these are still friendly.
    bool isValid( const WorldState& world, const TradeRoute& route );
    // Industry per second that the planet sells to all buyers together: what its owner
    // offers, but no more than it produces.
    double offeredIndustry( const WorldState& world, const Planet& planet );
    // Research per second that the faction can sell to all buyers together: what it offers,
    // but no more than it produces and buys itself.
    double offeredResearch( const WorldState& world, const Faction& faction );
    // Research per second that the faction gains or, if negative, gives away.
    double researchBalance( const WorldState& world, std::uint32_t factionId );
    // What every research route moves now, in the order of WorldState::mResearchRoutes.
    // Bought research can be sold on. A faction without a current research only buys what it
    // sells on, because it could not use the rest.
    std::vector<RouteState> researchRouteStates( const WorldState& world );
    // What every route moves now, in the order of WorldState::mTradeRoutes. Older routes
    // are served first.
    std::vector<RouteState> routeStates( const WorldState& world );
    // Where the research routes of a faction start and end on the map: its homeworld or, if
    // that is lost, its first planet. Null if it has none.
    const Planet* seatOf( const WorldState& world, std::uint32_t factionId );

} // namespace gm::trade
