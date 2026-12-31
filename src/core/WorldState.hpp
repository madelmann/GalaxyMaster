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

    // How the match stands for one faction.
    enum class MatchResult
    {
        Open,
        Victory,
        Defeat,
    };

    struct WorldState
    {
        Galaxy                                                           mGalaxy;
        std::unordered_map<std::uint32_t, Faction>                       mFactions;
        std::unordered_map<std::uint32_t, Ship>                          mShips;
        std::uint32_t                                                    mLocalFactionId{ 1 };
        std::unordered_map<std::uint32_t, PlanetMap>                     mPlanetMaps;
        std::unordered_map<std::uint32_t, std::vector<BuildingInstance>> mBuildings;
        std::unordered_map<std::uint32_t, std::vector<Ruin>>             mRuins; // By planet.
        // Orders per planet; the first is under construction, the rest are waiting.
        std::unordered_map<std::uint32_t, std::vector<ConstructionOrder>> mConstructionQueues;
        // Ship orders per Starport, by its building ID, in the same way. All queues of a
        // planet share its industry evenly.
        std::map<std::uint32_t, std::vector<ShipOrder>> mShipQueues;
        std::vector<Relation>                           mRelations;                  // One per pair that has met.
        double                                          mContactCheckSeconds{ 0.0 }; // Since the last search for contacts.
        std::vector<TradeRoute>                         mTradeRoutes;                // Oldest first.
        std::vector<ResearchRoute>                      mResearchRoutes;             // Oldest first.
        std::uint32_t                                   mNextBuildingId{ 1 };        // Also numbers all orders.
        std::uint32_t                                   mNextShipId{ 1 };
        // The playable space reaches this far from the centre in both directions.
        Vec2          mHalfExtent{};
        double        mEconomySeconds{ 0.0 }; // Since the last step of the economy.
        double        mElapsedSeconds{ 0.0 };
        std::uint32_t mWinnerFactionId{ 0 }; // 0 while the match is undecided.

        Planet*        findPlanet( std::uint32_t planetId );
        const Planet*  findPlanet( std::uint32_t planetId ) const;
        Faction*       findFaction( std::uint32_t factionId );
        const Faction* findFaction( std::uint32_t factionId ) const;
        Ship*          findShip( std::uint32_t shipId );
        const Ship*    findShip( std::uint32_t shipId ) const;
        // Finds a completed building, or the order of an unfinished one. A building
        // keeps its ID when it is completed.
        const BuildingInstance* findBuilding( std::uint32_t planetId, std::uint32_t buildingId ) const;
        // The oldest completed building of this type on the planet.
        const BuildingInstance*  findBuildingOfType( std::uint32_t planetId, BuildingType type ) const;
        const ConstructionOrder* findOrder( std::uint32_t planetId, std::uint32_t orderId ) const;
        bool                     hasBuilding( std::uint32_t planetId, BuildingType type ) const;
        Faction&                 localFaction();
        const Faction&           localFaction() const;
        MatchResult              resultFor( std::uint32_t factionId ) const;
    };

} // namespace gm
