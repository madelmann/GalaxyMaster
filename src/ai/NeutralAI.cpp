#include "ai/NeutralAI.hpp"

#include "world/Buildings.hpp"
#include "world/PlanetMap.hpp"
#include "world/Technologies.hpp"

#include <cstdlib>

namespace gm {

const std::array<BuildingType, 8> NeutralAI::kBuildingPlan{{
    BuildingType::DrillingTower,
    BuildingType::Laboratory,
    BuildingType::TradingPost,
    BuildingType::Laboratory,
    BuildingType::Windtrap,
    BuildingType::Laboratory,
    BuildingType::IronMine,
    BuildingType::Starport,
}};

void NeutralAI::configure(std::uint32_t factionIdValue,
                          std::uint32_t homeworldIdValue) {
    factionId = factionIdValue;
    homeworldId = homeworldIdValue;
    updateAccumulatorSeconds_ = 0.0;
    nextBuildingIndex_ = 0;
}

void NeutralAI::onPlacementResult(std::uint32_t factionIdValue,
                                  BuildingType buildingType,
                                  bool succeeded) {
    if (!succeeded || factionIdValue != factionId ||
        nextBuildingIndex_ >= kBuildingPlan.size()) {
        return;
    }
    if (kBuildingPlan[nextBuildingIndex_] != buildingType) return;
    ++nextBuildingIndex_;
}

std::vector<GameCommand> NeutralAI::update(
    const WorldState& world, const WorldRules& worldRules,
    double deltaSeconds) {
    std::vector<GameCommand> commands;
    updateAccumulatorSeconds_ += deltaSeconds;
    if (updateAccumulatorSeconds_ < kUpdateIntervalSeconds) return commands;
    updateAccumulatorSeconds_ -= kUpdateIntervalSeconds;

    const Faction* faction = world.findFaction(factionId);
    if (!faction) return commands;
    if (!faction->currentResearch) {
        for (const TechnologyDefinition& definition : technologyDefinitions()) {
            if (!canResearch(*faction, definition.technology)) continue;
            commands.emplace_back(SelectResearch{factionId, definition.technology});
            break;
        }
    }

    if (nextBuildingIndex_ >= kBuildingPlan.size()) return commands;

    const Planet* planet = world.findPlanet(homeworldId);
    if (!planet || planet->ownerFactionId != factionId) return commands;
    const auto mapIt = world.planetMaps.find(homeworldId);
    if (mapIt == world.planetMaps.end()) return commands;

    const PlanetMap& map = mapIt->second;
    const int centerX = map.size / 2;
    const int centerY = map.size / 2;
    const BuildingType buildingType =
        kBuildingPlan[nextBuildingIndex_];
    const BuildingDefinition* definition = buildingDefinition(buildingType);
    // Wait for the technology instead of searching for a site in vain.
    if (!definition || !isUnlocked(*faction, *definition)) return commands;

    for (int ring = 0; ring < map.size; ++ring) {
        for (int y = centerY - ring; y <= centerY + ring; ++y) {
            for (int x = centerX - ring; x <= centerX + ring; ++x) {
                if (std::abs(x - centerX) != ring &&
                    std::abs(y - centerY) != ring) continue;
                const Vec2 worldPosition =
                    planetMapTileCenter(*planet, map, x, y);
                const std::optional<PlacementPreview> preview =
                    worldRules.previewBuilding(
                        world, factionId, worldPosition, buildingType);
                if (!preview || !preview->canPlace ||
                    preview->planetId != planet->id) continue;

                commands.emplace_back(
                    PlaceBuilding{factionId, worldPosition, buildingType});
                return commands;
            }
        }
    }
    return commands;
}

} // namespace gm
