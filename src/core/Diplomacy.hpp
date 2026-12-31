#pragma once

// library includes
#include <cstdint>
#include <optional>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

// How factions stand to each other. A relation begins with the first contact, and the
// worse of the two attitudes applies. The functions that change something return
// false, changing nothing, if the rules do not allow it.
namespace gm::diplomacy
{

    inline constexpr double kPeaceCreditStep   = 100.0; // Peace offers come in these steps.
    inline constexpr double kWarWarningSeconds = 30.0;  // Between a declaration of war and the first shot.

    enum class Standing
    {
        NoContact,
        Unsettled,   // At least one side has not chosen yet. Either may attack at once.
        WarDeclared, // Nobody can attack until the warning period is over.
        War,
        Neutral,
        Friendly,
    };

    // --- Queries ---
    std::optional<Attitude> attitude( const WorldState& world, std::uint32_t factionId, std::uint32_t towardsId );
    // Whether the faction may order an attack on the other one.
    bool canAttack( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId );
    // Whether there is a war to end and the faction has the credits for this gift.
    bool            canOfferPeace( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId, double credits );
    const Relation* findRelation( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId );
    // Only then do ships and defences fire at each other by themselves.
    bool isAtWar( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId );
    // Whether the faction has discovered a planet that belongs to the other one now.
    bool     knowsPlanetOf( const WorldState& world, const Faction& faction, std::uint32_t otherId );
    Standing standing( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId );

    // --- Changes ---
    // Accepts or declines the other side's offer. Accepting moves the credits and makes
    // both neutral; a demand needs a side that can pay it. Declining returns a gift and can
    // name the price that would be accepted.
    bool answerPeace( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, bool accepts,
                      std::optional<double> price = std::nullopt );
    // Offers to end a war, replacing any earlier offer of either side. Positive credits
    // are a gift to the other side, negative ones a demand. A gift is taken from the
    // faction at once and returned if the offer does not lead to peace.
    bool offerPeace( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, double credits );
    // Chooses an attitude. Hostile starts a war at once while relations are unsettled,
    // and after the warning period otherwise. A war only ends with a peace offer.
    bool setAttitude( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, Attitude value );
    void startWar( WorldState& world, std::uint32_t factionId, std::uint32_t otherId );
    // Lets factions that see each other make contact and warning periods run out.
    void update( WorldState& world, double deltaSeconds );

} // namespace gm::diplomacy
