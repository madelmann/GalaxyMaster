// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

// project includes
#include "TestRunner.hpp"
#include "world/Placement.hpp"
#include "world/PlanetGenerator.hpp"
#include "world/SpecialSites.hpp"

namespace gm::test
{
    namespace
    {

        constexpr int         kCover        = 17;
        constexpr int         kLiquid       = 26;
        constexpr int         kGround       = 27;
        constexpr int         kMountain     = 136; // The first of its tiles, all rock.
        constexpr int         kAtlasColumns = 12;
        constexpr int         kAtlasRows    = 16;
        constexpr int         kTile         = kPlanetTileGraphicSize;
        constexpr std::size_t kBiomes       = 4;

        // Neighbours clockwise from north, as in the atlas manifest.
        constexpr std::array<std::array<int, 2>, 8> kNeighbors{
            { { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 } }
        };

        struct Transition
        {
            int mTarget{ 0 }; // Tile index of the terrain that reaches into the ground.
            int mMask{ 0 };
        };

        struct Sample
        {
            PlanetType mType{ PlanetType::Thea };
            PlanetForm mForm{ PlanetForm::Continent };
            SiteCounts mSites; // What the map was asked for.
            PlanetMap  mMap;
        };

        std::vector<PlanetForm> allForms()
        {
            std::vector<PlanetForm> forms;
            for( int form = 0; form < kPlanetFormCount; ++form )
                forms.push_back( static_cast<PlanetForm>( form ) );
            return forms;
        }

        // Every form on every biome, in several sizes.
        std::vector<Sample> createSamples()
        {
            std::vector<Sample> samples;
            for( std::size_t type = 0; type < kBiomes; ++type )
            {
                for( const PlanetForm form : allForms() )
                {
                    for( std::uint32_t seed = 1; seed <= 24; ++seed )
                    {
                        Sample    sample{ static_cast<PlanetType>( type ), form, {}, {} };
                        const int size = std::array{ 32, 20, 14 }[ seed % 3 ];
                        Planet    planet;
                        planet.mType        = sample.mType;
                        planet.mIsHomeworld = seed % 6 == 0;
                        sample.mSites       = siteCounts( planet, size, seed );
                        if( generatePlanetMap( sample.mMap, sample.mType, form, seed * 7919U, size, sample.mSites ) )
                            samples.push_back( sample );
                    }
                }
            }
            return samples;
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
                if( fields.size() < 5 )
                    continue;
                if( fields[ 3 ] == "liquid-ground" || fields[ 3 ] == "cover-ground" )
                    transitions[ std::stoi( fields[ 0 ] ) ] = { fields[ 3 ] == "liquid-ground" ? kLiquid : kCover,
                                                                std::stoi( fields[ 4 ] ) };
                else if( fields[ 3 ] == "mountain" )
                    transitions[ std::stoi( fields[ 0 ] ) ] = { kMountain, std::stoi( fields[ 4 ] ) };
            }
            return transitions;
        }

