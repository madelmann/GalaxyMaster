#pragma once

// library includes
#include <cstdint>

// project includes
#include "world/PlanetMap.hpp"

namespace gm
{

    // The overall shape of a surface. The seed only varies its details. All biomes share the
    // same forms; the biome decides what fills the low ground and how much mountain there is.
    enum class PlanetForm : std::uint8_t
    {
        Continent,
        Strait,
        Islands,
        InlandSea,
        Coast,
        Rivers,
        Ridges,
        Crater,
        Volcano,
    };

    inline constexpr int kPlanetFormCount = 9;

    // The same arguments always create the same map.
    bool generatePlanetMap( PlanetMap& map, PlanetType type, std::uint32_t seed, int size = kMaxPlanetMapSize );
    bool generatePlanetMap( PlanetMap& map, PlanetType type, PlanetForm form, std::uint32_t seed, int size = kMaxPlanetMapSize );

} // namespace gm
