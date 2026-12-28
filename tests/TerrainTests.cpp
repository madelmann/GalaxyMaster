// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

// project includes
#include "TestRunner.hpp"
#include "world/PlanetMap.hpp"

namespace gm::test
{
    namespace
    {

        constexpr int kGrass     = 17;
        constexpr int kWater     = 26;
        constexpr int kSand      = 27;
        constexpr int kAtlasGrid = 12;
        constexpr int kTile      = kPlanetTileGraphicSize;

        // Neighbours clockwise from north, as in the atlas manifest.
        constexpr std::array<std::array<int, 2>, 8> kNeighbors{
            { { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 } }
        };

        struct Transition
        {
            int mTarget{ 0 }; // Tile index of the terrain that reaches into the sand.
            int mMask{ 0 };
        };

        std::vector<PlanetMap> createMaps()
        {
            std::vector<PlanetMap> maps;
            for( std::uint32_t seed = 1; seed <= 30; ++seed )
            {
                for( std::size_t type = 0; type < 4; ++type )
                {
                    PlanetMap map;
                    if( generatePlanetMap( map, static_cast<PlanetType>( type ), seed * 7919U, seed % 2 == 0 ? 32 : 20 ) )
                        maps.push_back( map );
                }
            }
            return maps;
        }

        // Reads which neighbours each transition tile was drawn for.
        std::map<int, Transition> loadManifest()
        {
            std::map<int, Transition> transitions;
            std::ifstream             file( std::string( GALAXY_DATA_DIR ) + "/Images/Surfaces/PlanetSurfaceAtlas.tsv" );
            std::string               line;
            std::getline( file, line );
            while( std::getline( file, line ) )
            {
                std::istringstream       stream( line );
                std::vector<std::string> fields;
                std::string              field;
                while( std::getline( stream, field, '\t' ) )
                    fields.push_back( field );
                if( fields.size() >= 5 && ( fields[ 3 ] == "water-sand" || fields[ 3 ] == "grass-sand" ) )
                    transitions[ std::stoi( fields[ 0 ] ) ] = { fields[ 3 ] == "water-sand" ? kWater : kGrass, std::stoi( fields[ 4 ] ) };
            }
            return transitions;
        }

        // The atlas as 8-bit red, green and blue values from top to bottom; empty if
        // the file is not the expected uncompressed 24-bit bitmap.
        std::vector<std::uint8_t> loadAtlas()
        {
            constexpr int kSide = kAtlasGrid * kTile;
            std::ifstream file( std::string( GALAXY_DATA_DIR ) + "/Images/Surfaces/PlanetSurfaceAtlas.bmp", std::ios::binary );
            const std::vector<std::uint8_t> data( ( std::istreambuf_iterator<char>( file ) ), std::istreambuf_iterator<char>() );
            const std::size_t               size = static_cast<std::size_t>( kSide * kSide * 3 );
            if( data.size() < size + 54 || data[ 28 ] != 24 )
                return {};
            const std::size_t         start = data.size() - size;
            std::vector<std::uint8_t> pixels( size );
            for( int y = 0; y < kSide; ++y )
            {
                for( int x = 0; x < kSide; ++x )
                {
                    for( int channel = 0; channel < 3; ++channel )
                    {
                        pixels[ static_cast<std::size_t>( ( y * kSide + x ) * 3 + channel ) ] =
                        data[ start + static_cast<std::size_t>( ( ( kSide - 1 - y ) * kSide + x ) * 3 + 2 - channel ) ];
                    }
                }
            }
            return pixels;
        }

        // Largest colour difference between small patches on both sides of the border
        // where the second tile follows the first to the right or below.
        double borderMismatch( const std::vector<std::uint8_t>& atlas, int first, int second, bool below )
        {
            constexpr int kPatchLength = 16;
            constexpr int kPatchDepth  = 3;
            const auto    pixel        = [ & ]( int tile, int along, int across, int channel ) {
                const int x = tile % kAtlasGrid * kTile + ( below ? along : across );
                const int y = tile / kAtlasGrid * kTile + ( below ? across : along );
                return static_cast<double>( atlas[ static_cast<std::size_t>( ( y * kAtlasGrid * kTile + x ) * 3 + channel ) ] );
            };
            double worst = 0.0;
            for( int start = 0; start < kTile; start += kPatchLength )
            {
                double difference = 0.0;
                for( int channel = 0; channel < 3; ++channel )
                {
                    double sum = 0.0;
                    for( int along = start; along < start + kPatchLength; ++along )
                    {
                        for( int depth = 0; depth < kPatchDepth; ++depth )
                            sum += pixel( first, along, kTile - 1 - depth, channel ) - pixel( second, along, depth, channel );
                    }
                    difference += std::abs( sum ) / ( kPatchLength * kPatchDepth );
                }
                worst = std::max( worst, difference );
            }
            return worst;
        }

