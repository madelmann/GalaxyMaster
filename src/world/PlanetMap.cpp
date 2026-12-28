// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <type_traits>

// project includes
#include "world/PlanetMap.hpp"

namespace gm
{
    namespace
    {

        enum class TerrainKind : std::uint8_t
        {
            Water,
            Sand,
            Grass
        };

        constexpr std::array<std::array<int, 2>, 8> kNeighborOffsets{
            { { { 0, -1 } }, { { 1, -1 } }, { { 1, 0 } }, { { 1, 1 } }, { { 0, 1 } }, { { -1, 1 } }, { { -1, 0 } }, { { -1, -1 } } }
        };

        constexpr std::uint16_t kWaterSandTransitionBase = 42;
        constexpr std::uint16_t kGrassSandTransitionBase = kWaterSandTransitionBase + 47;

        // Drops diagonal neighbours whose corner an adjacent side already covers. One
        // that touches only the corner keeps its own transition tile.
        std::uint8_t canonicalTransitionMask( std::uint8_t mask )
        {
            for( unsigned int diagonal = 1; diagonal < 8; diagonal += 2 )
            {
                const unsigned int sides = ( 1U << ( diagonal - 1 ) ) | ( 1U << ( ( diagonal + 1 ) % 8 ) );
                if( ( mask & sides ) != 0 )
                    mask &= static_cast<std::uint8_t>( ~( 1U << diagonal ) );
            }
            return mask;
        }

        std::uint32_t hashCell( std::uint32_t seed, int x, int y )
        {
            std::uint32_t value = seed ^ ( static_cast<std::uint32_t>( x ) * 0x9E3779B9U )
                                  ^ ( static_cast<std::uint32_t>( y ) * 0x85EBCA6BU );
            value ^= value >> 16;
            value *= 0x7FEB352DU;
            value ^= value >> 15;
            value *= 0x846CA68BU;
            value ^= value >> 16;
            return value;
        }

        double hashUnit( std::uint32_t seed, int x, int y )
        {
            return static_cast<double>( hashCell( seed, x, y ) ) / static_cast<double>( std::numeric_limits<std::uint32_t>::max() );
        }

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

        double smoothStep( double value )
        {
            return value * value * ( 3.0 - 2.0 * value );
        }

        std::uint8_t terrainNeighborMask( const std::array<TerrainKind, kMaxPlanetMapSize * kMaxPlanetMapSize>& terrain, int size, int x,
                                          int y, TerrainKind neighborKind )
        {
            std::uint8_t mask = 0;
            for( std::size_t direction = 0; direction < kNeighborOffsets.size(); ++direction )
            {
                const int nx = x + kNeighborOffsets[ direction ][ 0 ];
                const int ny = y + kNeighborOffsets[ direction ][ 1 ];
                if( nx >= 0 && ny >= 0 && nx < size && ny < size
                    && terrain[ static_cast<std::size_t>( ny * kMaxPlanetMapSize + nx ) ] == neighborKind )
                {
                    mask |= static_cast<std::uint8_t>( 1U << direction );
                }
            }
            return mask;
        }

        int transitionAtlasSlot( std::uint8_t mask )
        {
            const std::uint8_t canonical = canonicalTransitionMask( mask );
            int                slot      = 0;
            for( int candidate = 0; candidate < canonical; ++candidate )
            {
                if( canonicalTransitionMask( static_cast<std::uint8_t>( candidate ) ) == candidate )
                    ++slot;
            }
            return slot;
        }

        double valueNoise( std::uint32_t seed, double x, double y )
        {
            const int    left        = static_cast<int>( std::floor( x ) );
            const int    top         = static_cast<int>( std::floor( y ) );
            const double blendX      = smoothStep( x - left );
            const double blendY      = smoothStep( y - top );
            const double topLeft     = hashUnit( seed, left, top );
            const double topRight    = hashUnit( seed, left + 1, top );
            const double bottomLeft  = hashUnit( seed, left, top + 1 );
            const double bottomRight = hashUnit( seed, left + 1, top + 1 );
            const double upper       = topLeft + ( topRight - topLeft ) * blendX;
            const double lower       = bottomLeft + ( bottomRight - bottomLeft ) * blendX;
            return upper + ( lower - upper ) * blendY;
        }

    } // namespace

