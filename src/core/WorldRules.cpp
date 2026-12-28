#include "core/WorldRules.hpp"

#include <algorithm>

namespace gm {
namespace {
const std::vector<BuildingInstance> kNoBuildings;
}

bool WorldRules::initializeMatch(WorldState& world, const MatchSetup& setup,
                                 std::string& error) {
    world.galaxy = Galaxy{};
    world.factions.clear();
    world.ships.clear();
    world.planetMaps.clear();
    world.buildings.clear();
    world.nextBuildingId = 1;

    if (!world.galaxy.generate(setup.galaxy, error)) return false;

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
    if (!planet || planet->ownerFactionId != 0) return false;
    planet->ownerFactionId = factionId;
    world.buildings[planetId].clear();
    return placeCommandCenter(world, planetId);
}

std::optional<PlacementPreview> WorldRules::previewBuilding(
    WorldState& world, std::uint32_t factionId,
    const Vec2& position) const {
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
        if (preview) preview->planetId = planet.id;
        return preview;
    }
    return std::nullopt;
}

bool WorldRules::placeBuildingAtWorldPosition(
    WorldState& world, std::uint32_t factionId,
    const Vec2& position) {
    const std::optional<PlacementPreview> preview =
        previewBuilding(world, factionId, position);
    if (!preview || !preview->canPlace || !preview->planetId) return false;

    BuildingInstance building;
    building.tileX = preview->building.tileX;
    building.tileY = preview->building.tileY;
    building.visualWidthTiles = preview->building.visualWidthTiles;
    building.visualHeightTiles = preview->building.visualHeightTiles;
    building.footprint = preview->building.footprint;
    building.id = world.nextBuildingId++;
    building.factionId = factionId;
    building.type = BuildingType::CommandCenter;
    world.buildings[*preview->planetId].push_back(building);
    return true;
}

std::optional<PlacementPreview> WorldRules::previewColonization(
    WorldState& world, const Vec2& position) const {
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

} // namespace gm
