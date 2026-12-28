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
        std::uint32_t seed{ 20261227U };
        // Additional planets per biome; the fixed Thea homeworld is separate.
        std::array<std::size_t, kPlanetBiomeCount> additionalPlanetsByBiome{ 8, 8, 8, 8 };
        double                                     halfWidth{ 600.0 };
        double                                     halfHeight{ 350.0 };
        double                                     minimumRadius{ 13.0 };
        double                                     maximumRadius{ 34.0 };
        double                                     homeworldExclusionRadius{ 0.0 };
        double                                     minimumPlanetGap{ 70.0 };
    };

    class Galaxy
    {
     public:
        bool                       generate( const GalaxyGenerationConfig& config, std::string& error );
        const std::vector<Planet>& planets() const
        {
            return planets_;
        }
        Planet*       findPlanet( std::uint32_t id );
        const Planet* findPlanet( std::uint32_t id ) const;

     private:
        std::vector<Planet> planets_;
    };

} // namespace gm
