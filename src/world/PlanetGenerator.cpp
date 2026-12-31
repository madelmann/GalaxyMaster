// library includes
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <optional>
#include <vector>

// project includes
#include "world/PlanetGenerator.hpp"

namespace gm
{
    namespace
    {

        // Every biome has these four. Liquid and cover only touch open ground, never each other.
        enum class TerrainKind : std::uint8_t
        {
            Liquid,   // Water, quicksand, lava or frozen water.
            Ground,   // Beach, dunes, basalt or bare ice.
            Cover,    // Grass, scrub, ash or snow.
            Mountain, // On what most of the planet consists of.
        };

        using TerrainGrid = std::array<TerrainKind, kMaxPlanetMapSize * kMaxPlanetMapSize>;

        // How a biome changes the forms that all of them share.
        struct BiomeTraits
        {
            double mLiquidFactor{ 1.0 };
            double mMountainGrowth{ 0.0 }; // Widens mountains, or narrows them if negative.
        };

        // What a form asks for at one point of the surface.
        struct FormSample
        {
            double mHeight{ 0.0 };    // The lowest points are filled with liquid.
            double mMountain{ -1.0 }; // Mountains rise where this is positive.
        };

        // A point of the surface in units of the planet's radius, turned by a random angle.
        struct FormPoint
        {
            double mAlong{ 0.0 };
            double mAcross{ 0.0 };
            double mBend{ 0.0 };  // Curves what would otherwise be straight lines.
            double mNoise{ 0.0 }; // From -1 to 1.
        };

        constexpr std::array<std::array<int, 2>, 8> kNeighborOffsets{
            { { { 0, -1 } }, { { 1, -1 } }, { { 1, 0 } }, { { 1, 1 } }, { { 0, 1 } }, { { -1, 1 } }, { { -1, 0 } }, { { -1, -1 } } }
        };

        // Tiles in the atlas of each biome, see tools/generate_planet_surface_atlas.py.
        constexpr std::uint16_t kCoverTile              = 17;
        constexpr std::uint16_t kLiquidTile             = 26;
        constexpr std::uint16_t kGroundTile             = 27;
        constexpr std::uint16_t kLiquidTransitionBase   = 42;
        constexpr std::uint16_t kCoverTransitionBase    = kLiquidTransitionBase + 47;
        constexpr std::uint16_t kMountainTileBase       = kCoverTransitionBase + 47;
        constexpr int           kMinimumLiquidNeighbors = 3; // Fewer make a puddle that is dropped.

        double hashUnit( std::uint32_t seed, int x, int y );
        double smoothStep( double value );
        int    transitionAtlasSlot( std::uint8_t mask );
        double valueNoise( std::uint32_t seed, double x, double y );

        BiomeTraits biomeTraits( PlanetType type )
        {
            switch( type )
            {
                case PlanetType::Thea: return { 1.0, 0.0 };
                case PlanetType::Desert: return { 0.5, 0.01 };
                case PlanetType::Vulcanic: return { 0.8, 0.03 };
                case PlanetType::Ice: return { 1.15, -0.03 };
            }
            return {};
        }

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

        // The place for another site, as far from the others as possible. All of its nine
        // tiles have to be usable and to fulfil the condition.
        template <typename Condition>
        std::optional<SpecialSite> findSpecialSite( SiteKind kind, const std::vector<SpecialSite>& others, std::uint32_t seed, int size,
                                                    const Condition& isSuitable )
        {
            constexpr int kMinimumDistance = 4; // Between the middle tiles, so that they do not touch.
            PlanetMap     bounds;
            Planet        unit;
            bounds.mSize = size;
            unit.mRadius = 1.0;
            std::optional<SpecialSite> best;
            double                     bestScore = 0.0;
            for( int y = 1; y + 1 < size; ++y )
            {
                for( int x = 1; x + 1 < size; ++x )
                {
                    bool fits = true;
                    for( int dy = -1; dy <= 1 && fits; ++dy )
                    {
                        for( int dx = -1; dx <= 1 && fits; ++dx )
                            fits = planetMapTileIsWithinPlanet( unit, bounds, x + dx, y + dy ) && isSuitable( x + dx, y + dy );
                    }
                    int distance = size / 2;
                    for( const SpecialSite& other : others )
                        distance = std::min( distance, std::max( std::abs( x - other.mTileX ), std::abs( y - other.mTileY ) ) );
                    if( !fits || distance < kMinimumDistance )
                        continue;
                    // Chance decides between places that are about equally good.
                    const double score = distance
                                         + 4.0 * hashUnit( seed ^ ( 0x9E3779B9U * ( static_cast<std::uint32_t>( kind ) + 1U ) ), x, y );
                    if( !best || score > bestScore )
                    {
                        best      = SpecialSite{ kind, x, y };
                        bestScore = score;
                    }
                }
            }
            return best;
        }

