#pragma once

// library includes
#include <optional>
#include <vector>

// project includes
#include "world/PlanetMap.hpp"
#include "world/Types.hpp"

namespace gm
{

    class PlacementService
    {
     public:
        bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                      const std::vector<BuildingInstance>& existingBuildings ) const;

        std::optional<SurfaceBuilding> findCommandCenter( const Planet& planet, const PlanetMap& map,
                                                          const std::vector<BuildingInstance>& existingBuildings ) const;
    };

} // namespace gm
