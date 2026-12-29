#pragma once

// library includes
#include <map>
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
        Galaxy                                                           mGalaxy;
        std::unordered_map<std::uint32_t, Faction>                       mFactions;
        std::unordered_map<std::uint32_t, Ship>                          mShips;
        std::uint32_t                                                    mLocalFactionId{ 1 };
        std::unordered_map<std::uint32_t, PlanetMap>                     mPlanetMaps;
        std::unordered_map<std::uint32_t, std::vector<BuildingInstance>> mBuildings;
        // Orders per planet; the first is under construction, the rest are waiting.
        std::unordered_map<std::uint32_t, std::vector<ConstructionOrder>> mConstructionQueues;
        // Ship orders per Starport, by its building ID, in the same way. All queues of a
        // planet share its industry evenly.
        std::map<std::uint32_t, std::vector<ShipOrder>> mShipQueues;
        std::uint32_t                                   mNextBuildingId{ 1 }; // Also numbers all orders.
        std::uint32_t                                   mNextShipId{ 1 };
        // The playable space reaches this far from the centre in both directions.
        Vec2                                      mHalfExtent{};
        std::unordered_map<std::uint32_t, double> mEconomyAccumulatorSeconds;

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