        // On Thea; see liquidShare.
        double formLiquidShare( PlanetForm form )
        {
            switch( form )
            {
                case PlanetForm::Continent: return 0.28;
                case PlanetForm::Strait: return 0.24;
                case PlanetForm::Islands: return 0.36;
                case PlanetForm::InlandSea: return 0.25;
                case PlanetForm::Coast: return 0.30;
                case PlanetForm::Rivers: return 0.20;
                case PlanetForm::Ridges: return 0.10;
                case PlanetForm::Crater: return 0.08;
                case PlanetForm::Volcano: return 0.16;
            }
            return 0.0;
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

        std::size_t cellIndex( int x, int y )
        {
            return static_cast<std::size_t>( y * kMaxPlanetMapSize + x );
        }

        // Whether most of the planet is cover instead of open ground.
        bool isMostlyCover( PlanetType type )
        {
            return type == PlanetType::Thea || type == PlanetType::Ice;
        }

        // The share of the usable surface that the liquid fills. More would leave too little land.
        double liquidShare( PlanetType type, PlanetForm form )
        {
            constexpr double kMaximum = 0.36;
            return std::min( biomeTraits( type ).mLiquidFactor * formLiquidShare( form ), kMaximum );
        }

        // Whether a cell within this distance, diagonals included, is of this kind.
        bool isNear( const TerrainGrid& terrain, int size, int x, int y, int distance, TerrainKind kind )
        {
            for( int ny = std::max( y - distance, 0 ); ny <= std::min( y + distance, size - 1 ); ++ny )
            {
                for( int nx = std::max( x - distance, 0 ); nx <= std::min( x + distance, size - 1 ); ++nx )
                {
                    if( terrain[ cellIndex( nx, ny ) ] == kind )
                        return true;
                }
            }
            return false;
        }

        // Bit by bit, whether the neighbours are of this kind.
        std::uint8_t neighborMask( const TerrainGrid& terrain, int size, int x, int y, TerrainKind kind )
        {
            std::uint8_t mask = 0;
            for( std::size_t direction = 0; direction < kNeighborOffsets.size(); ++direction )
            {
                const int nx = x + kNeighborOffsets[ direction ][ 0 ];
                const int ny = y + kNeighborOffsets[ direction ][ 1 ];
                if( nx >= 0 && ny >= 0 && nx < size && ny < size && terrain[ cellIndex( nx, ny ) ] == kind )
                    mask |= static_cast<std::uint8_t>( 1U << direction );
            }
            return mask;
        }

        // Raises a mountain range at this offset, which ends before the rim.
        double range( const FormPoint& point, double offset, double halfWidth, double halfLength )
        {
            return halfWidth - std::abs( point.mAlong - offset - point.mBend ) + 0.10 * point.mNoise
                   - 0.35 * std::max( std::abs( point.mAcross ) - halfLength, 0.0 );
        }

        FormSample sampleForm( PlanetForm form, const FormPoint& point )
        {
            const double a     = point.mAlong;
            const double b     = point.mAcross;
            const double noise = point.mNoise;
            switch( form )
            {
                case PlanetForm::Continent: return { 0.5 * noise - 1.5 * std::hypot( a - 0.15, b ), range( point, -0.10, 0.13, 0.35 ) };
                case PlanetForm::Strait:
                    return { 0.4 * noise + 1.6 * std::abs( a - 0.35 - point.mBend ),
                             std::max( range( point, -0.40, 0.14, 0.40 ), range( point, 0.82, 0.08, 0.30 ) ) };
                case PlanetForm::Islands: {
                    struct Island
                    {
                        double mAlong;
                        double mAcross;
                        double mRadius;
                    };
                    static constexpr std::array<Island, 4> islands{
                        { { 0.52, 0.10, 0.46 }, { -0.42, 0.55, 0.38 }, { -0.40, -0.52, 0.40 }, { 0.30, -0.78, 0.22 } }
                    };
                    double land = -2.0;
                    for( const Island& island : islands )
                        land = std::max( land, island.mRadius - std::hypot( a - island.mAlong, b - island.mAcross ) );
                    return { 0.25 * noise + 3.0 * land, 0.19 - std::hypot( a - 0.55, b - 0.10 ) + 0.07 * noise };
                }
                case PlanetForm::InlandSea:
                    return { 0.35 * noise + 1.6 * std::hypot( a - 0.42, 0.75 * b ),
                             0.08 - std::abs( std::hypot( a - 0.42, 0.8 * b ) - 0.85 ) + 0.09 * noise };
                case PlanetForm::Ridges:
                    // A lake in the valley between two ranges.
                    return { 0.10 * noise + std::hypot( a - 0.02 - point.mBend, 0.45 * ( b - 0.45 ) ),
                             std::max( range( point, -0.46, 0.13, 0.50 ), range( point, 0.50, 0.11, 0.50 ) ) };
                case PlanetForm::Crater: {
                    // A lake in the middle. The wall has two gaps, so that the inside can be reached.
                    const double distance = std::hypot( a - 0.30, b );
                    const double wall     = 0.10 - std::abs( distance - 0.52 ) + 0.04 * noise;
                    return { distance + 0.05 * noise, std::max( std::abs( b ) < 0.13 ? -1.0 : wall, range( point, -0.68, 0.10, 0.35 ) ) };
                }
                case PlanetForm::Volcano: {
                    // Three streams flow from the foot of the volcano.
                    const double distance = std::hypot( a - 0.35, b );
                    double       height   = 9.0;
                    for( const double angle : { -1.2, 0.0, 1.2 } )
                    {
                        const double along  = ( a - 0.35 ) * std::cos( angle ) + b * std::sin( angle );
                        const double across = b * std::cos( angle ) - ( a - 0.35 ) * std::sin( angle );
                        if( along > 0.0 )
                            height = std::min( height, std::abs( across + 0.07 * std::sin( 7.0 * along + angle ) )
                                                       + ( distance < 0.38 ? 9.0 : 0.0 ) );
                    }
                    return { height + 0.03 * noise, 0.27 - distance + 0.09 * noise };
                }
                case PlanetForm::Coast: return { 0.4 * noise - 1.2 * a, 0.17 - std::hypot( a + 0.50, 0.7 * b ) + 0.07 * noise };
                case PlanetForm::Rivers: {
                    const double first  = std::abs( a - 0.40 - point.mBend );
                    const double second = std::abs( 0.8 * b + 0.6 * a + 0.52 - 0.5 * point.mBend );
                    return { std::min( first, second ) + 0.05 * noise, 0.21 - std::hypot( a + 0.10, b - 0.55 ) + 0.07 * noise };
                }
            }
            return {};
        }

        TerrainGrid shapeTerrain( PlanetType type, PlanetForm form, std::uint32_t seed, int size, const SiteCounts& counts,
                                  std::vector<SpecialSite>& sites )
        {
            constexpr double  kFullTurn = 6.28318530718;
            const double      angle     = kFullTurn * hashUnit( seed, 1, -1 );
            const double      phase     = kFullTurn * hashUnit( seed, 2, -1 );
            const TerrainKind dominant  = isMostlyCover( type ) ? TerrainKind::Cover : TerrainKind::Ground;

            std::array<FormSample, kMaxPlanetMapSize * kMaxPlanetMapSize> samples{};
            std::vector<double>                                           heights; // Of the usable cells.
            PlanetMap                                                     bounds;
            Planet                                                        unit;
            bounds.mSize = size;
            unit.mRadius = 1.0;
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    const double u = ( x + 0.5 ) / size * 2.0 - 1.0;
                    const double v = ( y + 0.5 ) / size * 2.0 - 1.0;
                    FormPoint    point;
                    point.mAlong  = u * std::cos( angle ) + v * std::sin( angle );
                    point.mAcross = v * std::cos( angle ) - u * std::sin( angle );
                    point.mBend   = 0.18 * std::sin( 3.0 * point.mAcross + phase );
                    point.mNoise = 1.4 * valueNoise( seed, x * 0.15, y * 0.15 ) + 0.6 * valueNoise( seed ^ 0xA511E9B3U, x * 0.35, y * 0.35 )
                                   - 1.0;
                    samples[ cellIndex( x, y ) ] = sampleForm( form, point );
                    if( planetMapTileIsWithinPlanet( unit, bounds, x, y ) )
                        heights.push_back( samples[ cellIndex( x, y ) ].mHeight );
                }
            }

