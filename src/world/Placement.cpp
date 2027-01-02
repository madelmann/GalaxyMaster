// library includes
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// project includes
#include "world/Placement.hpp"
#include "world/SpecialSites.hpp"

namespace gm
{
    namespace
    {

        constexpr int    kRoomDistance = 5;    // Tiles around the command centre that count as its room.
        constexpr double kRoomShare    = 0.85; // Of the most room on the planet that a site needs.

        std::uint32_t mixed( std::uint32_t value, std::uint32_t next )
        {
            value = ( value ^ next ) * 0x01000193U;
            return value ^ ( value >> 15U );
        }

        bool coversAll( const SurfaceBuilding& building, const SurfaceBuilding& other )
        {
            return std::ranges::all_of( other.mFootprint, [ & ]( const TileOffset& tile ) {
                return std::ranges::any_of( building.mFootprint, [ & ]( const TileOffset& offset ) {
                    return building.mTileX + offset.mX == other.mTileX + tile.mX && building.mTileY + offset.mY == other.mTileY + tile.mY;
                } );
            } );
        }

        // Usable tiles around this one.
        int roomAround( const Planet& planet, const PlanetMap& map, int tileX, int tileY )
        {
            int room = 0;
            for( int y = std::max( tileY - kRoomDistance, 0 ); y <= std::min( tileY + kRoomDistance, map.mSize - 1 ); ++y )
            {
                for( int x = std::max( tileX - kRoomDistance, 0 ); x <= std::min( tileX + kRoomDistance, map.mSize - 1 ); ++x )
                    room += map.at( x, y ).mPassable && planetMapTileIsWithinPlanet( planet, map, x, y ) ? 1 : 0;
            }
            return room;
        }

    } // namespace

    bool PlacementService::canPlaceCommandCenter( const Planet& planet, const PlanetMap& map,
                                                  const std::vector<BuildingInstance>& existingBuildings ) const
    {
        SurfaceBuilding candidate;
        candidate.mTileX = map.mSize / 2;
        candidate.mTileY = map.mSize / 2;
        return gm::findSurfaceBuildingPlacement( planet, map, candidate, existingBuildings );
    }

    bool PlacementService::canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                                    const std::vector<BuildingInstance>& existingBuildings ) const
    {
        return gm::canPlaceSurfaceBuilding( planet, map, building, existingBuildings );
    }

    std::optional<SurfaceBuilding> PlacementService::findCommandCenter( const Planet& planet, const PlanetMap& map,
                                                                        const std::vector<BuildingInstance>& existingBuildings ) const
    {
        struct Site
        {
            SurfaceBuilding mBuilding;
            int             mRoom{ 0 };
        };
        std::vector<Site> sites;
        std::uint32_t     seed = planet.mId;
        for( int y = 0; y < map.mSize; ++y )
        {
            for( int x = 0; x < map.mSize; ++x )
            {
                seed = mixed( seed, map.at( x, y ).mSurfaceTileIndex );
                Site site;
                site.mBuilding.mTileX = x;
                site.mBuilding.mTileY = y;
                if( !gm::canPlaceSurfaceBuilding( planet, map, site.mBuilding, existingBuildings ) )
                    continue;
                site.mRoom = roomAround( planet, map, x, y );
                sites.push_back( site );
            }
        }
        // It would only waste a special site.
        const auto isWasteful = [ &map ]( const Site& site ) {
            return std::any_of( map.mSites.begin(), map.mSites.end(), [ &site ]( const SpecialSite& special ) {
                return footprintsOverlap( site.mBuilding, siteArea( special ) );
            } );
        };
        if( !std::all_of( sites.begin(), sites.end(), isWasteful ) )
            std::erase_if( sites, isWasteful );
        int mostRoom = 0;
        for( const Site& site : sites )
            mostRoom = std::max( mostRoom, site.mRoom );
        std::erase_if( sites, [ mostRoom ]( const Site& site ) { return site.mRoom < kRoomShare * mostRoom; } );
        const auto rank = [ seed ]( const Site& site ) {
            return mixed( mixed( seed, static_cast<std::uint32_t>( site.mBuilding.mTileX ) ),
                          static_cast<std::uint32_t>( site.mBuilding.mTileY ) );
        };
        const auto chosen = std::min_element( sites.begin(), sites.end(),
                                              [ & ]( const Site& a, const Site& b ) { return rank( a ) < rank( b ); } );
        return chosen == sites.end() ? std::nullopt : std::optional( chosen->mBuilding );
    }

    std::optional<SurfaceBuilding> PlacementService::findReplacementSite( const Planet& planet, const PlanetMap& map,
                                                                          const SurfaceBuilding& building, const SurfaceBuilding& older,
                                                                          const std::vector<BuildingInstance>& existingBuildings ) const
    {
        // No footprint reaches farther than this from its pivot.
        constexpr int kReach = 3;
        // Lower is better.
        const auto rank = [ & ]( const SurfaceBuilding& candidate ) {
            const int x = candidate.mTileX - building.mTileX;
            const int y = candidate.mTileY - building.mTileY;
            return std::pair( !matchingSite( map, candidate, building.mMatchingSite ), x * x + y * y );
        };
        std::optional<SurfaceBuilding> best;
        for( int y = older.mTileY - kReach; y <= older.mTileY + kReach; ++y )
        {
            for( int x = older.mTileX - kReach; x <= older.mTileX + kReach; ++x )
            {
                SurfaceBuilding candidate = building;
                candidate.mTileX          = x;
                candidate.mTileY          = y;
                if( coversAll( candidate, older ) && gm::canPlaceSurfaceBuilding( planet, map, candidate, existingBuildings )
                    && ( !best || rank( candidate ) < rank( *best ) ) )
                    best = candidate;
            }
        }
        return best;
    }

    std::optional<SurfaceBuilding> PlacementService::findSite( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                                               const std::vector<BuildingInstance>& existingBuildings ) const
    {
        const auto distance = [ &building ]( const SurfaceBuilding& candidate ) {
            const int x = candidate.mTileX - building.mTileX;
            const int y = candidate.mTileY - building.mTileY;
            return x * x + y * y;
        };
        std::optional<SurfaceBuilding> best;
        std::vector<BuildingInstance>  taken = existingBuildings;
        for( const SpecialSite& site : map.mSites )
        {
            SurfaceBuilding candidate = building;
            candidate.mTileX          = site.mTileX;
            candidate.mTileY          = site.mTileY;
            const bool isOnSite       = isMovedOntoSite( planet, map, candidate, existingBuildings )
                                  || ( matchingSite( map, candidate, building.mMatchingSite )
                                       && gm::canPlaceSurfaceBuilding( planet, map, candidate, existingBuildings ) );
            if( isOnSite && ( !best || distance( candidate ) < distance( *best ) ) )
                best = candidate;
            taken.push_back( siteArea( site ) );
        }
        if( best )
            return best;
        SurfaceBuilding elsewhere = building;
        if( gm::findSurfaceBuildingPlacement( planet, map, elsewhere, taken ) )
            return elsewhere;
        elsewhere = building;
        return gm::findSurfaceBuildingPlacement( planet, map, elsewhere, existingBuildings ) ? std::optional( elsewhere ) : std::nullopt;
    }

} // namespace gm
