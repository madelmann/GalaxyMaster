// library includes
#include <algorithm>
#include <cstdlib>
#include <random>

// project includes
#include "world/SpecialSites.hpp"

namespace gm
{
    namespace
    {

        // How many sites a planet can have before those for its riches.
        struct SiteRange
        {
            int mLeast{ 0 };
            int mMost{ 0 };
        };

        // What counts as rich, compared with 1.0 and 15 on a homeworld.
        constexpr double kRichYield  = 1.25;
        constexpr int    kRichEnergy = 18;

        bool covers( const SpecialSite& site, int tileX, int tileY )
        {
            return std::abs( tileX - site.mTileX ) <= 1 && std::abs( tileY - site.mTileY ) <= 1;
        }

        SiteRange siteRange( int size )
        {
            constexpr int kMediumSize = 20;
            constexpr int kLargeSize  = 28;
            return size >= kLargeSize ? SiteRange{ 2, 7 } : size >= kMediumSize ? SiteRange{ 1, 4 } : SiteRange{ 0, 2 };
        }

        // On homeworlds. Elsewhere they say how likely each kind is.
        SiteCounts typicalCounts( PlanetType type )
        {
            switch( type )
            {
                case PlanetType::Thea: return { 2, 2, 1 };
                case PlanetType::Desert: return { 2, 0, 3 };
                case PlanetType::Vulcanic: return { 3, 2, 0 };
                case PlanetType::Ice: return { 1, 3, 1 };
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

    SiteCounts siteCounts( const Planet& planet, int size, std::uint32_t seed )
    {
        const SiteCounts typical = typicalCounts( planet.mType );
        if( planet.mIsHomeworld )
            return typical;

        // Without the standard distributions, because they differ between compilers.
        std::mt19937    rng( seed );
        const auto      roll  = [ &rng ]( int count ) { return static_cast<int>( rng() % static_cast<std::uint32_t>( count ) ); };
        const SiteRange range = siteRange( size );
        const int       total = range.mLeast + roll( range.mMost - range.mLeast + 1 );
        SiteCounts      counts;
        for( int i = 0; i < total; ++i )
        {
            const int kind = roll( typical.total() );
            if( kind < typical.mOreVeins )
                ++counts.mOreVeins;
            else if( kind < typical.mOreVeins + typical.mPowerSources )
                ++counts.mPowerSources;
            else
                ++counts.mCrystalFields;
        }
        // Only of a kind that the biome has at all, or the biomes would lose their character.
        if( typical.mOreVeins > 0 && planet.mIndustryRichness >= kRichYield )
            ++counts.mOreVeins;
        if( typical.mPowerSources > 0 && planet.mBaseEnergy >= kRichEnergy )
            ++counts.mPowerSources;
        if( typical.mCrystalFields > 0 && planet.mResearchRichness >= kRichYield )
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