        void testBorders( TestRunner& runner, const std::vector<PlanetMap>& maps )
        {
            const std::vector<std::uint8_t> atlas = loadAtlas();
            runner.check( !atlas.empty(), "the surface atlas can be read" );
            if( atlas.empty() )
                return;
            std::set<std::tuple<int, int, bool>> pairs;
            for( const PlanetMap& map : maps )
            {
                for( int y = 0; y < map.mSize; ++y )
                {
                    for( int x = 0; x < map.mSize; ++x )
                    {
                        if( x + 1 < map.mSize )
                            pairs.insert( { map.at( x, y ).mSurfaceTileIndex, map.at( x + 1, y ).mSurfaceTileIndex, false } );
                        if( y + 1 < map.mSize )
                            pairs.insert( { map.at( x, y ).mSurfaceTileIndex, map.at( x, y + 1 ).mSurfaceTileIndex, true } );
                    }
                }
            }
            // The grain of the artwork stays well below this; a wrong tile or a
            // different shade of sand lies far above.
            constexpr double kTolerance = 60.0;
            for( const auto& [ first, second, below ] : pairs )
            {
                const double mismatch = borderMismatch( atlas, first, second, below );
                runner.check( mismatch < kTolerance, "tiles " + std::to_string( first ) + " and " + std::to_string( second )
                                                     + ( below ? " match one above the other" : " match side by side" ) );
            }
        }

        void testBuildableArea( TestRunner& runner )
        {
            for( const double radius : { 13.0, 20.0, kHomeworldRadius, 34.0 } )
            {
                Planet planet;
                planet.mRadius = radius;
                PlanetMap map;
                generatePlanetMap( map, PlanetType::Desert, 1, planetMapSizeForRadius( radius ) );
                const double tileSize = 2.0 * radius / map.mSize;
                bool         inside   = true;
                int          count    = 0;
                for( int y = 0; y < map.mSize; ++y )
                {
                    for( int x = 0; x < map.mSize; ++x )
                    {
                        if( !planetMapTileIsWithinPlanet( planet, map, x, y ) )
                            continue;
                        ++count;
                        const Vec2 center = planetMapTileCenter( planet, map, x, y );
                        inside            = inside
                                 && std::hypot( std::abs( center.mX ) + tileSize * 0.5, std::abs( center.mY ) + tileSize * 0.5 )
                                    <= radius + 1e-6;
                    }
                }
                runner.check( count > 0 && inside, "usable tiles lie completely inside the round rim" );
            }
        }

        void testTransitions( TestRunner& runner, const std::vector<PlanetMap>& maps )
        {
            const std::map<int, Transition> manifest = loadManifest();
            runner.check( manifest.size() == 94, "the manifest lists all transition tiles" );
            int missing  = 0;
            int invented = 0;
            int touching = 0;
            int blocked  = 0;
            for( const PlanetMap& map : maps )
            {
                for( int y = 0; y < map.mSize; ++y )
                {
                    for( int x = 0; x < map.mSize; ++x )
                    {
                        const int  index = map.at( x, y ).mSurfaceTileIndex;
                        const auto it    = manifest.find( index );
                        // An unlisted tile must be one of the plain fills.
                        const Transition transition = it == manifest.end() ? Transition{} : it->second;
                        blocked += map.at( x, y ).mPassable == ( index == kWater ) ? 1 : 0;
                        const auto isDrawn = [ & ]( std::size_t direction ) {
                            return ( transition.mMask & ( 1 << ( direction % 8 ) ) ) != 0;
                        };
                        for( std::size_t direction = 0; direction < 8; ++direction )
                        {
                            const int  nx       = x + kNeighbors[ direction ][ 0 ];
                            const int  ny       = y + kNeighbors[ direction ][ 1 ];
                            const bool onMap    = nx >= 0 && ny >= 0 && nx < map.mSize && ny < map.mSize;
                            const int  neighbor = onMap ? map.at( nx, ny ).mSurfaceTileIndex : kSand;
                            const bool differs  = neighbor == kWater || neighbor == kGrass;
                            if( index == kWater || index == kGrass )
                            {
                                touching += differs && neighbor != index ? 1 : 0;
                                continue;
                            }
                            // A side covers both of its corners.
                            const bool covered = isDrawn( direction )
                                                 || ( direction % 2 == 1 && ( isDrawn( direction + 7 ) || isDrawn( direction + 1 ) ) );
                            missing += differs && !( covered && neighbor == transition.mTarget ) ? 1 : 0;
                            invented += isDrawn( direction ) && neighbor != transition.mTarget ? 1 : 0;
                        }
                    }
                }
            }
            runner.check( missing == 0, "every neighbouring terrain has a transition, corners included" );
            runner.check( invented == 0, "no transition leads to terrain that is not there" );
            runner.check( touching == 0, "grass and water never touch directly" );
            runner.check( blocked == 0, "water is the only terrain that blocks" );
        }

    } // namespace

    void testTerrain( TestRunner& runner )
    {
        const std::vector<PlanetMap> maps = createMaps();
        runner.check( maps.size() == 120, "maps can be generated" );
        testTransitions( runner, maps );
        testBorders( runner, maps );
        testBuildableArea( runner );
    }

} // namespace gm::test