    bool canPlaceSurfaceBuilding( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building,
                                  const std::vector<BuildingInstance>& existingBuildings )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize || building.mFootprint.empty() )
            return false;

        for( const TileOffset& offset : building.mFootprint )
        {
            const int tileX = building.mTileX + offset.mX;
            const int tileY = building.mTileY + offset.mY;
            if( !planetMapTileIsWithinPlanet( planet, map, tileX, tileY ) || !map.at( tileX, tileY ).mPassable )
            {
                return false;
            }
        }

        for( const BuildingInstance& placed : existingBuildings )
        {
            for( const TileOffset& candidateOffset : building.mFootprint )
            {
                const int candidateX = building.mTileX + candidateOffset.mX;
                const int candidateY = building.mTileY + candidateOffset.mY;
                for( const TileOffset& placedOffset : placed.mFootprint )
                {
                    if( candidateX == placed.mTileX + placedOffset.mX && candidateY == placed.mTileY + placedOffset.mY )
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    bool findSurfaceBuildingPlacement( const Planet& planet, const PlanetMap& map, SurfaceBuilding& building,
                                       const std::vector<BuildingInstance>& existingBuildings )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize )
            return false;

        const int centerX = map.mSize / 2;
        const int centerY = map.mSize / 2;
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

    bool generatePlanetMap( PlanetMap& map, PlanetType type, std::uint32_t seed, int size )
    {
        if( size < 1 || size > kMaxPlanetMapSize )
            return false;
        map       = PlanetMap{};
        map.mSize = size;

        std::array<TerrainKind, kMaxPlanetMapSize * kMaxPlanetMapSize> terrainKinds{};
        for( int y = 0; y < size; ++y )
        {
            for( int x = 0; x < size; ++x )
            {
                // Low-frequency noise creates continent and island shapes; a smaller
                // detail octave breaks up the coast without making each tile unrelated.
                const double broadNoise  = valueNoise( seed, x * 0.105, y * 0.105 );
                const double detailNoise = valueNoise( seed ^ 0xA511E9B3U, x * 0.27, y * 0.27 );
                const double elevation   = broadNoise * 0.82 + detailNoise * 0.18;
                TerrainKind  kind        = TerrainKind::Sand;
                switch( type )
                {
                    case PlanetType::Thea:
                        kind = elevation < 0.39 ? TerrainKind::Water : elevation < 0.49 ? TerrainKind::Sand : TerrainKind::Grass;
                        break;
                    case PlanetType::Desert:
                        // This legacy set has one clean sand fill; its other sand
                        // variants contain water and are reserved for coastlines.
                        kind = TerrainKind::Sand;
                        break;
                    case PlanetType::Vulcanic: kind = elevation < 0.34 ? TerrainKind::Water : TerrainKind::Sand; break;
                    case PlanetType::Ice: kind = elevation < 0.42 ? TerrainKind::Water : TerrainKind::Sand; break;
                }
                terrainKinds[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ] = kind;
            }
        }

        // Keep distinct water/sand and sand/grass transition cells. A two-cell beach
        // buffer prevents one tile from needing a three-terrain composite.
        auto resolvedTerrain = terrainKinds;
        if( type == PlanetType::Thea )
        {
            std::array<bool, kMaxPlanetMapSize * kMaxPlanetMapSize> waterFront{};
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    const std::size_t index = static_cast<std::size_t>( y * kMaxPlanetMapSize + x );
                    if( terrainKinds[ index ] != TerrainKind::Water
                        && terrainNeighborMask( terrainKinds, size, x, y, TerrainKind::Water ) != 0 )
                    {
                        waterFront[ index ]      = true;
                        resolvedTerrain[ index ] = TerrainKind::Sand;
                    }
                }
            }
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    const std::size_t index = static_cast<std::size_t>( y * kMaxPlanetMapSize + x );
                    if( terrainKinds[ index ] != TerrainKind::Grass )
                        continue;
                    for( const auto& offset : kNeighborOffsets )
                    {
                        const int nx = x + offset[ 0 ];
                        const int ny = y + offset[ 1 ];
                        if( nx >= 0 && ny >= 0 && nx < size && ny < size
                            && waterFront[ static_cast<std::size_t>( ny * kMaxPlanetMapSize + nx ) ] )
                        {
                            resolvedTerrain[ index ] = TerrainKind::Sand;
                            break;
                        }
                    }
                }
            }
        }

        for( int y = 0; y < size; ++y )
        {
            for( int x = 0; x < size; ++x )
            {
                const TerrainKind kind = resolvedTerrain[ static_cast<std::size_t>( y * kMaxPlanetMapSize + x ) ];
                PlanetMapTile&    tile = map.at( x, y );
                if( kind == TerrainKind::Water )
                {
                    tile.mSurfaceTileIndex = 26;
                    tile.mPassable         = false;
                    continue;
                }

                if( type == PlanetType::Desert )
                {
                    tile.mSurfaceTileIndex = 27;
                    continue;
                }

                const std::uint8_t waterMask = terrainNeighborMask( resolvedTerrain, size, x, y, TerrainKind::Water );
                if( type != PlanetType::Thea )
                {
                    tile.mSurfaceTileIndex = 27;
                    if( waterMask != 0 )
                    {
                        tile.mSurfaceTileIndex = static_cast<std::uint16_t>( kWaterSandTransitionBase + transitionAtlasSlot( waterMask ) );
                    }
                    continue;
                }
                if( kind == TerrainKind::Grass )
                {
                    tile.mSurfaceTileIndex = 17;
                }
                else
                {
                    tile.mSurfaceTileIndex = 27;
                    if( waterMask != 0 )
                    {
                        tile.mSurfaceTileIndex = static_cast<std::uint16_t>( kWaterSandTransitionBase + transitionAtlasSlot( waterMask ) );
                    }
                    else
                    {
                        const std::uint8_t grassMask = terrainNeighborMask( resolvedTerrain, size, x, y, TerrainKind::Grass );
                        if( grassMask != 0 )
                        {
                            tile.mSurfaceTileIndex = static_cast<std::uint16_t>( kGrassSandTransitionBase
                                                                                 + transitionAtlasSlot( grassMask ) );
                        }
                    }
                }
            }
        }
        return true;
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
        const double localX        = position.mX - ( planet.mPosition.mX - planet.mRadius );
        const double localY        = position.mY - ( planet.mPosition.mY - planet.mRadius );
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
        return { planet.mPosition.mX + ( static_cast<double>( tileX ) + 0.5 ) * tileWorldSize - planet.mRadius,
                 planet.mPosition.mY + ( static_cast<double>( tileY ) + 0.5 ) * tileWorldSize - planet.mRadius };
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

} // namespace gm
