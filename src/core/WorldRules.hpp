#pragma once

// library includes
#include <cstddef>
#include <optional>
#include <string>

// project includes
#include "core/GameCommand.hpp"
#include "core/MatchSetup.hpp"
#include "core/WorldState.hpp"
#include "world/Placement.hpp"
#include "world/PlacementPreview.hpp"
#include "world/Types.hpp"

namespace gm
{

    class WorldRules
    {
     public:
        static constexpr std::size_t kMaxBuildQueueLength = 5;

        // --- Colonies ---
        // Whether the faction has discovered the planet, nobody owns it, and it has
        // room for a command centre.
        bool canColonize( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId ) const;
        bool colonizePlanet( WorldState& world, std::uint32_t planetId, std::uint32_t factionId );
        bool placeCommandCenter( WorldState& world, std::uint32_t planetId );
        // Sends one of the faction's colony ships to found a colony.
        bool sendColonyShip( WorldState& world, std::uint32_t factionId, std::uint32_t shipId, std::uint32_t planetId );

        // --- Commands ---
        // Applies a player's or AI's command. Returns false, changing nothing, if the
        // rules do not allow it.
        bool execute( WorldState& world, const GameCommand& command );

        // --- Construction ---
        // Adds a ship to the queue of a completed Starport.
        bool buildShip( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t starportId, ShipType type );
        // Removes an unfinished building or ship from its queue; its progress is lost.
        bool cancelOrder( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t orderId );
        bool cancelOrderAt( WorldState& world, std::uint32_t factionId, const Vec2& position );
        // Removes a completed or unfinished building without any refund. The command
        // centre holds the colony and cannot be demolished.
        bool                           demolishAt( WorldState& world, std::uint32_t factionId, const Vec2& position );
        static const BuildingInstance* findBuildingAt( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        // The free site nearest the planet's centre, if the faction can order this
        // building there now.
        std::optional<Vec2> findBuildingSite( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                                              BuildingType type ) const;
        // Finds an unfinished building, whether waiting or under construction.
        static const ConstructionOrder* findOrderAt( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        static bool                     isBuildQueueFull( const WorldState& world, std::uint32_t planetId );
        static bool                     isShipQueueFull( const WorldState& world, std::uint32_t starportId );
        bool placeBuildingAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position, BuildingType type );
        std::optional<PlacementPreview> previewBuilding( const WorldState& world, std::uint32_t factionId, const Vec2& position,
                                                         BuildingType type ) const;

        // --- Match ---
        bool initializeMatch( WorldState& world, const MatchSetup& setup, std::string& error );
        void updateConstruction( WorldState& world, double deltaSeconds );
        void updateEconomy( WorldState& world, double deltaSeconds );

        // --- Research ---
        // Research flows into one technology at a time; switching keeps the
        // progress. While none is chosen, research is lost.
        bool selectResearch( WorldState& world, std::uint32_t factionId, Technology technology );

        // --- Ships ---
        // Whether one of the faction's ships or planets currently sees this position.
        static bool isInSight( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        // Sends the faction's own ships among these to the destination.
        bool moveShips( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds, const Vec2& destination );
        // Moves all ships, uncovers what they see on the way and founds the colonies
        // of colony ships that have arrived.
        void updateShips( WorldState& world, double deltaSeconds );

     private:
        // --- Commands ---
        bool apply( WorldState& world, const BuildShip& command );
        bool apply( WorldState& world, const CancelConstruction& command );
        bool apply( WorldState& world, const ColonizePlanet& command );
        bool apply( WorldState& world, const DemolishBuilding& command );
        bool apply( WorldState& world, const MoveShips& command );
        bool apply( WorldState& world, const PlaceBuilding& command );
        bool apply( WorldState& world, const SelectResearch& command );

        PlacementService mPlacementService;
    };

} // namespace gm
