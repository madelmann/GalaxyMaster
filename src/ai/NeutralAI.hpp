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
        static const std::array<BuildingType, 8> kBuildingPlan;
        static constexpr double                  kUpdateIntervalSeconds = 2.0;

        std::size_t mNextBuildingIndex{ 0 };
        double      mUpdateAccumulatorSeconds{ 0.0 };
    };

} // namespace gm
