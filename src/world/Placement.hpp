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
        // Whether there is any site for one.
        bool canPlaceCommandCenter( const Planet& planet, const PlanetMap& map,
                                    const std::vector<BuildingInstance>& existingBuildings ) const;
        bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                      const std::vector<BuildingInstance>& existingBuildings ) const;

        // One of the sites with much room around them. Which one depends on the surface, so
        // that planets develop differently, but it is always the same for the same planet.
        std::optional<SurfaceBuilding> findCommandCenter( const Planet& planet, const PlanetMap& map,
                                                          const std::vector<BuildingInstance>& existingBuildings ) const;
        // The site for a building that takes the place of an older one: it covers all of it
        // and is otherwise free. A matching special site first, then as close to where the
        // building is as possible. The existing buildings must not include the older one.
        std::optional<SurfaceBuilding> findReplacementSite( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                                            const SurfaceBuilding&               older,
                                                            const std::vector<BuildingInstance>& existingBuildings ) const;
        // The best site for a building, starting from where it is: a matching special site,
        // then the nearest one that does not waste a special site, then any.
        std::optional<SurfaceBuilding> findSite( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                                 const std::vector<BuildingInstance>& existingBuildings ) const;
    };

} // namespace gm
