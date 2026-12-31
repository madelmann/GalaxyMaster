#pragma once

// library includes
#include <cstdint>
#include <optional>

// project includes
#include "world/PlanetMap.hpp"

// Marked places on a planet where a matching building yields more.
namespace gm
{

    inline constexpr double kSiteBonus = 0.5;

    // How many sites of each kind a planet should have.
    struct SiteCounts
    {
        int mOreVeins{ 0 };
        int mPowerSources{ 0 };
        int mCrystalFields{ 0 };

        int total() const
        {
            return mOreVeins + mPowerSources + mCrystalFields;
        }
    };

    // The free site of this kind around the tile on which the building could stand. Moves
    // the building there, as little as possible.
    bool isMovedOntoSite( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                          const std::vector<BuildingInstance>& existingBuildings );
    // The matching site that carries the whole building; none if it stands elsewhere.
    const SpecialSite* matchingSite( const PlanetMap& map, const SurfaceBuilding& building, std::optional<SiteKind> kind );
    // What the output of a building is multiplied with there.
    double siteFactor( const PlanetMap& map, const SurfaceBuilding& building, std::optional<SiteKind> kind );
    // The tiles of a site as a footprint, for example to keep other buildings away.
    BuildingInstance siteArea( const SpecialSite& site );
    // The same for all homeworlds of a biome, and equally many on each of them. Other planets
    // get a random number and mix, small ones maybe none, and more of what they are rich in.
    SiteCounts  siteCounts( const Planet& planet, int size, std::uint32_t seed );
    const char* siteName( SiteKind kind );

} // namespace gm
