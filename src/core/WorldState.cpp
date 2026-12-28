#include "core/WorldState.hpp"

namespace gm {

Planet* WorldState::findPlanet(std::uint32_t planetId) {
    return galaxy.findPlanet(planetId);
}

const Planet* WorldState::findPlanet(std::uint32_t planetId) const {
    return galaxy.findPlanet(planetId);
}

Faction* WorldState::findFaction(std::uint32_t factionId) {
    const auto it = factions.find(factionId);
    return it == factions.end() ? nullptr : &it->second;
}

const Faction* WorldState::findFaction(std::uint32_t factionId) const {
    const auto it = factions.find(factionId);
    return it == factions.end() ? nullptr : &it->second;
}

Ship* WorldState::findShip(std::uint32_t shipId) {
    const auto it = ships.find(shipId);
    return it == ships.end() ? nullptr : &it->second;
}

const Ship* WorldState::findShip(std::uint32_t shipId) const {
    const auto it = ships.find(shipId);
    return it == ships.end() ? nullptr : &it->second;
}

bool WorldState::hasBuilding(std::uint32_t planetId, BuildingType type) const {
    const auto it = buildings.find(planetId);
    if (it == buildings.end()) return false;
    for (const BuildingInstance& building : it->second) {
        if (building.type == type) return true;
    }
    return false;
}

Faction& WorldState::localFaction() {
    return factions.at(localFactionId);
}

const Faction& WorldState::localFaction() const {
    return factions.at(localFactionId);
}

} // namespace gm
