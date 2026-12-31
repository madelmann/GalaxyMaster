#pragma once

// library includes
#include <cstdint>

// project includes
#include "core/MatchSetup.hpp"
#include "core/WorldRules.hpp"
#include "core/WorldState.hpp"

namespace gm::test
{

    inline constexpr std::uint32_t kPlayer   = 1;
    inline constexpr std::uint32_t kOpponent = 2;

    // A match as the start screen creates it, without a window. All players start at war
    // with each other; nobody has met the neutral factions.
    struct TestMatch
    {
        WorldRules mRules;
        WorldState mWorld;

        explicit TestMatch( const MatchOptions& options = {} );

        Faction& faction( std::uint32_t factionId );
        Planet&  homeworld( std::uint32_t factionId );
        // The planet's queue; empty if nothing is under construction.
        const std::vector<ConstructionOrder>& queue( std::uint32_t planetId ) const;
        std::size_t                           buildingCount( std::uint32_t planetId, BuildingType type ) const;

        // Gives both factions this attitude towards each other, without a warning period.
        void setRelation( std::uint32_t factionId, std::uint32_t otherId, Attitude attitude );
        // Runs the simulation like the game does.
        void advance( double seconds, double stepSeconds = 0.25 );
        // Places a finished building on a free site, whatever the rules say.
        BuildingInstance addBuilding( std::uint32_t planetId, BuildingType type );
        // Adds a completed ship at this position and returns its ID.
        std::uint32_t addShip( std::uint32_t factionId, ShipType type, const Vec2& position );
        // Orders a building on the first free site, through the game's own command.
        bool order( std::uint32_t factionId, std::uint32_t planetId, BuildingType type );
        // World position of a building's pivot tile.
        Vec2 positionOf( std::uint32_t planetId, const SurfaceBuilding& building ) const;
        // World position of the planet's command centre.
        Vec2 settlementPosition( std::uint32_t planetId ) const;
        // Lets every faction discover the whole galaxy.
        void revealGalaxy();
        // An unowned, discovered planet the player could colonize.
        std::uint32_t freePlanet() const;
        // The ID of a neutral faction.
        std::uint32_t neutralFaction() const;
    };

} // namespace gm::test