            // The share decides about the level of the liquid, whatever the noise does.
            std::sort( heights.begin(), heights.end() );
            const std::size_t filled = static_cast<std::size_t>( liquidShare( type, form ) * static_cast<double>( heights.size() ) );
            const double      level  = filled > 0 ? heights[ filled ] : std::numeric_limits<double>::lowest();
            TerrainGrid       wet{};
            wet.fill( TerrainKind::Ground );
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    if( samples[ cellIndex( x, y ) ].mHeight < level )
                        wet[ cellIndex( x, y ) ] = TerrainKind::Liquid;
                }
            }
            TerrainGrid terrain = wet;
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    const std::uint8_t mask = neighborMask( wet, size, x, y, TerrainKind::Liquid );
                    if( wet[ cellIndex( x, y ) ] == TerrainKind::Liquid && std::popcount( mask ) < kMinimumLiquidNeighbors )
                        terrain[ cellIndex( x, y ) ] = TerrainKind::Ground;
                }
            }

            const auto addSites = [ & ]( SiteKind kind, int count, const auto& isNatural, const auto& canChange, TerrainKind changed ) {
                for( int i = 0; i < count; ++i )
                {
                    std::optional<SpecialSite> site = findSpecialSite( kind, sites, seed, size, isNatural );
                    if( !site )
                    {
                        // The form has none left of what the site needs, so it gets a small one.
                        site = findSpecialSite( kind, sites, seed, size, canChange );
                        if( !site )
                            return;
                        for( int y = site->mTileY - 1; y <= site->mTileY + 1; ++y )
                        {
                            for( int x = site->mTileX - 1; x <= site->mTileX + 1; ++x )
                                terrain[ cellIndex( x, y ) ] = changed;
                        }
                    }
                    sites.push_back( *site );
                }
            };
            const auto is = [ &terrain ]( TerrainKind kind ) {
                return [ &terrain, kind ]( int x, int y ) { return terrain[ cellIndex( x, y ) ] == kind; };
            };
            addSites( SiteKind::PowerSource, counts.mPowerSources, is( TerrainKind::Liquid ), is( TerrainKind::Ground ),
                      TerrainKind::Liquid );
            wet = terrain;

            // All neighbours of a mountain have to be of the dominant kind. Cover keeps two
            // cells away from the liquid, so mountains keep three there.
            const int shore = dominant == TerrainKind::Cover ? 3 : 1;
            // Small planets have no room for wider mountains.
            constexpr int kSmallSize = 14;
            const double  growth     = biomeTraits( type ).mMountainGrowth * std::max( size - kSmallSize, 0 )
                                  / ( kMaxPlanetMapSize - kSmallSize );
            const auto isMountain = [ & ]( int x, int y ) {
                return x >= 0 && y >= 0 && x < size && y < size && samples[ cellIndex( x, y ) ].mMountain + growth > 0.0
                       && !isNear( wet, size, x, y, shore, TerrainKind::Liquid );
            };
            for( int y = 0; y + 1 < size; ++y )
            {
                for( int x = 0; x + 1 < size; ++x )
                {
                    // Only in blocks, because single rows of rock look like walls.
                    if( !isMountain( x, y ) || !isMountain( x + 1, y ) || !isMountain( x, y + 1 ) || !isMountain( x + 1, y + 1 ) )
                        continue;
                    for( const auto& [ dx, dy ] : { std::array{ 0, 0 }, std::array{ 1, 0 }, std::array{ 0, 1 }, std::array{ 1, 1 } } )
                        terrain[ cellIndex( x + dx, y + dy ) ] = TerrainKind::Mountain;
                }
            }

            addSites(
            SiteKind::OreVein, counts.mOreVeins, is( TerrainKind::Mountain ),
            [ & ]( int x, int y ) {
                return terrain[ cellIndex( x, y ) ] != TerrainKind::Liquid && !isNear( wet, size, x, y, shore, TerrainKind::Liquid );
            },
            TerrainKind::Mountain );

            const TerrainGrid bare = terrain;
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    if( bare[ cellIndex( x, y ) ] != TerrainKind::Ground || isNear( bare, size, x, y, 2, TerrainKind::Liquid ) )
                        continue;
                    const double patchNoise = 0.65 * valueNoise( seed ^ 0x5BD1E995U, x * 0.17, y * 0.17 )
                                              + 0.35 * valueNoise( seed ^ 0x2545F491U, x * 0.41, y * 0.41 );
                    const bool isPatch = patchNoise > 0.60 && !isNear( bare, size, x, y, 1, TerrainKind::Mountain );
                    if( dominant == TerrainKind::Cover || isPatch )
                        terrain[ cellIndex( x, y ) ] = TerrainKind::Cover;
                }
            }
            const auto isLand = [ &terrain ]( int x, int y ) {
                const TerrainKind kind = terrain[ cellIndex( x, y ) ];
                return kind == TerrainKind::Ground || kind == TerrainKind::Cover;
            };
            addSites( SiteKind::CrystalField, counts.mCrystalFields, isLand, []( int, int ) { return false; }, TerrainKind::Ground );
            return terrain;
        }

        double smoothStep( double value )
        {
            return value * value * ( 3.0 - 2.0 * value );
        }

        std::uint16_t surfaceTile( const TerrainGrid& terrain, int size, int x, int y )
        {
            const auto transition = [ & ]( std::uint16_t base, std::uint8_t mask ) {
                return static_cast<std::uint16_t>( base + transitionAtlasSlot( mask ) );
            };
            switch( terrain[ cellIndex( x, y ) ] )
            {
                case TerrainKind::Liquid: return kLiquidTile;
                case TerrainKind::Cover: return kCoverTile;
                case TerrainKind::Mountain:
                    // Its foot is part of its own tiles. Only one of the two kinds is around it.
                    return transition( kMountainTileBase,
                                       static_cast<std::uint8_t>( neighborMask( terrain, size, x, y, TerrainKind::Ground )
                                                                  | neighborMask( terrain, size, x, y, TerrainKind::Cover ) ) );
                case TerrainKind::Ground: break;
            }
            if( const std::uint8_t liquid = neighborMask( terrain, size, x, y, TerrainKind::Liquid ); liquid != 0 )
                return transition( kLiquidTransitionBase, liquid );
            if( const std::uint8_t cover = neighborMask( terrain, size, x, y, TerrainKind::Cover ); cover != 0 )
                return transition( kCoverTransitionBase, cover );
            return kGroundTile;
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

    bool generatePlanetMap( PlanetMap& map, PlanetType type, std::uint32_t seed, int size, const SiteCounts& sites )
    {
        return generatePlanetMap( map, type, static_cast<PlanetForm>( hashCell( seed, 0, -1 ) % kPlanetFormCount ), seed, size, sites );
    }

    bool generatePlanetMap( PlanetMap& map, PlanetType type, PlanetForm form, std::uint32_t seed, int size, const SiteCounts& sites )
    {
        if( size < 1 || size > kMaxPlanetMapSize )
            return false;
        map                       = PlanetMap{};
        map.mSize                 = size;
        const TerrainGrid terrain = shapeTerrain( type, form, seed, size, sites, map.mSites );
        for( int y = 0; y < size; ++y )
        {
            for( int x = 0; x < size; ++x )
            {
                const TerrainKind kind           = terrain[ cellIndex( x, y ) ];
                map.at( x, y ).mSurfaceTileIndex = surfaceTile( terrain, size, x, y );
                map.at( x, y ).mPassable         = kind != TerrainKind::Liquid && kind != TerrainKind::Mountain;
            }
        }
        return true;
    }

} // namespace gm
