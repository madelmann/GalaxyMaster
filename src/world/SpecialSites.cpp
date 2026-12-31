// library includes
#include <algorithm>
#include <cstdlib>

// project includes
#include "world/SpecialSites.hpp"

namespace gm
{
    namespace
    {

        // From these sizes on, planets have more than the least number of sites.
        constexpr int kMediumSize = 20;
        constexpr int kLargeSize  = 28;

        // What counts as rich, compared with 1.0 and 15 on a homeworld.
        constexpr double kRichYield  = 1.25;
        constexpr int    kRichEnergy = 18;

        bool covers( const SpecialSite& site, int tileX, int tileY )
        {
            return std::abs( tileX - site.mTileX ) <= 1 && std::abs( tileY - site.mTileY ) <= 1;
        }

        SiteCounts typicalCounts( PlanetType type, int size )
        {
            const bool isLarge  = size >= kLargeSize;
            const bool isMedium = size >= kMediumSize;
            switch( type )
            {
                case PlanetType::Thea: return isLarge ? SiteCounts{ 2, 2, 1 } : isMedium ? SiteCounts{ 1, 1, 1 } : SiteCounts{ 1, 1, 0 };
                case PlanetType::Desert: return isLarge ? SiteCounts{ 2, 0, 3 } : isMedium ? SiteCounts{ 1, 0, 2 } : SiteCounts{ 0, 0, 2 };
                case PlanetType::Vulcanic:
                    return isLarge ? SiteCounts{ 3, 2, 0 } : isMedium ? SiteCounts{ 2, 1, 0 } : SiteCounts{ 1, 1, 0 };
                case PlanetType::Ice: return isLarge ? SiteCounts{ 1, 3, 1 } : isMedium ? SiteCounts{ 0, 2, 1 } : SiteCounts{ 0, 1, 1 };
            }
            return {};
        }

    } // namespace

    bool isMovedOntoSite( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                          const std::vector<BuildingInstance>& existingBuildings )
    {
        if( !building.mMatchingSite || matchingSite( map, building, building.mMatchingSite ) )
            return false;
        for( const SpecialSite& site : map.mSites )
        {
            if( site.mKind != *building.mMatchingSite || !covers( site, building.mTileX, building.mTileY ) )
                continue;
            std::optional<SurfaceBuilding> nearest;
            const auto                     distance = [ &building ]( const SurfaceBuilding& candidate ) {
                return std::abs( candidate.mTileX - building.mTileX ) + std::abs( candidate.mTileY - building.mTileY );
            };
            for( int y = site.mTileY - 1; y <= site.mTileY + 1; ++y )
            {
                for( int x = site.mTileX - 1; x <= site.mTileX + 1; ++x )
                {
                    SurfaceBuilding candidate = building;
                    candidate.mTileX          = x;
                    candidate.mTileY          = y;
                    if( matchingSite( map, candidate, site.mKind ) && canPlaceSurfaceBuilding( planet, map, candidate, existingBuildings )
                        && ( !nearest || distance( candidate ) < distance( *nearest ) ) )
                        nearest = candidate;
                }
            }
            if( !nearest )
                return false;
            building = *nearest;
            return true;
        }
        return false;
    }

    const SpecialSite* matchingSite( const PlanetMap& map, const SurfaceBuilding& building, std::optional<SiteKind> kind )
    {
        if( !kind )
            return nullptr;
        const auto it = std::find_if( map.mSites.begin(), map.mSites.end(), [ & ]( const SpecialSite& site ) {
            return site.mKind == *kind
                   && std::all_of( building.mFootprint.begin(), building.mFootprint.end(), [ & ]( const TileOffset& offset ) {
                          return covers( site, building.mTileX + offset.mX, building.mTileY + offset.mY );
                      } );
        } );
        return it == map.mSites.end() ? nullptr : &*it;
    }

    BuildingInstance siteArea( const SpecialSite& site )
    {
        // Its footprint is three by three tiles by default, just like a site.
        BuildingInstance area;
        area.mTileX = site.mTileX;
        area.mTileY = site.mTileY;
        return area;
    }

    SiteCounts siteCounts( const Planet& planet, int size )
    {
        SiteCounts counts = typicalCounts( planet.mType, size );
        // Only of a kind that the biome has at all, or the biomes would lose their character.
        if( counts.mOreVeins > 0 && planet.mIndustryRichness >= kRichYield )
            ++counts.mOreVeins;
        if( counts.mPowerSources > 0 && planet.mBaseEnergy >= kRichEnergy )
            ++counts.mPowerSources;
        if( counts.mCrystalFields > 0 && planet.mResearchRichness >= kRichYield )
            ++counts.mCrystalFields;
        return counts;
    }

    double siteFactor( const PlanetMap& map, const SurfaceBuilding& building, std::optional<SiteKind> kind )
    {
        return matchingSite( map, building, kind ) ? 1.0 + kSiteBonus : 1.0;
    }

    const char* siteName( SiteKind kind )
    {
        switch( kind )
        {
            case SiteKind::OreVein: return "ore vein";
            case SiteKind::PowerSource: return "power source";
            case SiteKind::CrystalField: return "crystal field";
        }
        return "unknown";
    }

} // namespace gm
