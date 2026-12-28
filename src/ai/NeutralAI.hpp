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
        std::uint32_t factionId{ 0 };
        std::uint32_t homeworldId{ 0 };

        void configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue );
        void onPlacementResult( std::uint32_t factionIdValue, BuildingType buildingType, bool succeeded );

        std::vector<GameCommand> update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds );

     private:
        double                                   updateAccumulatorSeconds_{ 0.0 };
        std::size_t                              nextBuildingIndex_{ 0 };
        static constexpr double                  kUpdateIntervalSeconds = 2.0;
        static const std::array<BuildingType, 8> kBuildingPlan;
    };

} // namespace gm
