#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <vector>

// project includes
#include "core/GameCommand.hpp"
#include "core/WorldState.hpp"

// What the trade window shows, and what its buttons order. Its geometry is part of
// BottomPanel, like that of the research window.
namespace gm
{

    // One row of the window: the industry of a planet or the research of a faction.
    struct TradeRow
    {
        std::uint32_t mFactionId{ 0 }; // Who sells it.
        std::uint32_t mPlanetId{ 0 };  // 0 for research.

        bool operator==( const TradeRow& ) const = default;
    };

    // The order for the next step of what an own planet offers, or none if it would
    // change nothing.
    std::optional<SetTradeOffer> adjustedOffer( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId, int steps );
    // The order for the next step of the price of an own planet's industry, or none if it
    // would change nothing.
    std::optional<SetTradeOffer> adjustedPrice( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId, int steps );
    // The same for the research that the faction offers, and for what it buys from a seller.
    std::optional<SetResearchOffer> adjustedResearchOffer( const WorldState& world, std::uint32_t factionId, int steps );
    std::optional<SetResearchOffer> adjustedResearchPrice( const WorldState& world, std::uint32_t factionId, int steps );
    std::optional<SetResearchRoute> adjustedResearchTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerId,
                                                           int steps );
    // The order for the next step of the amount or the next receiving planet, or none
    // if it would change nothing. If the seller asks more than before, a step up accepts
    // the new price instead of raising the amount; so it does for research.
    std::optional<SetTradeRoute> adjustedTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId,
                                                int amountSteps, int receiverSteps );
    // The faction's route from this planet. Without one, what a new route would start
    // with: no amount yet, the price asked now, and the homeworld as receiver. Its receiver is 0 if the
    // faction has no planet.
    SetTradeRoute currentTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId );
    // The rows of the page for selling: the faction's research and its planets.
    std::vector<TradeRow> offerRows( const WorldState& world, std::uint32_t factionId );
    // The rows of the page for buying: the research and the planets of its partners.
    std::vector<TradeRow> purchaseRows( const WorldState& world, std::uint32_t factionId );
    // The faction's own planets, by ID.
    std::vector<std::uint32_t> tradeOffers( const WorldState& world, std::uint32_t factionId );
    // The planets that sell to the faction, by ID.
    std::vector<std::uint32_t> tradePartners( const WorldState& world, std::uint32_t factionId );

} // namespace gm
