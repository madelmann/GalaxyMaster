#pragma once

// library includes
#include <cstdint>
#include <string>
#include <vector>

// project includes
#include "core/Diplomacy.hpp"
#include "core/WorldState.hpp"

// What the diplomacy window shows. Its geometry is part of BottomPanel, like that of the
// other windows.
namespace gm
{

    // One row of the window: a faction that the player has met.
    struct DiplomacyRow
    {
        std::uint32_t       mFactionId{ 0 };
        diplomacy::Standing mStanding{ diplomacy::Standing::NoContact };
        bool                mOffersPeace{ false }; // It waits for the player's answer.
        // Its last answer, if it has declined an offer of the player.
        std::optional<PeaceRefusal> mRefusal{};
    };

    // The factions that the player has met, by ID.
    std::vector<DiplomacyRow> diplomacyRows( const WorldState& world, std::uint32_t factionId );
    // The name; neutral factions of the same biome share theirs, so it includes the planet.
    std::string factionLabel( const Faction& faction );
    // What the other side wants for peace after it has declined an offer.
    std::string peacePriceText( double price );
    // The credits of a peace offer after a step: positive for a gift, negative for a demand.
    double steppedPeaceCredits( double credits, int direction );

} // namespace gm
