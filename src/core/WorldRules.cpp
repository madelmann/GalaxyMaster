#include "core/WorldRules.hpp"

#include <algorithm>

namespace gm {
namespace {
const std::vector<BuildingInstance> kNoBuildings;

SurfaceBuilding smallBuilding(float visualWidth, float visualHeight,
                              float pivotX, float pivotY,
                              std::vector<TileOffset> footprint) {
    SurfaceBuilding building;
    building.visualWidthTiles = visualWidth;
    building.visualHeightTiles = visualHeight;
    building.visualPivotOffsetXTiles = pivotX;
    building.visualPivotOffsetYTiles = pivotY;
    building.footprint = std::move(footprint);
    return building;
}

const std::array<BuildingDefinition, 7>& buildingDefinitions() {
    static const std::array<BuildingDefinition, 7> definitions{{
        {BuildingType::CommandCenter, "Command Centre", {250}, 400, 0,
         {{0, 0, 0}, {0}},
         smallBuilding(3.0F, 3.0F, 0.0F, 0.0F,
                       {{-1, -1}, {0, -1}, {1, -1},
                        {-1, 0}, {0, 0}, {1, 0},
                        {-1, 1}, {0, 1}, {1, 1}})},
        {BuildingType::DrillingTower, "Bohrturm", {150}, 100, 1,
         {{2, 0, 0}, {0}},
         smallBuilding(2.0F, 2.0F, -0.5F, -0.5F,
                       {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}})},
        {BuildingType::IronMine, "Erzmine", {200}, 150, 1,
         {{3, 0, 0}, {0}},
         smallBuilding(2.0F, 2.0F, -0.5F, -0.5F,
                       {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}})},
        {BuildingType::Barracks, "Barracks", {180}, 200, 1,
         {{0, 0, 0}, {0}},
         smallBuilding(2.0F, 2.0F, -0.5F, -0.5F,
                       {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}})},
        {BuildingType::Repair, "Repair", {220}, 180, 2,
         {{0, 0, 0}, {0}},
         smallBuilding(3.0F, 2.0F, 0.0F, -0.5F,
                       {{-1, -1}, {0, -1}, {1, -1},
                        {-1, 0}, {0, 0}, {1, 0}})},
        {BuildingType::Starport, "Starport", {400}, 500, 3,
         {{0, 0, 0}, {5}},
         smallBuilding(3.0F, 3.0F, 0.0F, 0.0F,
                       {{-1, -1}, {0, -1}, {1, -1},
                        {-1, 0}, {0, 0}, {1, 0},
                        {-1, 1}, {0, 1}, {1, 1}})},
        {BuildingType::Windtrap, "Windtrap", {120}, 100, 0,
         {{0, 4, 0}, {0}},
         smallBuilding(2.0F, 2.0F, -0.5F, -0.5F,
                       {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}})},
    }};
    return definitions;
}

const BuildingDefinition* buildingDefinition(BuildingType type) {
    for (const BuildingDefinition& definition : buildingDefinitions()) {
        if (definition.type == type) return &definition;
    }
    return nullptr;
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

void WorldRules::recalculatePlanetProduction(
    WorldState& world, std::uint32_t planetId) {
    Planet* planet = world.findPlanet(planetId);
    if (!planet) return;
    planet->production = planet->baseProduction;

    const auto it = world.buildings.find(planetId);
    if (it == world.buildings.end()) return;
    for (const BuildingInstance& building : it->second) {
        const BuildingDefinition* definition =
            buildingDefinition(building.type);
        if (!definition) continue;
        planet->production.industry +=
            definition->production.planet.industry;
        planet->production.energy +=
            definition->production.planet.energy;
        planet->production.research +=
            definition->production.planet.research;
    }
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
    recalculatePlanetProduction(world, planetId);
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
    recalculatePlanetProduction(world, planetId);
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
        const auto existingIt = world.buildings.find(planet.id);
        const std::vector<BuildingInstance>& existing =
            existingIt == world.buildings.end()
                ? kNoBuildings
                : existingIt->second;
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
            const auto queueIt =
                world.constructionQueues.find(planet.id);
            if (queueIt != world.constructionQueues.end()) {
                preview->canPlace = false;
            }
            if (planet.production.energy < definition->energyRequired) {
                preview->canPlace = false;
            }
            const Faction* faction = world.findFaction(factionId);
            preview->canPlace = preview->canPlace &&
                (type != BuildingType::CommandCenter ||
                 !world.hasBuilding(planet.id, BuildingType::CommandCenter)) &&
                faction && faction->resources.canAfford(definition->cost);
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

    Faction* faction = world.findFaction(factionId);
    const BuildingDefinition* definition = buildingDefinition(type);
    if (!definition || !faction ||
        !faction->resources.subtract(definition->cost)) return false;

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
    order.requiredEnergy = definition->energyRequired;
    order.accumulatedIndustry = 0;
    world.constructionQueues[*preview->planetId] = order;
    return true;
}

std::optional<PlacementPreview> WorldRules::previewColonization(
    const WorldState& world, const Vec2& position) const {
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
        previewColonization(world, position);
    if (!preview || !preview->planetId) return false;
    return colonizePlanet(world, *preview->planetId, factionId);
}

void WorldRules::updateEconomy(WorldState& world, double deltaSeconds) {
    if (deltaSeconds <= 0.0) return;

    for (auto& [factionId, faction] : world.factions) {
        double& accumulator = world.economyAccumulatorSeconds[factionId];
        accumulator += deltaSeconds;
        if (accumulator < 1.0) continue;

        const int wholeSeconds = static_cast<int>(accumulator);
        accumulator -= static_cast<double>(wholeSeconds);

        ResourceStock income;
        for (const auto& [planetId, buildings] : world.buildings) {
            (void)planetId;
            for (const BuildingInstance& building : buildings) {
                if (building.factionId != factionId) continue;
                const BuildingDefinition* definition =
                    buildingDefinition(building.type);
                if (!definition) continue;
                income.credits +=
                    definition->production.factionPerSecond.credits *
                    wholeSeconds;
            }
        }
        faction.resources.add(income);
    }
}

void WorldRules::updateConstruction(WorldState& world, double deltaSeconds) {
    if (deltaSeconds <= 0.0) return;

    for (auto it = world.constructionQueues.begin();
         it != world.constructionQueues.end();) {
        const std::uint32_t planetId = it->first;
        ConstructionOrder& order = it->second;
        Planet* planet = world.findPlanet(planetId);
        if (!planet) {
            it = world.constructionQueues.erase(it);
            continue;
        }
        const int industry = std::max(planet->production.industry, 0);
        const bool energyAvailable =
            planet->production.energy >= order.requiredEnergy;
        if (energyAvailable) {
            order.accumulatedIndustry +=
                industry * deltaSeconds;
        }
        if (order.accumulatedIndustry >= order.requiredIndustry) {
            world.buildings[planetId].push_back(order.building);
            it = world.constructionQueues.erase(it);
            recalculatePlanetProduction(world, planetId);
        } else {
            ++it;
        }
    }
}

} // namespace gm