        // The atlas as 8-bit red, green and blue values from top to bottom; empty if
        // the file is not the expected uncompressed 24-bit bitmap.
        std::vector<std::uint8_t> loadAtlas( PlanetType type )
        {
            constexpr int kWidth  = kAtlasColumns * kTile;
            constexpr int kHeight = kAtlasRows * kTile;
            std::ifstream file( std::string( GALAXY_DATA_DIR ) + "/Images/Surfaces/PlanetSurfaceAtlas" + planetTypeName( type ) + ".bmp",
                                std::ios::binary );
            const std::vector<std::uint8_t> data( ( std::istreambuf_iterator<char>( file ) ), std::istreambuf_iterator<char>() );
            const std::size_t               size = static_cast<std::size_t>( kWidth * kHeight * 3 );
            if( data.size() < size + 54 || data[ 28 ] != 24 )
                return {};
            const std::size_t         start = data.size() - size;
            std::vector<std::uint8_t> pixels( size );
            for( int y = 0; y < kHeight; ++y )
            {
                for( int x = 0; x < kWidth; ++x )
                {
                    for( int channel = 0; channel < 3; ++channel )
                    {
                        pixels[ static_cast<std::size_t>( ( y * kWidth + x ) * 3 + channel ) ] =
                        data[ start + static_cast<std::size_t>( ( ( kHeight - 1 - y ) * kWidth + x ) * 3 + 2 - channel ) ];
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
                const int x = tile % kAtlasColumns * kTile + ( below ? along : across );
                const int y = tile / kAtlasColumns * kTile + ( below ? across : along );
                return static_cast<double>( atlas[ static_cast<std::size_t>( ( y * kAtlasColumns * kTile + x ) * 3 + channel ) ] );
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

        void testBorders( TestRunner& runner, const std::vector<Sample>& samples, PlanetType type )
        {
            const std::vector<std::uint8_t> atlas = loadAtlas( type );
            const std::string               biome = std::string( " on " ) + planetTypeName( type );
            runner.check( !atlas.empty(), "the surface atlas can be read" + biome );
            if( atlas.empty() )
                return;
            std::set<std::tuple<int, int, bool>> pairs;
            for( const Sample& sample : samples )
            {
                if( sample.mType != type )
                    continue;
                const PlanetMap& map = sample.mMap;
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
            // different shade of ground lies far above.
            constexpr double kTolerance = 60.0;
            for( const auto& [ first, second, below ] : pairs )
            {
                const double mismatch = borderMismatch( atlas, first, second, below );
                runner.check( mismatch < kTolerance, "tiles " + std::to_string( first ) + " and " + std::to_string( second )
                                                     + ( below ? " match one above the other" : " match side by side" ) + biome );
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

        // Every form leaves enough room to play, whatever the seed.
        void testForms( TestRunner& runner, const std::vector<Sample>& samples )
        {
            constexpr double                                    kMinimumLand = 0.45;
            const PlacementService                              placement;
            std::map<PlanetForm, int>                           liquids;
            std::map<PlanetType, int>                           liquidsOn;
            std::map<PlanetForm, int>                           mountains;
            std::map<PlanetType, int>                           mountainsOn;
            std::map<PlanetType, int>                           totals;
            std::map<PlanetForm, std::set<std::pair<int, int>>> sites;
            bool                                                hasLand    = true;
            bool                                                hasSite    = true;
            bool                                                isSteady   = true;
            bool                                                wastesSite = false;
            for( const Sample& sample : samples )
            {
                Planet planet;
                planet.mId     = 1;
                planet.mRadius = kHomeworldRadius * sample.mMap.mSize / kMaxPlanetMapSize;
                int land       = 0;
                int total      = 0;
                for( int y = 0; y < sample.mMap.mSize; ++y )
                {
                    for( int x = 0; x < sample.mMap.mSize; ++x )
                    {
                        if( !planetMapTileIsWithinPlanet( planet, sample.mMap, x, y ) )
                            continue;
                        ++total;
                        land += sample.mMap.at( x, y ).mPassable ? 1 : 0;
                        const int  index      = sample.mMap.at( x, y ).mSurfaceTileIndex;
                        const bool isMountain = index >= kMountain;
                        ++totals[ sample.mType ];
                        liquids[ sample.mForm ] += index == kLiquid ? 1 : 0;
                        liquidsOn[ sample.mType ] += index == kLiquid ? 1 : 0;
                        mountains[ sample.mForm ] += isMountain ? 1 : 0;
                        mountainsOn[ sample.mType ] += isMountain ? 1 : 0;
                    }
                }
                hasLand                                     = hasLand && land >= kMinimumLand * total;
                const std::optional<SurfaceBuilding> centre = placement.findCommandCenter( planet, sample.mMap, {} );
                const std::optional<SurfaceBuilding> again  = placement.findCommandCenter( planet, sample.mMap, {} );
                wastesSite                                  = wastesSite
                             || ( centre
                                  && std::any_of( sample.mMap.mSites.begin(), sample.mMap.mSites.end(), [ & ]( const SpecialSite& site ) {
                                         return footprintsOverlap( *centre, siteArea( site ) );
                                     } ) );
                hasSite  = hasSite && centre && placement.canPlaceCommandCenter( planet, sample.mMap, {} );
                isSteady = isSteady && centre && again && centre->mTileX == again->mTileX && centre->mTileY == again->mTileY;
                if( centre && sample.mMap.mSize == kMaxPlanetMapSize )
                    sites[ sample.mForm ].insert( { centre->mTileX, centre->mTileY } );
            }
            runner.check( hasLand, "every form leaves enough land" );
            runner.check( !wastesSite, "it does not stand on a special site" );
            runner.check( hasSite, "every planet has a site for a command centre" );
            runner.check( isSteady, "it is always the same for the same planet" );
            for( const PlanetForm form : allForms() )
            {
                runner.check( mountains[ form ] > 0, "every form has mountains" );
                runner.check( liquids[ form ] > 0, "every form has liquid" );
                runner.check( sites[ form ].size() >= 16, "command centres stand in different places" );
            }
            // The biomes share their forms, but not what they are like.
            const auto share = [ & ]( std::map<PlanetType, int>& counts, PlanetType type ) {
                return static_cast<double>( counts[ type ] ) / totals[ type ];
            };
            runner.check( share( liquidsOn, PlanetType::Ice ) > share( liquidsOn, PlanetType::Thea )
                          && share( liquidsOn, PlanetType::Thea ) > share( liquidsOn, PlanetType::Desert ),
                          "ice has the most liquid and desert the least" );
            runner.check( share( mountainsOn, PlanetType::Vulcanic ) > share( mountainsOn, PlanetType::Thea )
                          && share( mountainsOn, PlanetType::Thea ) > share( mountainsOn, PlanetType::Ice ),
                          "volcanic planets have the most mountains and ice the fewest" );
        }

        void testSpecialSites( TestRunner& runner, const std::vector<Sample>& samples )
        {
            bool isComplete = true;
            bool isOnGround = true;
            bool isSeparate = true;
            for( const Sample& sample : samples )
            {
                const PlanetMap& map = sample.mMap;
                Planet           planet;
                planet.mRadius = kHomeworldRadius * map.mSize / kMaxPlanetMapSize;
                // Smaller planets may lack the room for one of theirs.
                const auto expected = static_cast<std::size_t>( sample.mSites.total() );
                isComplete          = isComplete && map.mSites.size() <= expected
                             && ( map.mSize < kMaxPlanetMapSize || map.mSites.size() == expected );
                for( const SpecialSite& site : map.mSites )
                {
                    for( const TileOffset& offset : siteArea( site ).mFootprint )
                    {
                        const int  x        = site.mTileX + offset.mX;
                        const int  y        = site.mTileY + offset.mY;
                        const bool isInside = planetMapTileIsWithinPlanet( planet, map, x, y );
                        const int  index    = isInside ? map.at( x, y ).mSurfaceTileIndex : 0;
                        const bool fits     = site.mKind == SiteKind::PowerSource ? index == kLiquid
                                              : site.mKind == SiteKind::OreVein   ? index >= kMountain
                                                                                  : isInside && map.at( x, y ).mPassable;
                        isOnGround          = isOnGround && isInside && fits;
                    }
                    isSeparate = isSeparate
                                 && std::count_if( map.mSites.begin(), map.mSites.end(),
                                                   [ &site ]( const SpecialSite& other ) {
                                                       return footprintsOverlap( siteArea( site ), siteArea( other ) );
                                                   } )
                                    == 1;
                }
            }
            runner.check( isComplete, "planets of full size have all special sites they were asked for" );
            runner.check( isOnGround, "ore lies in mountains, power sources in liquid and crystals on land" );
            runner.check( isSeparate, "special sites do not overlap" );
        }

        void testSiteCounts( TestRunner& runner )
        {
            const auto addTo = []( std::pair<int, int>& range, int value ) {
                range = { std::min( range.first, value ), std::max( range.second, value ) };
            };
            // The least and the most sites on homeworlds and by the size of other planets.
            constexpr std::pair<int, int>      kNothingYet{ 100, -1 };
            std::pair<int, int>                homes = kNothingYet;
            std::map<int, std::pair<int, int>> others;
            bool                               isTypical = true;
            bool                               isRicher  = true;
            for( std::uint32_t seed = 1; seed <= 200; ++seed )
            {
                Planet home;
                home.mIsHomeworld = true;
                for( std::size_t type = 0; type < kBiomes; ++type )
                {
                    home.mType = static_cast<PlanetType>( type );
                    addTo( homes, siteCounts( home, kMaxPlanetMapSize, seed ).total() );
                    for( const int size : { 14, 20, kMaxPlanetMapSize } )
                    {
                        Planet planet;
                        planet.mType            = home.mType;
                        const SiteCounts counts = siteCounts( planet, size, seed );
                        isTypical               = isTypical && ( planet.mType != PlanetType::Desert || counts.mPowerSources == 0 )
                                    && ( planet.mType != PlanetType::Vulcanic || counts.mCrystalFields == 0 );
                        std::pair<int, int>& range = others.try_emplace( size, kNothingYet ).first->second;
                        addTo( range, counts.total() );
                        planet.mIndustryRichness = 1.4;
                        planet.mResearchRichness = 1.4;
                        planet.mBaseEnergy       = 20;
                        const SiteCounts rich    = siteCounts( planet, size, seed );
                        addTo( range, rich.total() );
                        isRicher = isRicher && rich.mOreVeins > 0 && rich.total() >= counts.total();
                    }
                }
            }
            runner.check( isTypical, "planets only have the kinds of their biome" );
            runner.check( isRicher, "rich planets have what they are rich in, and not fewer sites" );
            runner.check( others.at( 14 ).first == 0 && others.at( 20 ).first == 0, "smaller planets may have none" );
            runner.check( others.at( 14 ).second < others.at( 20 ).second && others.at( 20 ).second < others.at( kMaxPlanetMapSize ).second,
                          "larger planets can have more" );
            runner.check( homes == others.at( kMaxPlanetMapSize ) && homes == std::pair( 2, 5 ),
                          "homeworlds and other large planets have two to five, however rich they are" );
        }

        void testTransitions( TestRunner& runner, const std::vector<Sample>& samples )
        {
            const std::map<int, Transition> manifest = loadManifest();
            runner.check( manifest.size() == 141, "the manifest lists all transition tiles" );
            // What the tile consists of, apart from what reaches into it.
            const auto kindOf = [ & ]( int index ) {
                const auto it = manifest.find( index );
                if( it != manifest.end() )
                    return it->second.mTarget == kMountain ? kMountain : kGround;
                return index;
            };
            int blocked  = 0;
            int invented = 0;
            int missing  = 0;
            int mixed    = 0;
            int touching = 0;
            for( const Sample& sample : samples )
            {
                const PlanetMap& map = sample.mMap;
                for( int y = 0; y < map.mSize; ++y )
                {
                    for( int x = 0; x < map.mSize; ++x )
                    {
                        const int  index = map.at( x, y ).mSurfaceTileIndex;
                        const int  kind  = kindOf( index );
                        const auto it    = manifest.find( index );
                        // An unlisted tile must be one of the plain fills.
                        const Transition transition = it == manifest.end() ? Transition{} : it->second;
                        blocked += map.at( x, y ).mPassable == ( kind == kLiquid || kind == kMountain ) ? 1 : 0;
                        const auto isDrawn = [ & ]( std::size_t direction ) {
                            return ( transition.mMask & ( 1 << ( direction % 8 ) ) ) != 0;
                        };
                        std::set<int> around;
                        for( std::size_t direction = 0; direction < 8; ++direction )
                        {
                            const int nx = x + kNeighbors[ direction ][ 0 ];
                            const int ny = y + kNeighbors[ direction ][ 1 ];
                            if( nx < 0 || ny < 0 || nx >= map.mSize || ny >= map.mSize )
                            {
                                invented += isDrawn( direction ) ? 1 : 0;
                                continue;
                            }
                            const int neighbor = kindOf( map.at( nx, ny ).mSurfaceTileIndex );
                            if( neighbor != kind )
                                around.insert( neighbor );
                            touching += ( kind == kLiquid && neighbor != kLiquid && neighbor != kGround ) ? 1 : 0;
                            // Mountains bring their own foot, and plain fills never have a transition.
                            const bool needsOne = kind == kMountain ? neighbor != kMountain
                                                                    : kind == kGround && ( neighbor == kLiquid || neighbor == kCover );
                            // A side covers both of its corners.
                            const bool covered = isDrawn( direction )
                                                 || ( direction % 2 == 1 && ( isDrawn( direction + 7 ) || isDrawn( direction + 1 ) ) );
                            const bool fits = kind == kMountain || neighbor == transition.mTarget;
                            missing += needsOne && !( covered && fits ) ? 1 : 0;
                            invented += isDrawn( direction ) && !needsOne ? 1 : 0;
                        }
                        // A mountain is drawn for one kind of land only, the same on the whole planet.
                        const int land = sample.mType == PlanetType::Thea || sample.mType == PlanetType::Ice ? kCover : kGround;
                        mixed += kind == kMountain && !around.empty() && around != std::set<int>{ land } ? 1 : 0;
                    }
                }
            }
            runner.check( missing == 0, "every neighbouring terrain has a transition, corners included" );
            runner.check( invented == 0, "no transition leads to terrain that is not there" );
            runner.check( touching == 0, "liquid only touches open ground" );
            runner.check( mixed == 0, "mountains stand on the land they are drawn for" );
            runner.check( blocked == 0, "liquid and mountains block, all other terrain does not" );
        }

        void testTiltedSurface( TestRunner& runner )
        {
            Planet planet;
            planet.mPosition = { 120.0, -35.0 };
            planet.mRadius   = kHomeworldRadius;
            PlanetMap map;
            generatePlanetMap( map, PlanetType::Thea, 1, planetMapSizeForRadius( planet.mRadius ) );
            bool found   = true;
            bool flatter = true;
            for( int y = 0; y < map.mSize; ++y )
            {
                for( int x = 0; x < map.mSize; ++x )
                {
                    int        foundX = -1;
                    int        foundY = -1;
                    const Vec2 centre = planetMapTileCenter( planet, map, x, y );
                    found             = found && planetMapCoordinatesAtWorldPosition( planet, map, centre, foundX, foundY ) && foundX == x
                            && foundY == y;
                    if( planetMapTileIsWithinPlanet( planet, map, x, y ) )
                        flatter = flatter && std::abs( centre.mY - planet.mPosition.mY ) <= planet.mRadius * 0.5;
                }
            }
            runner.check( found, "every tile is found again where it is seen" );
            runner.check( flatter, "the surface is seen at an angle" );
        }

    } // namespace

    void testTerrain( TestRunner& runner )
    {
        const std::vector<Sample> samples = createSamples();
        testTiltedSurface( runner );
        runner.check( samples.size() == kBiomes * kPlanetFormCount * 24, "maps can be generated" );
        testForms( runner, samples );
        testSpecialSites( runner, samples );
        testSiteCounts( runner );
        testTransitions( runner, samples );
        for( std::size_t type = 0; type < kBiomes; ++type )
            testBorders( runner, samples, static_cast<PlanetType>( type ) );
        testBuildableArea( runner );
    }

} // namespace gm::test
