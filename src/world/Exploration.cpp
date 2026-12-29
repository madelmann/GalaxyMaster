// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "world/Exploration.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    ExploredMap createExploredMap( const Vec2& halfExtent )
    {
        ExploredMap map;
        map.mOrigin = { -halfExtent.mX, -halfExtent.mY };
        map.mWidth  = static_cast<int>( std::ceil( 2.0 * halfExtent.mX / map.mCellSize ) );
        map.mHeight = static_cast<int>( std::ceil( 2.0 * halfExtent.mY / map.mCellSize ) );
        map.mCells.assign( static_cast<std::size_t>( map.mWidth ) * static_cast<std::size_t>( map.mHeight ), 0 );
        return map;
    }

    void explore( Faction& faction, const std::vector<Planet>& planets, const Vec2& position, double range )
    {
        ExploredMap& map       = faction.mExplored;
        const Vec2   local     = position - map.mOrigin;
        const auto   cellIndex = [ & ]( double value, int size ) {
            return std::clamp( static_cast<int>( std::floor( value / map.mCellSize ) ), 0, size );
        };
        const int lastX = cellIndex( local.mX + range + map.mCellSize, map.mWidth );
        const int lastY = cellIndex( local.mY + range + map.mCellSize, map.mHeight );
        for( int y = cellIndex( local.mY - range, map.mHeight ); y < lastY; ++y )
        {
            for( int x = cellIndex( local.mX - range, map.mWidth ); x < lastX; ++x )
            {
                if( std::hypot( ( x + 0.5 ) * map.mCellSize - local.mX, ( y + 0.5 ) * map.mCellSize - local.mY ) <= range )
                    map.mCells[ static_cast<std::size_t>( y ) * static_cast<std::size_t>( map.mWidth ) + static_cast<std::size_t>( x ) ] = 1;
            }
        }

        for( const Planet& planet : planets )
        {
            const double distance = std::hypot( planet.mPosition.mX - position.mX, planet.mPosition.mY - position.mY );
            // By then the fog has lifted from the first part of it.
            if( distance <= range + planet.mRadius - map.mCellSize && !hasDiscovered( faction, planet.mId ) )
                faction.mDiscoveredPlanetIds.push_back( planet.mId );
        }
    }

    bool hasDiscovered( const Faction& faction, std::uint32_t planetId )
    {
        const std::vector<std::uint32_t>& discovered = faction.mDiscoveredPlanetIds;
        return std::find( discovered.begin(), discovered.end(), planetId ) != discovered.end();
    }

    bool isExplored( const ExploredMap& map, int cellX, int cellY )
    {
        return cellX >= 0 && cellX < map.mWidth && cellY >= 0 && cellY < map.mHeight
               && map.mCells[ static_cast<std::size_t>( cellY ) * static_cast<std::size_t>( map.mWidth ) + static_cast<std::size_t>( cellX ) ]
                  != 0;
    }

    std::optional<Vec2> nearestUnexplored( const ExploredMap& map, const Vec2& position )
    {
        std::optional<Vec2> nearest;
        double              nearestDistance = 0.0;
        for( int y = 0; y < map.mHeight; ++y )
        {
            for( int x = 0; x < map.mWidth; ++x )
            {
                if( isExplored( map, x, y ) )
                    continue;
                const Vec2   cell     = map.mOrigin + Vec2{ x + 0.5, y + 0.5 } * map.mCellSize;
                const double distance = std::hypot( cell.mX - position.mX, cell.mY - position.mY );
                if( !nearest || distance < nearestDistance )
                {
                    nearest         = cell;
                    nearestDistance = distance;
                }
            }
        }
        return nearest;
    }

    double planetSight( const Faction& faction, const Planet& planet )
    {
        const double factor = hasTechnology( faction, Technology::EnhancedRadar ) ? kRadarFactor : 1.0;
        return planet.mRadius + kPlanetSightMargin * factor;
    }

} // namespace gm
