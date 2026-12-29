#pragma once

// library includes
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// project includes
#include "core/WorldState.hpp"

// What the number keys and the keys for the player's planets select.
namespace gm
{

    // Groups of ships that the player has stored, one for each digit.
    class StoredGroups
    {
     public:
        static constexpr std::size_t kCount = 10;

        // Forgets ships that the faction does not have any more.
        void removeLost( const WorldState& world, std::uint32_t factionId );
        // Empty if nothing is stored there.
        const std::vector<std::uint32_t>& ships( std::size_t digit ) const;
        // Replaces the group. Without any ships it stays as it is.
        void store( std::size_t digit, const std::vector<std::uint32_t>& shipIds );

     private:
        std::array<std::vector<std::uint32_t>, kCount> mGroups;
    };

    // The ship in the middle of these, so that the view never shows only empty space.
    std::optional<Vec2> centralShipPosition( const WorldState& world, const std::vector<std::uint32_t>& shipIds );
    // The faction's planet after the current one in the order of their IDs, or before it if
    // the direction is negative. If the current one is not its own, the homeworld. 0 for none.
    std::uint32_t nextOwnPlanet( const WorldState& world, std::uint32_t factionId, std::uint32_t currentId, int direction );

} // namespace gm
