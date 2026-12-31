#pragma once

// library includes
#include <array>
#include <cstddef>
#include <string>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    inline constexpr std::size_t kPlanetBiomeCount = 4;

    struct GalaxyGenerationConfig
    {
        std::uint32_t mSeed{ 20261227U };
        // Additional planets per biome; the fixed Thea homeworld is separate.
        std::array<std::size_t, kPlanetBiomeCount> mAdditionalPlanetsByBiome{ 8, 8, 8, 8 };
        double                                     mHalfWidth{ 600.0 };
        double                                     mHalfHeight{ 350.0 };
        double                                     mMinimumRadius{ 13.0 };
        double                                     mMaximumRadius{ 34.0 };
        double                                     mHomeworldExclusionRadius{ 0.0 };
        double                                     mMinimumPlanetGap{ 70.0 };
    };

    class Galaxy
    {
     public:
        Planet*                    findPlanet( std::uint32_t id );
        const Planet*              findPlanet( std::uint32_t id ) const;
        bool                       generate( const GalaxyGenerationConfig& config, std::string& error );
        const std::vector<Planet>& planets() const
        {
            return mPlanets;
        }
        // Replaces all planets by those of a saved match.
        void restore( std::vector<Planet> planets );

     private:
        std::vector<Planet> mPlanets;
    };

} // namespace gm
