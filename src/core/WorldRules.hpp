#pragma once

#include "core/MatchSetup.hpp"
#include "core/WorldState.hpp"
#include "world/PlacementPreview.hpp"
#include "world/Placement.hpp"
#include "world/Types.hpp"

#include <optional>
#include <string>

namespace gm {

class WorldRules {
public:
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
    void updateEconomy(WorldState& world, double deltaSeconds);
    void updateConstruction(WorldState& world, double deltaSeconds);

    std::optional<PlacementPreview> previewBuilding(
        const WorldState& world, std::uint32_t factionId,
        const Vec2& position,
        BuildingType type) const;
    std::optional<PlacementPreview> previewColonization(
        const WorldState& world, const Vec2& position) const;

    static const BuildingDefinition* buildingDefinition(BuildingType type);
    static ResourceStock incomePerSecond(const WorldState& world,
                                         std::uint32_t factionId);

private:
    PlacementService placementService_;
    void recalculatePlanetProduction(WorldState& world,
                                     std::uint32_t planetId);
};

} // namespace gm
