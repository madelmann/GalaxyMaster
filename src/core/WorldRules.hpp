#pragma once

#include "core/GameCommand.hpp"
#include "core/MatchSetup.hpp"
#include "core/WorldState.hpp"
#include "world/PlacementPreview.hpp"
#include "world/Placement.hpp"
#include "world/Types.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace gm {

class WorldRules {
public:
    static constexpr std::size_t kMaxBuildQueueLength = 5;

    // Applies a player's or AI's command. Returns false, changing nothing, if the
    // rules do not allow it.
    bool execute(WorldState& world, const GameCommand& command);

    bool initializeMatch(WorldState& world, const MatchSetup& setup,
                         std::string& error);
    bool placeCommandCenter(WorldState& world, std::uint32_t planetId);
    bool colonizePlanet(WorldState& world, std::uint32_t planetId,
                        std::uint32_t factionId);

    bool placeBuildingAtWorldPosition(WorldState& world,
                                      std::uint32_t factionId,
                                      const Vec2& position,
                                      BuildingType type);
    bool colonizePlanetAtWorldPosition(WorldState& world,
                                       std::uint32_t factionId,
                                       const Vec2& position);
    // Removes an unfinished building from the queue; its progress is lost.
    bool cancelOrder(WorldState& world, std::uint32_t factionId,
                     std::uint32_t planetId, std::uint32_t orderId);
    bool cancelOrderAt(WorldState& world, std::uint32_t factionId,
                       const Vec2& position);
    // Removes a completed or unfinished building without any refund. The command
    // centre holds the colony and cannot be demolished.
    bool demolishAt(WorldState& world, std::uint32_t factionId,
                    const Vec2& position);
    // Research flows into one technology at a time; switching loses nothing.
    bool selectResearch(WorldState& world, std::uint32_t factionId,
                        Technology technology);
    // Sends the faction's own ships among these to the destination.
    bool moveShips(WorldState& world, std::uint32_t factionId,
                   const std::vector<std::uint32_t>& shipIds,
                   const Vec2& destination);
    void updateEconomy(WorldState& world, double deltaSeconds);
    void updateConstruction(WorldState& world, double deltaSeconds);

    std::optional<PlacementPreview> previewBuilding(
        const WorldState& world, std::uint32_t factionId,
        const Vec2& position,
        BuildingType type) const;
    std::optional<PlacementPreview> previewColonization(
        const WorldState& world, std::uint32_t factionId,
        const Vec2& position) const;

    // The free site nearest the planet's centre, if the faction can order this
    // building there now.
    std::optional<Vec2> findBuildingSite(
        const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
        BuildingType type) const;

    // Finds an unfinished building, whether waiting or under construction.
    static const ConstructionOrder* findOrderAt(
        const WorldState& world, std::uint32_t factionId, const Vec2& position);
    static const BuildingInstance* findBuildingAt(
        const WorldState& world, std::uint32_t factionId, const Vec2& position);
    static bool isBuildQueueFull(const WorldState& world, std::uint32_t planetId);

private:
    bool apply(WorldState& world, const PlaceBuilding& command);
    bool apply(WorldState& world, const CancelConstruction& command);
    bool apply(WorldState& world, const DemolishBuilding& command);
    bool apply(WorldState& world, const SelectResearch& command);
    bool apply(WorldState& world, const ColonizePlanet& command);
    bool apply(WorldState& world, const MoveShips& command);

    PlacementService placementService_;
};

} // namespace gm
