// library includes
#include <vector>

// project includes
#include "world/Placement.hpp"

namespace gm
{

    bool PlacementService::canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                                    const std::vector<BuildingInstance>& existingBuildings ) const
    {
        return gm::canPlaceSurfaceBuilding( planet, map, building, existingBuildings );
    }

    std::optional<SurfaceBuilding> PlacementService::findCommandCenter( const Planet& planet, const PlanetMap& map,
                                                                        const std::vector<BuildingInstance>& existingBuildings ) const
    {
        SurfaceBuilding candidate;
        if( !gm::findSurfaceBuildingPlacement( planet, map, candidate, existingBuildings ) )
        {
            return std::nullopt;
        }
        return candidate;
    }

} // namespace gm
