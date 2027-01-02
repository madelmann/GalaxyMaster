// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <type_traits>

// project includes
#include "world/PlanetMap.hpp"
#include "world/SpecialSites.hpp"

namespace gm
{
    namespace
    {

        constexpr double kSurfaceHeight = 0.5;
        constexpr double kSurfaceTurn   = 0.70710678118654752; // Cosine of 45 degrees.

    } // namespace

    namespace
    {

        template <typename T>
        bool readLittleEndian( std::istream& input, T& value )
        {
            std::array<unsigned char, sizeof( T )> bytes{};
            if( !input.read( reinterpret_cast<char*>( bytes.data() ), static_cast<std::streamsize>( bytes.size() ) ) )
                return false;
            using U = std::make_unsigned_t<T>;
            U bits  = 0;
            for( std::size_t i = 0; i < bytes.size(); ++i )
                bits |= static_cast<U>( bytes[ i ] ) << ( i * 8 );
            value = static_cast<T>( bits );
            return true;
        }

    } // namespace

    bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                  const std::vector<BuildingInstance>& existingBuildings )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize || building.mFootprint.empty() )
            return false;

        const bool isOnSite = matchingSite( map, building, building.mMatchingSite ) != nullptr;
        for( const TileOffset& offset : building.mFootprint )
        {
            const int tileX = building.mTileX + offset.mX;
            const int tileY = building.mTileY + offset.mY;
            if( !planetMapTileIsWithinPlanet( planet, map, tileX, tileY ) || ( !isOnSite && !map.at( tileX, tileY ).mPassable ) )
            {
                return false;
            }
        }

        return std::none_of( existingBuildings.begin(), existingBuildings.end(),
                             [ &building ]( const BuildingInstance& placed ) { return footprintsOverlap( building, placed ); } );
    }

    bool findSurfaceBuildingPlacement( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                                       const std::vector<BuildingInstance>& existingBuildings )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize )
            return false;

        const int centerX = building.mTileX;
        const int centerY = building.mTileY;
        for( int ring = 0; ring < map.mSize; ++ring )
        {
            for( int y = centerY - ring; y <= centerY + ring; ++y )
            {
                for( int x = centerX - ring; x <= centerX + ring; ++x )
                {
                    if( std::abs( x - centerX ) != ring && std::abs( y - centerY ) != ring )
                        continue;
                    building.mTileX = x;
                    building.mTileY = y;
                    if( canPlaceSurfaceBuilding( planet, map, building, existingBuildings ) )
                        return true;
                }
            }
        }
        return false;
    }

    Vec2 galaxyToGrid( const Vec2& offset )
    {
        const double depth = offset.mY / kSurfaceHeight;
        return { ( offset.mX + depth ) * kSurfaceTurn, ( depth - offset.mX ) * kSurfaceTurn };
    }

    Vec2 gridToGalaxy( const Vec2& offset )
    {
        return { ( offset.mX - offset.mY ) * kSurfaceTurn, ( offset.mX + offset.mY ) * kSurfaceTurn * kSurfaceHeight };
    }

    bool footprintsOverlap( const SurfaceBuilding& a, const SurfaceBuilding& b )
    {
        for( const TileOffset& offsetA : a.mFootprint )
        {
            for( const TileOffset& offsetB : b.mFootprint )
            {
                if( a.mTileX + offsetA.mX == b.mTileX + offsetB.mX && a.mTileY + offsetA.mY == b.mTileY + offsetB.mY )
                    return true;
            }
        }
        return false;
    }

    bool loadPlanetMap( const std::filesystem::path& path, PlanetMap& map, std::string& error )
    {
        constexpr int kLegacyMapSize = 48;
        std::ifstream input( path, std::ios::binary );
        if( !input )
        {
            error = "Could not open planet map: " + path.string();
            return false;
        }

        std::array<PlanetMapTile, kLegacyMapSize * kLegacyMapSize> legacyTiles{};
        for( PlanetMapTile& tile : legacyTiles )
        {
            std::uint16_t                             legacyBaseImage = 0;
            std::uint8_t                              passable        = 0;
            std::array<char, sizeof( std::uint16_t )> reservedLegacyTileBytes{};
            std::array<char, 3>                       padding{};
            if( !readLittleEndian( input, tile.mEmpire ) || !readLittleEndian( input, legacyBaseImage )
                || !input.read( reservedLegacyTileBytes.data(), static_cast<std::streamsize>( reservedLegacyTileBytes.size() ) )
                || !readLittleEndian( input, passable ) || !input.read( padding.data(), static_cast<std::streamsize>( padding.size() ) )
                || !readLittleEndian( input, tile.mShipIndex ) || !readLittleEndian( input, tile.mTag ) )
            {
                error = "Planet map is truncated or has an unsupported record layout: " + path.string();
                return false;
            }
            tile.mSurfaceTileIndex = legacyBaseImage;
            tile.mPassable         = passable != 0;
        }

        if( input.peek() != std::char_traits<char>::eof() )
        {
            error = "Planet map has unexpected trailing data: " + path.string();
            return false;
        }

        PlanetMap loaded;
        loaded.mSize = kMaxPlanetMapSize;
        for( int y = 0; y < loaded.mSize; ++y )
        {
            const int sourceY = ( ( 2 * y + 1 ) * kLegacyMapSize ) / ( 2 * loaded.mSize );
            for( int x = 0; x < loaded.mSize; ++x )
            {
                const int sourceX = ( ( 2 * x + 1 ) * kLegacyMapSize ) / ( 2 * loaded.mSize );
                loaded.at( x, y ) = legacyTiles[ static_cast<std::size_t>( sourceY * kLegacyMapSize + sourceX ) ];
            }
        }
        map = loaded;
        error.clear();
        return true;
    }

    bool planetMapCoordinatesAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize || planet.mRadius <= 0.0 )
            return false;
        const double tileWorldSize = ( planet.mRadius * 2.0 ) / static_cast<double>( map.mSize );
        const Vec2   offset        = galaxyToGrid( position - planet.mPosition );
        const double localX        = offset.mX + planet.mRadius;
        const double localY        = offset.mY + planet.mRadius;
        tileX                      = static_cast<int>( std::floor( localX / tileWorldSize ) );
        tileY                      = static_cast<int>( std::floor( localY / tileWorldSize ) );
        return tileX >= 0 && tileY >= 0 && tileX < map.mSize && tileY < map.mSize;
    }

    int planetMapSizeForRadius( double radius )
    {
        if( radius <= 0.0 )
            return 1;
        const double scaledSize = kMaxPlanetMapSize * radius / kHomeworldRadius;
        return std::clamp( static_cast<int>( std::lround( scaledSize ) ), 1, kMaxPlanetMapSize );
    }

    bool planetMapTileAtWorldPosition( const Planet& planet, const PlanetMap& map, const Vec2& position, int& tileX, int& tileY )
    {
        return planetMapCoordinatesAtWorldPosition( planet, map, position, tileX, tileY )
               && planetMapTileIsWithinPlanet( planet, map, tileX, tileY );
    }

    Vec2 planetMapTileCenter( const Planet& planet, const PlanetMap& map, int tileX, int tileY )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize || tileX < 0 || tileY < 0 || tileX >= map.mSize || tileY >= map.mSize )
            return planet.mPosition;
        const double tileWorldSize = ( planet.mRadius * 2.0 ) / static_cast<double>( map.mSize );
        return planet.mPosition
               + gridToGalaxy( { ( static_cast<double>( tileX ) + 0.5 ) * tileWorldSize - planet.mRadius,
                                 ( static_cast<double>( tileY ) + 0.5 ) * tileWorldSize - planet.mRadius } );
    }

    bool planetMapTileIsWithinPlanet( const Planet& planet, const PlanetMap& map, int tileX, int tileY )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize || planet.mRadius <= 0.0 )
            return false;
        if( tileX < 0 || tileY < 0 || tileX >= map.mSize || tileY >= map.mSize )
            return false;

        const double tileWorldSize       = ( planet.mRadius * 2.0 ) / static_cast<double>( map.mSize );
        const double centerX             = ( static_cast<double>( tileX ) + 0.5 ) * tileWorldSize - planet.mRadius;
        const double centerY             = ( static_cast<double>( tileY ) + 0.5 ) * tileWorldSize - planet.mRadius;
        const double edgeInset           = tileWorldSize * 0.70710678118;
        const double allowedCenterRadius = map.mSize <= 2 ? planet.mRadius : planet.mRadius - edgeInset;
        return centerX * centerX + centerY * centerY <= allowedCenterRadius * allowedCenterRadius;
    }

    double surfaceDistance( const Vec2& a, const Vec2& b )
    {
        const Vec2 offset = galaxyToGrid( a - b );
        return std::hypot( offset.mX, offset.mY );
    }

} // namespace gm
