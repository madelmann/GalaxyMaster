#include "core/WorldRules.hpp"

#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

#include <algorithm>

namespace gm {
namespace {

// Tiles are taken by completed buildings and by every queued order.
std::vector<BuildingInstance> occupiedSites(const WorldState& world,
                                            std::uint32_t planetId) {
    std::vector<BuildingInstance> sites;
    const auto buildingsIt = world.buildings.find(planetId);
    if (buildingsIt != world.buildings.end()) sites = buildingsIt->second;
    const auto queueIt = world.constructionQueues.find(planetId);
    if (queueIt != world.constructionQueues.end()) {
        for (const ConstructionOrder& order : queueIt->second) {
            sites.push_back(order.building);
        }
    }
    return sites;
}

bool coversTile(const BuildingInstance& building, int tileX, int tileY) {
    return std::any_of(building.footprint.begin(), building.footprint.end(),
                       [&](const TileOffset& offset) {
                           return building.tileX + offset.x == tileX &&
                                  building.tileY + offset.y == tileY;
                       });
}

// Completes the chosen technology once the pooled research covers its cost.
void advanceResearch(Faction& faction) {
    if (!faction.currentResearch) return;
    const TechnologyDefinition* definition =
        technologyDefinition(*faction.currentResearch);
    if (!definition || faction.researchPoints < definition->researchRequired) return;
    faction.researchPoints -= definition->researchRequired;
    faction.technologies.push_back(definition->technology);
    faction.currentResearch = std::nullopt;
}

// Gives each faction's homeworld its species' biome. Types are swapped with an
// unclaimed planet where possible so the configured biome counts are preserved.
void assignHomeworldBiomes(Galaxy& galaxy, const MatchSetup& setup) {
    const auto isHomeworld = [&](std::uint32_t planetId) {
        return std::any_of(
            setup.factions.begin(), setup.factions.end(),
            [&](const MatchFactionSetup& faction) {
                return faction.homeworldId == planetId;
            });
    };
    for (const MatchFactionSetup& faction : setup.factions) {
        Planet* homeworld = galaxy.findPlanet(faction.homeworldId);
        const PlanetType wanted = faction.species.homeworldType;
        if (!homeworld || homeworld->type == wanted) continue;
        for (const Planet& candidate : galaxy.planets()) {
            if (candidate.type != wanted || isHomeworld(candidate.id)) continue;
            galaxy.findPlanet(candidate.id)->type = homeworld->type;
            break;
        }
        homeworld->type = wanted;
    }
}

} // namespace

const ConstructionOrder* WorldRules::findOrderAt(
    const WorldState& world, std::uint32_t factionId, const Vec2& position) {
    for (const auto& [planetId, queue] : world.constructionQueues) {
        const Planet* planet = world.findPlanet(planetId);
        const auto mapIt = world.planetMaps.find(planetId);
        int tileX = 0;
        int tileY = 0;
        if (!planet || mapIt == world.planetMaps.end() ||
            !planetMapTileAtWorldPosition(*planet, mapIt->second, position,
                                          tileX, tileY)) {
            continue;
        }
        for (const ConstructionOrder& order : queue) {
            if (order.factionId == factionId &&
                coversTile(order.building, tileX, tileY)) {
                return &order;
            }
        }
    }
    return nullptr;
}

const BuildingInstance* WorldRules::findBuildingAt(
    const WorldState& world, std::uint32_t factionId, const Vec2& position) {
    for (const auto& [planetId, buildings] : world.buildings) {
        const Planet* planet = world.findPlanet(planetId);
        const auto mapIt = world.planetMaps.find(planetId);
        int tileX = 0;
        int tileY = 0;
        if (!planet || mapIt == world.planetMaps.end() ||
            !planetMapTileAtWorldPosition(*planet, mapIt->second, position,
                                          tileX, tileY)) {
            continue;
        }
        for (const BuildingInstance& building : buildings) {
            if (building.factionId == factionId &&
                coversTile(building, tileX, tileY)) {
                return &building;
            }
        }
    }
    return nullptr;
}

bool WorldRules::isBuildQueueFull(const WorldState& world,
                                  std::uint32_t planetId) {
    const auto it = world.constructionQueues.find(planetId);
    return it != world.constructionQueues.end() &&
           it->second.size() >= kMaxBuildQueueLength;
}

bool WorldRules::initializeMatch(WorldState& world, const MatchSetup& setup,
                                 std::string& error) {
    world = WorldState{};

    if (!world.galaxy.generate(setup.galaxy, error)) return false;
    assignHomeworldBiomes(world.galaxy, setup);

    for (const Planet& planet : world.galaxy.planets()) {
        PlanetMap map;
        const std::uint32_t mapSeed =
            setup.galaxy.seed ^ (planet.id * 0x9E3779B9U);
        const int mapSize = planetMapSizeForRadius(planet.radius);
        if (!generatePlanetMap(map, planet.type, mapSeed, mapSize)) {
            error = "Could not generate surface map.";
            return false;
        }
        world.planetMaps.emplace(planet.id, std::move(map));
    }

    world.localFactionId = setup.localFactionId;
    for (const MatchFactionSetup& factionSetup : setup.factions) {
        Faction faction;
        faction.id = factionSetup.id;
        faction.name = factionSetup.name;
        faction.species = factionSetup.species;
        faction.homeworldId = factionSetup.homeworldId;
        faction.resources = factionSetup.startingResources;
        if (setup.revealGalaxyToLocalFaction &&
            factionSetup.id == setup.localFactionId) {
            for (const Planet& planet : world.galaxy.planets()) {
                faction.discoveredPlanetIds.push_back(planet.id);
            }
        }
        world.factions.emplace(faction.id, faction);

        Planet* homeworld = world.galaxy.findPlanet(faction.homeworldId);
        if (homeworld) homeworld->ownerFactionId = faction.id;
    }

    for (const MatchFactionSetup& factionSetup : setup.factions) {
        if (!placeCommandCenter(world, factionSetup.homeworldId)) {
            error = "Could not place the command centre on a homeworld.";
            return false;
        }
    }

    error.clear();
    return true;
}

bool WorldRules::placeCommandCenter(WorldState& world, std::uint32_t planetId) {
    const Planet* planet = world.galaxy.findPlanet(planetId);
    const auto mapIt = world.planetMaps.find(planetId);
    if (!planet || mapIt == world.planetMaps.end()) return false;

    std::vector<BuildingInstance>& existing = world.buildings[planetId];
    if (world.hasBuilding(planetId, BuildingType::CommandCenter)) return true;

    const std::optional<SurfaceBuilding> center =
        placementService_.findCommandCenter(*planet, mapIt->second, existing);
    if (!center) return false;

    BuildingInstance building;
    building.tileX = center->tileX;
    building.tileY = center->tileY;
    building.visualWidthTiles = center->visualWidthTiles;
    building.visualHeightTiles = center->visualHeightTiles;
    building.visualPivotOffsetXTiles = center->visualPivotOffsetXTiles;
    building.visualPivotOffsetYTiles = center->visualPivotOffsetYTiles;
    building.footprint = center->footprint;
    building.id = world.nextBuildingId++;
    building.factionId = planet->ownerFactionId;
    building.type = BuildingType::CommandCenter;
    existing.push_back(building);
    return true;
}

bool WorldRules::colonizePlanet(WorldState& world, std::uint32_t planetId,
                                std::uint32_t factionId) {
    Planet* planet = world.galaxy.findPlanet(planetId);
    if (!planet) return false;
    if (planet->ownerFactionId != 0 &&
        planet->ownerFactionId == factionId) return false;

    // Reject planets without a command-centre site before changing any state.
    if (!world.hasBuilding(planetId, BuildingType::CommandCenter)) {
        const auto mapIt = world.planetMaps.find(planetId);
        if (mapIt == world.planetMaps.end() ||
            !placementService_.findCommandCenter(
                *planet, mapIt->second, world.buildings[planetId])) {
            return false;
        }
    }

    for (BuildingInstance& building : world.buildings[planetId]) {
        building.factionId = factionId;
    }
    planet->ownerFactionId = factionId;
    world.constructionQueues.erase(planetId);
    return placeCommandCenter(world, planetId);
}

std::optional<PlacementPreview> WorldRules::previewBuilding(
    const WorldState& world, std::uint32_t factionId,
    const Vec2& position, BuildingType type) const {
    for (const Planet& planet : world.galaxy.planets()) {
        const double dx = position.x - planet.position.x;
        const double dy = position.y - planet.position.y;
        if (dx * dx + dy * dy > planet.radius * planet.radius ||
            planet.ownerFactionId != factionId) {
            continue;
        }
        const auto mapIt = world.planetMaps.find(planet.id);
        if (mapIt == world.planetMaps.end()) return std::nullopt;
        const std::vector<BuildingInstance> existing =
            occupiedSites(world, planet.id);
        std::optional<PlacementPreview> preview =
            placementService_.previewSurfaceBuilding(
                planet, mapIt->second, position, existing);
        if (preview) {
            preview->planetId = planet.id;
            preview->type = type;
            const int candidateX = preview->building.tileX;
            const int candidateY = preview->building.tileY;
            const BuildingDefinition* definition = buildingDefinition(type);
            if (!definition) return std::nullopt;
            preview->building = definition->surface;
            preview->building.tileX = candidateX;
            preview->building.tileY = candidateY;
            preview->canPlace =
                placementService_.canPlaceSurfaceBuilding(
                    planet, mapIt->second, preview->building, existing);
            if (isBuildQueueFull(world, planet.id)) preview->canPlace = false;
            const Faction* faction = world.findFaction(factionId);
            preview->canPlace = preview->canPlace &&
                (type != BuildingType::CommandCenter ||
                 !world.hasBuilding(planet.id, BuildingType::CommandCenter)) &&
                faction && !faction->resources.inDebt() &&
                isUnlocked(*faction, *definition);
        }
        return preview;
    }
    return std::nullopt;
}

bool WorldRules::placeBuildingAtWorldPosition(
    WorldState& world, std::uint32_t factionId,
    const Vec2& position, BuildingType type) {
    const std::optional<PlacementPreview> preview =
        previewBuilding(world, factionId, position, type);
    if (!preview || !preview->canPlace || !preview->planetId) return false;

    if (type == BuildingType::CommandCenter &&
        world.hasBuilding(*preview->planetId, BuildingType::CommandCenter)) {
        return false;
    }

    const BuildingDefinition* definition = buildingDefinition(type);
    if (!definition) return false;

    BuildingInstance building;
    building.tileX = preview->building.tileX;
    building.tileY = preview->building.tileY;
    building.visualWidthTiles = preview->building.visualWidthTiles;
    building.visualHeightTiles = preview->building.visualHeightTiles;
    building.visualPivotOffsetXTiles = preview->building.visualPivotOffsetXTiles;
    building.visualPivotOffsetYTiles = preview->building.visualPivotOffsetYTiles;
    building.footprint = preview->building.footprint;
    building.id = world.nextBuildingId++;
    building.factionId = factionId;
    building.type = type;

    ConstructionOrder order;
    order.id = building.id;
    order.planetId = *preview->planetId;
    order.factionId = factionId;
    order.buildingType = type;
    order.building = building;
    order.requiredIndustry = definition->industryRequired;
    order.accumulatedIndustry = 0;
    world.constructionQueues[*preview->planetId].push_back(std::move(order));
    return true;
}

std::optional<PlacementPreview> WorldRules::previewColonization(
    const WorldState& world, std::uint32_t factionId,
    const Vec2& position) const {
    const Faction* faction = world.findFaction(factionId);
    if (!faction) return std::nullopt;
    for (const Planet& planet : world.galaxy.planets()) {
        const double dx = position.x - planet.position.x;
        const double dy = position.y - planet.position.y;
        if (dx * dx + dy * dy > planet.radius * planet.radius ||
            planet.ownerFactionId != 0) {
            continue;
        }
        const auto mapIt = world.planetMaps.find(planet.id);
        if (mapIt == world.planetMaps.end()) return std::nullopt;
        std::vector<BuildingInstance> noExistingBuildings;
        const std::optional<SurfaceBuilding> center =
            placementService_.findCommandCenter(
                planet, mapIt->second, noExistingBuildings);
        if (!center) return std::nullopt;
        return PlacementPreview{
            *center,
            faction->resources.canAfford({economy::kColonyCost}) &&
                placementService_.canPlaceSurfaceBuilding(
                    planet, mapIt->second, *center, noExistingBuildings),
            planet.id};
    }
    return std::nullopt;
}

bool WorldRules::colonizePlanetAtWorldPosition(
    WorldState& world, std::uint32_t factionId,
    const Vec2& position) {
    const std::optional<PlacementPreview> preview =
        previewColonization(world, factionId, position);
    if (!preview || !preview->canPlace || !preview->planetId) return false;
    if (!colonizePlanet(world, *preview->planetId, factionId)) return false;

    // The preview has already confirmed that the faction can afford this.
    Faction* faction = world.findFaction(factionId);
    return faction && faction->resources.subtract({economy::kColonyCost});
}

bool WorldRules::cancelOrder(WorldState& world, std::uint32_t factionId,
                             std::uint32_t planetId, std::uint32_t orderId) {
    const auto queueIt = world.constructionQueues.find(planetId);
    if (queueIt == world.constructionQueues.end()) return false;
    const auto removed = std::erase_if(
        queueIt->second, [&](const ConstructionOrder& order) {
            return order.id == orderId && order.factionId == factionId;
        });
    if (queueIt->second.empty()) world.constructionQueues.erase(queueIt);
    return removed > 0;
}

bool WorldRules::cancelOrderAt(WorldState& world, std::uint32_t factionId,
                               const Vec2& position) {
    const ConstructionOrder* order = findOrderAt(world, factionId, position);
    return order && cancelOrder(world, factionId, order->planetId, order->id);
}

bool WorldRules::demolishAt(WorldState& world, std::uint32_t factionId,
                            const Vec2& position) {
    const BuildingInstance* building = findBuildingAt(world, factionId, position);
    if (!building) return cancelOrderAt(world, factionId, position);
    if (building->type == BuildingType::CommandCenter) return false;

    const std::uint32_t buildingId = building->id;
    for (auto& [planetId, buildings] : world.buildings) {
        (void)planetId;
        if (std::erase_if(buildings, [buildingId](const BuildingInstance& candidate) {
                return candidate.id == buildingId;
            }) > 0) {
            return true;
        }
    }
    return false;
}

bool WorldRules::selectResearch(WorldState& world, std::uint32_t factionId,
                                Technology technology) {
    Faction* faction = world.findFaction(factionId);
    if (!faction || !canResearch(*faction, technology)) return false;
    faction->currentResearch = technology;
    return true;
}

void WorldRules::updateEconomy(WorldState& world, double deltaSeconds) {
    if (deltaSeconds <= 0.0) return;

    for (auto& [factionId, faction] : world.factions) {
        double& accumulator = world.economyAccumulatorSeconds[factionId];
        accumulator += deltaSeconds;
        if (accumulator < 1.0) continue;

        const int wholeSeconds = static_cast<int>(accumulator);
        accumulator -= static_cast<double>(wholeSeconds);

        const economy::EmpireOutput output = economy::empireOutput(world, factionId);
        faction.resources.add({output.credits * wholeSeconds});
        faction.researchPoints += output.research * wholeSeconds;
        advanceResearch(faction);
    }
}

void WorldRules::updateConstruction(WorldState& world, double deltaSeconds) {
    if (deltaSeconds <= 0.0) return;

    for (auto it = world.constructionQueues.begin();
         it != world.constructionQueues.end();) {
        const std::uint32_t planetId = it->first;
        std::vector<ConstructionOrder>& queue = it->second;
        Planet* planet = world.findPlanet(planetId);
        if (!planet || queue.empty()) {
            it = world.constructionQueues.erase(it);
            continue;
        }
        ConstructionOrder& order = queue.front();
        order.accumulatedIndustry +=
            economy::colonyOutput(world, *planet).industry * deltaSeconds;
        if (order.accumulatedIndustry >= order.requiredIndustry) {
            world.buildings[planetId].push_back(order.building);
            queue.erase(queue.begin());
                }
        // An empty queue has no entry in the map.
        if (queue.empty()) it = world.constructionQueues.erase(it);
        else ++it;
    }
}

} // namespace gm
