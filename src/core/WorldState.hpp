#pragma once

// library includes
#include <unordered_map>
#include <vector>

// project includes
#include "world/Galaxy.hpp"
#include "world/PlanetMap.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct WorldState
    {
        Galaxy                                                           galaxy;
        std::unordered_map<std::uint32_t, Faction>                       factions;
        std::unordered_map<std::uint32_t, Ship>                          ships;
        std::uint32_t                                                    localFactionId{ 1 };
        std::unordered_map<std::uint32_t, PlanetMap>                     planetMaps;
        std::unordered_map<std::uint32_t, std::vector<BuildingInstance>> buildings;
        // Orders per planet; the first is under construction, the rest are waiting.
        std::unordered_map<std::uint32_t, std::vector<ConstructionOrder>> constructionQueues;
        std::uint32_t                                                     nextBuildingId{ 1 };
        std::unordered_map<std::uint32_t, double>                         economyAccumulatorSeconds;

        Planet*        findPlanet( std::uint32_t planetId );
        const Planet*  findPlanet( std::uint32_t planetId ) const;
        Faction*       findFaction( std::uint32_t factionId );
        const Faction* findFaction( std::uint32_t factionId ) const;
        Ship*          findShip( std::uint32_t shipId );
        const Ship*    findShip( std::uint32_t shipId ) const;
        // Finds a completed building, or the order of an unfinished one. A building
        // keeps its ID when it is completed.
        const BuildingInstance*  findBuilding( std::uint32_t planetId, std::uint32_t buildingId ) const;
        const ConstructionOrder* findOrder( std::uint32_t planetId, std::uint32_t orderId ) const;
        bool                     hasBuilding( std::uint32_t planetId, BuildingType type ) const;
        Faction&                 localFaction();
        const Faction&           localFaction() const;
    };

} // namespace gm
