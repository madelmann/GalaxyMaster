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

    // The order for the next step of what an own planet offers, or none if it would
    // change nothing.
    std::optional<SetTradeOffer> adjustedOffer( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId, int steps );
    // The order for the next step of the amount or the next receiving planet, or none
    // if it would change nothing.
    std::optional<SetTradeRoute> adjustedTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId,
                                                int amountSteps, int receiverSteps );
    // The faction's route from this planet. Without one, what a new route would start
    // with: no amount yet, and the homeworld as receiver. Its receiver is 0 if the
    // faction has no planet.
    SetTradeRoute currentTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId );
    // The faction's own planets, by ID. Each has one row on the page for selling.
    std::vector<std::uint32_t> tradeOffers( const WorldState& world, std::uint32_t factionId );
    // The planets that sell to the faction, by ID. Each has one row on the page for buying.
    std::vector<std::uint32_t> tradePartners( const WorldState& world, std::uint32_t factionId );

} // namespace gm
