#pragma once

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
    void updateEconomy(WorldState& world, double deltaSeconds);
    void updateConstruction(WorldState& world, double deltaSeconds);

    std::optional<PlacementPreview> previewBuilding(
        const WorldState& world, std::uint32_t factionId,
        const Vec2& position,
        BuildingType type) const;
    std::optional<PlacementPreview> previewColonization(
        const WorldState& world, std::uint32_t factionId,
        const Vec2& position) const;

    // Finds an unfinished building, whether waiting or under construction.
    static const ConstructionOrder* findOrderAt(
        const WorldState& world, std::uint32_t factionId, const Vec2& position);
    static const BuildingInstance* findBuildingAt(
        const WorldState& world, std::uint32_t factionId, const Vec2& position);
    static bool isBuildQueueFull(const WorldState& world, std::uint32_t planetId);

private:
    PlacementService placementService_;
};

} // namespace gm
