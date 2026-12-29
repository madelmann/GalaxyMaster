#pragma once

// library includes
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

// project includes
#include "core/GameCommand.hpp"
#include "core/WorldRules.hpp"

namespace gm
{

    class NeutralAI
    {
     public:
        void                     configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue );
        void                     onPlacementResult( std::uint32_t factionIdValue, BuildingType buildingType, bool succeeded );
        std::vector<GameCommand> update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds );

        std::uint32_t mFactionId{ 0 };
        std::uint32_t mHomeworldId{ 0 };

     private:
        static const std::array<BuildingType, 10> kBuildingPlan;
        static constexpr double                   kGuardDistance         = 15.0;
        static constexpr std::size_t              kMaxWarships           = 6;
        static constexpr std::size_t              kPlanetsPerWarship     = 4;
        static constexpr std::ptrdiff_t           kRaidFleetSize         = 3;
        static constexpr double                   kUpdateIntervalSeconds = 2.0;

        // Sends idle ships off and orders new ones: one scout until the galaxy is
        // explored, warships in proportion to its planets, and a colony ship whenever
        // there is a free planet left for it.
        void commandShips( const WorldState& world, const WorldRules& worldRules, const Faction& faction,
                           std::vector<GameCommand>& commands ) const;
        // Attacks the nearest rival ship in sight, otherwise the raided planet, if there
        // is one. Without either it returns to the homeworld.
        void commandWarship( const WorldState& world, const Ship& warship, std::uint32_t raidedPlanetId,
                             std::vector<GameCommand>& commands ) const;
        // Goes on from another planet if the homeworld was lost.
        void moveBase( const WorldState& world );
        // The closest rival planet it has discovered; 0 for none.
        std::uint32_t nearestRivalPlanet( const WorldState& world, const Faction& faction ) const;

        std::size_t mNextBuildingIndex{ 0 };
        double      mUpdateAccumulatorSeconds{ 0.0 };
    };

} // namespace gm
