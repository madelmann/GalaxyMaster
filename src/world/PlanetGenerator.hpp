#pragma once

// library includes
#include <cstdint>
#include <vector>

// project includes
#include "world/PlanetMap.hpp"

namespace gm
{

    // The overall shape of a surface. The seed only varies its details.
    enum class PlanetForm : std::uint8_t
    {
        // Thea
        Continent,
        Strait,
        Islands,
        InlandSea,
        // Desert
        RockRidges,
        Crater,
        // Vulcanic
        VolcanicCone,
        LavaRift,
        // Ice
        IceSea,
        Crevasses,
    };

    // The same arguments always create the same map.
    bool generatePlanetMap( PlanetMap& map, PlanetType type, std::uint32_t seed, int size = kMaxPlanetMapSize );
    bool generatePlanetMap( PlanetMap& map, PlanetType type, PlanetForm form, std::uint32_t seed, int size = kMaxPlanetMapSize );
    const std::vector<PlanetForm>& planetForms( PlanetType type );

} // namespace gm
