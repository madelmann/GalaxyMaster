// library includes
#include <algorithm>
#include <future>
#include <optional>
#include <vector>

// project includes
#include "TestRunner.hpp"
#include "render/LandscapeQueue.hpp"
#include "render/PictureMask.hpp"
#include "world/PlanetGenerator.hpp"

namespace gm::test
{
    namespace
    {

        constexpr int kSize = 8; // Tiles, small enough for a quick picture.

        LandscapeTextures plainTextures()
        {
            GroundTexture texture;
            texture.mPixels.assign( static_cast<std::size_t>( GroundTexture::kSize ) * GroundTexture::kSize * 3, 128 );
            return { texture, texture, texture, texture };
        }

        PlanetMap smallMap( PlanetType type )
        {
            PlanetMap map;
            generatePlanetMap( map, type, 1, kSize );
            return map;
        }

        LandscapeQueue::Order order( std::uint64_t key, double urgency )
        {
            return { key, smallMap( PlanetType::Thea ), PlanetType::Thea, urgency };
        }

        int alphaAt( const LandscapePicture& picture, int x, int y )
        {
            return picture.mPixels[ static_cast<std::size_t>( y * picture.mWidth + x ) * 4 + 3 ];
        }

        void testMask( TestRunner& runner )
        {
            // Four by two pixels in rows of six; only one pixel is visible.
            constexpr std::size_t     kPitch = 6 * 4;
            std::vector<std::uint8_t> pixels( kPitch * 2, 0 );
            pixels[ kPitch + 2 * 4 + 3 ] = 255;
            pixels[ 5 * 4 + 3 ]          = 255; // Beyond the picture.
            const PictureMask mask( pixels, kPitch, 4, 2 );
            runner.check( mask.isVisibleAt( 0.6, 0.7 ), "a click on a visible pixel hits" );
            runner.check( !mask.isVisibleAt( 0.6, 0.2 ) && !mask.isVisibleAt( 0.1, 0.7 ), "a click on a transparent one goes through" );
            runner.check( !mask.isVisibleAt( 1.3, 0.2 ) && !mask.isVisibleAt( -0.1, 0.7 ), "nothing is outside the picture" );
            runner.check( !PictureMask().isVisibleAt( 0.5, 0.5 ), "an empty picture cannot be hit" );
        }

        void testPictures( TestRunner& runner )
        {
            const LandscapeTextures textures = plainTextures();
            for( const PlanetType type : { PlanetType::Thea, PlanetType::Desert, PlanetType::Vulcanic, PlanetType::Ice } )
            {
                const PlanetMap        map     = smallMap( type );
                const LandscapePicture picture = renderLandscape( map, type, textures, 5, 1 );
                runner.check( picture.mPixels.size() == static_cast<std::size_t>( picture.mWidth * picture.mHeight ) * 4,
                              "a picture has four bytes per pixel" );
                runner.check( alphaAt( picture, picture.mWidth / 2, picture.mHeight / 2 ) == 255, "the planet's middle is covered" );
                const int front = picture.mHeight / 2 + static_cast<int>( kSize * kPlanetTileGraphicSize * 0.25 );
                runner.check( alphaAt( picture, picture.mWidth / 2, front - 1 ) == 255
                              && alphaAt( picture, picture.mWidth / 2, front + 8 ) == 255,
                              "the front edge ends in a cliff without a gap" );
                runner.check( alphaAt( picture, picture.mWidth / 2, front + 40 ) == 0, "the cliff ends soon" );
                runner.check( alphaAt( picture, 0, 0 ) == 0, "the space around the planet stays visible" );
                runner.check( renderLandscape( map, type, textures, 5, 3 ).mPixels == picture.mPixels,
                              "the number of threads does not change a picture" );
                const LandscapePicture reduced = reducedPicture( picture );
                runner.check( reduced.mWidth == picture.mWidth / kPictureReduction
                              && alphaAt( reduced, reduced.mWidth / 2, reduced.mHeight / 2 ) == 255,
                              "a reduced picture shows the same planet" );
            }
        }

        void testQueue( TestRunner& runner )
        {
            // Holds the first order back until the others are waiting too.
            std::promise<void>             start;
            const std::shared_future<void> started = start.get_future().share();
            LandscapeQueue                 queue( [ started ]( PlanetType ) {
                started.wait();
                return plainTextures();
            } );
            runner.check( !queue.waitFor( 1 ), "nobody waits for a picture that was not ordered" );
            queue.add( order( 1, 0.0 ) );
            queue.add( order( 2, 9.0 ) );
            queue.add( order( 3, 8.0 ) );
            queue.add( order( 4, 7.0 ) );
            queue.add( order( 2, -1.0 ) );
            start.set_value();
            for( const std::uint64_t key : { 1U, 2U, 3U, 4U } )
                runner.check( queue.waitFor( key ), "every order is finished" );
            std::vector<std::uint64_t> keys;
            while( const std::optional<LandscapeQueue::Result> result = queue.take() )
                keys.push_back( result->mKey );
            runner.check( keys.size() == 4, "every order is finished once" );
            // The first two can swap, because the work starts at once.
            const auto place = [ &keys ]( std::uint64_t key ) { return std::find( keys.begin(), keys.end(), key ) - keys.begin(); };
            runner.check( place( 2 ) < place( 4 ) && place( 4 ) < place( 3 ), "the most urgent order comes first" );

            queue.add( order( 5, 0.0 ) );
            queue.add( order( 6, 1.0 ) );
            queue.clear();
            runner.check( !queue.contains( 5 ) && !queue.contains( 6 ), "a new match drops the orders of the old one" );
            queue.add( order( 7, 0.0 ) );
            queue.waitFor( 7 );
            const std::optional<LandscapeQueue::Result> result = queue.take();
            runner.check( result && result->mKey == 7 && !queue.take(), "dropped orders leave no pictures" );
        }

    } // namespace

    void testLandscape( TestRunner& runner )
    {
        testMask( runner );
        testPictures( runner );
        testQueue( runner );
    }

} // namespace gm::test
