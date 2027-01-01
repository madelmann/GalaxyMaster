#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/MatchSave.hpp"
#include "core/WorldState.hpp"

// What the number keys and the keys for the player's planets select.
namespace gm
{

    // Groups of ships that the player has stored, one for each digit. A ship is in one
    // group at most.
    class StoredGroups
    {
     public:
        StoredGroups() = default;
        explicit StoredGroups( const ShipIdsByDigit& groups );

        const ShipIdsByDigit& all() const
        {
            return mGroups;
        }
        // The digits of all groups with at least one of these ships, in the order of the
        // keyboard, like "1 4 0".
        std::string label( const std::vector<const Ship*>& ships ) const;
        // Forgets ships that the faction does not have any more.
        void removeLost( const WorldState& world, std::uint32_t factionId );
        // Empty if nothing is stored there.
        const std::vector<std::uint32_t>& ships( std::size_t digit ) const;
        // Replaces the group and takes its ships out of all others. Without any ships
        // nothing changes.
        void store( std::size_t digit, const std::vector<std::uint32_t>& shipIds );

     private:
        ShipIdsByDigit mGroups{};
    };

    // The ship in the middle of these, so that the view never shows only empty space.
    std::optional<Vec2> centralShipPosition( const WorldState& world, const std::vector<std::uint32_t>& shipIds );
    // The faction's planet after the current one in the order of their IDs, or before it if
    // the direction is negative. If the current one is not its own, the homeworld. 0 for none.
    std::uint32_t nextOwnPlanet( const WorldState& world, std::uint32_t factionId, std::uint32_t currentId, int direction );

} // namespace gm
