// library includes
#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <thread>

// project includes
#include "render/Landscape.hpp"

namespace gm
{
    namespace
    {

        constexpr int   kSamples    = 32;    // Of the height field per tile.
        constexpr float kTile       = 64.0F; // Units per tile edge.
        constexpr float kSpacing    = kTile / kSamples;
        constexpr float kTurn       = 0.70710678F;
        constexpr float kSteepness  = 0.87F; // How high a unit of height appears.
        constexpr int   kSideMargin = 20;
        constexpr int   kTopMargin  = 90;
        constexpr float kCliffDepth = 22.0F; // How far the front edge reaches below the surface.

        struct Color
        {
            float mR{ 0.0F };
            float mG{ 0.0F };
            float mB{ 0.0F };

            Color operator+( const Color& other ) const
            {
                return { mR + other.mR, mG + other.mG, mB + other.mB };
            }
            Color operator*( const Color& other ) const
            {
                return { mR * other.mR, mG * other.mG, mB * other.mB };
            }
            Color operator*( float factor ) const
            {
                return { mR * factor, mG * factor, mB * factor };
            }
        };

        // How a texture is coloured: its mean, the spread of its brightness and how much of
        // its own hues remains.
        struct Tone
        {
            Color mMean;
            float mContrast{ 0.0F };
            float mSaturation{ 0.6F };
        };

        struct Recipe
        {
            Color mDeep;
            Color mShallow;
            Tone  mGround;
            Tone  mCover;
            Tone  mRock;
            Tone  mLiquid;
            Color mPeak;
            float mPeakShare{ 0.5F };
            float mCliffShare{ 0.8F };
        };

        Color mixed( const Color& a, const Color& b, float share )
        {
            return a * ( 1.0F - share ) + b * share;
        }

        // 0 below the first value, 1 above the second one.
        float ramp( float value, float low, float high )
        {
            return std::clamp( ( value - low ) / ( high - low ), 0.0F, 1.0F );
        }

        const Recipe& recipeOf( PlanetType type )
        {
            static const std::array<Recipe, 4> recipes{
                Recipe{ { 18, 66, 112 },
                        { 64, 156, 176 },
                        { { 206, 182, 128 }, 13 },
                        { { 94, 132, 52 }, 17 },
                        { { 118, 110, 100 }, 26 },
                        {},
                        { 168, 164, 156 },
                        0.9F,
                        0.8F },
                Recipe{ {},
                        {},
                        { { 212, 160, 100 }, 15 },
                        { { 138, 128, 70 }, 20 },
                        { { 158, 92, 58 }, 30 },
                        { { 222, 190, 136 }, 8 },
                        { 206, 140, 96 },
                        0.5F,
                        0.0F },
                Recipe{ {},
                        {},
                        { { 88, 68, 62 }, 14 },
                        { { 58, 54, 58 }, 14 },
                        { { 78, 56, 52 }, 22 },
                        { { 196, 62, 14 }, 26, 0.8F },
                        { 104, 74, 66 },
                        0.5F,
                        0.8F },
                Recipe{ { 24, 78, 128 },
                        { 96, 170, 206 },
                        { { 170, 206, 226 }, 20 },
                        { { 232, 240, 247 }, 7 },
                        { { 140, 156, 176 }, 26 },
                        { { 150, 196, 220 }, 30, 0.5F },
                        { 236, 243, 250 },
                        0.9F,
                        0.8F },
            };
            return recipes[ static_cast<std::size_t>( type ) ];
        }

        // Of the picture that this thread is computing.
        thread_local int sThreads = 1;

        void inParallel( int count, const std::function<void( int )>& work )
        {
            const int                threads = sThreads;
            std::vector<std::thread> workers;
            for( int worker = 0; worker < threads; ++worker )
            {
                workers.emplace_back( [ &work, worker, threads, count ] {
                    for( int i = worker; i < count; i += threads )
                        work( i );
                } );
            }
            for( std::thread& worker : workers )
                worker.join();
        }

        // Values on a square grid, read between its points.
        struct Field
        {
            int                mSize{ 0 };
            std::vector<float> mValues;

            explicit Field( int size = 0 )
            : mSize( size )
            , mValues( static_cast<std::size_t>( size ) * static_cast<std::size_t>( size ) )
            {
            }
            float& at( int x, int y )
            {
                return mValues[ static_cast<std::size_t>( y ) * static_cast<std::size_t>( mSize ) + static_cast<std::size_t>( x ) ];
            }
            float at( int x, int y ) const
            {
                return mValues[ static_cast<std::size_t>( y ) * static_cast<std::size_t>( mSize ) + static_cast<std::size_t>( x ) ];
            }
            float between( float x, float y ) const
            {
                x              = std::clamp( x, 0.0F, static_cast<float>( mSize ) - 1.001F );
                y              = std::clamp( y, 0.0F, static_cast<float>( mSize ) - 1.001F );
                const int   ix = static_cast<int>( x );
                const int   iy = static_cast<int>( y );
                const float fx = x - static_cast<float>( ix );
                const float fy = y - static_cast<float>( iy );
                return ( at( ix, iy ) * ( 1.0F - fx ) + at( ix + 1, iy ) * fx ) * ( 1.0F - fy )
                       + ( at( ix, iy + 1 ) * ( 1.0F - fx ) + at( ix + 1, iy + 1 ) * fx ) * fy;
            }
        };

        void normalize( Field& field )
        {
            double sum     = 0.0;
            double squares = 0.0;
            for( const float value : field.mValues )
            {
                sum += value;
                squares += static_cast<double>( value ) * value;
            }
            const double count  = static_cast<double>( field.mValues.size() );
            const double spread = std::sqrt( std::max( squares / count - sum * sum / count / count, 1e-9 ) );
            for( float& value : field.mValues )
                value = static_cast<float>( value / spread );
        }

        // Smooth random values with this distance between independent points.
        Field noise( int size, int cell, std::uint32_t seed )
        {
            const int                       points = size / cell + 4;
            std::mt19937                    random( seed * 7919U + static_cast<std::uint32_t>( cell ) );
            std::normal_distribution<float> normal;
            Field                           grid( points );
            for( float& value : grid.mValues )
                value = normal( random );
            std::vector<std::array<float, 4>> weights( static_cast<std::size_t>( cell ) );
            for( int i = 0; i < cell; ++i )
            {
                const float t                            = ( static_cast<float>( i ) + 0.5F ) / static_cast<float>( cell );
                weights[ static_cast<std::size_t>( i ) ] = { ( ( -0.5F * t + 1.0F ) * t - 0.5F ) * t, ( 1.5F * t - 2.5F ) * t * t + 1.0F,
                                                             ( ( -1.5F * t + 2.0F ) * t + 0.5F ) * t, ( 0.5F * t - 0.5F ) * t * t };
            }
            std::vector<float> rows( static_cast<std::size_t>( points ) * static_cast<std::size_t>( size ) );
            for( int y = 0; y < points; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    const auto& weight = weights[ static_cast<std::size_t>( x % cell ) ];
                    float       value  = 0.0F;
                    for( int i = 0; i < 4; ++i )
                        value += weight[ static_cast<std::size_t>( i ) ] * grid.at( x / cell + i, y );
                    rows[ static_cast<std::size_t>( y * size + x ) ] = value;
                }
            }
            Field result( size );
            for( int y = 0; y < size; ++y )
            {
                const auto& weight = weights[ static_cast<std::size_t>( y % cell ) ];
                for( int i = 0; i < 4; ++i )
                {
                    const float* const row = &rows[ static_cast<std::size_t>( ( y / cell + i ) * size ) ];
                    for( int x = 0; x < size; ++x )
                        result.at( x, y ) += weight[ static_cast<std::size_t>( i ) ] * row[ x ];
                }
            }
            normalize( result );
            return result;
        }

        Field layeredNoise( int size, int cell, std::uint32_t seed, int layers )
        {
            Field result( size );
            float share = 1.0F;
            for( int layer = 0; layer < layers; ++layer, share *= 0.5F )
            {
                const Field part = noise( size, std::max( cell >> layer, 1 ), seed + static_cast<std::uint32_t>( layer ) );
                for( std::size_t i = 0; i < result.mValues.size(); ++i )
                    result.mValues[ i ] += part.mValues[ i ] * share;
            }
            normalize( result );
            return result;
        }

        Field blurred( const Field& source, float spread )
        {
            const int          reach = static_cast<int>( std::ceil( spread * 3.0F ) );
            std::vector<float> kernel;
            float              sum = 0.0F;
            for( int i = -reach; i <= reach; ++i )
            {
                kernel.push_back( std::exp( -0.5F * static_cast<float>( i * i ) / ( spread * spread ) ) );
                sum += kernel.back();
            }
            for( float& value : kernel )
                value /= sum;
            const int size = source.mSize;
            Field     rows( size );
            Field     result( size );
            inParallel( size, [ & ]( int y ) {
                for( int i = -reach; i <= reach; ++i )
                {
                    const float weight = kernel[ static_cast<std::size_t>( i + reach ) ];
                    for( int x = 0; x < size; ++x )
                        rows.at( x, y ) += weight * source.at( std::clamp( x + i, 0, size - 1 ), y );
                }
            } );
            inParallel( size, [ & ]( int y ) {
                for( int i = -reach; i <= reach; ++i )
                {
                    const float weight = kernel[ static_cast<std::size_t>( i + reach ) ];
                    const int   from   = std::clamp( y + i, 0, size - 1 );
                    for( int x = 0; x < size; ++x )
                        result.at( x, y ) += weight * rows.at( x, from );
                }
            } );
            return result;
        }

        enum class Terrain
        {
            Liquid,
            Ground,
            Cover,
            Mountain,
        };

        Terrain terrainOf( const PlanetMap& map, int x, int y )
        {
            const int tile = map.at( x, y ).mSurfaceTileIndex;
            if( tile == 26 || ( tile >= 42 && tile < 89 ) )
                return Terrain::Liquid;
            if( tile == 17 || ( tile >= 89 && tile < 136 ) )
                return Terrain::Cover;
            return tile >= 136 ? Terrain::Mountain : Terrain::Ground;
        }

        // The texture in its final colours.
        struct Material
        {
            std::vector<Color> mPixels;

            Material( const GroundTexture& texture, const Tone& tone )
            {
                if( texture.mPixels.empty() )
                    return;
                constexpr std::size_t kCount = static_cast<std::size_t>( GroundTexture::kSize ) * GroundTexture::kSize;
                mPixels.resize( kCount );
                std::array<double, 3> sums{};
                double                squares = 0.0;
                for( std::size_t i = 0; i < kCount; ++i )
                {
                    const std::uint8_t* const p = &texture.mPixels[ i * 3 ];
                    for( std::size_t c = 0; c < 3; ++c )
                        sums[ c ] += p[ c ];
                    const double light = ( p[ 0 ] + p[ 1 ] + p[ 2 ] ) / 3.0;
                    squares += light * light;
                }
                const Color  mean{ static_cast<float>( sums[ 0 ] / kCount ), static_cast<float>( sums[ 1 ] / kCount ),
                                  static_cast<float>( sums[ 2 ] / kCount ) };
                const double middle = ( sums[ 0 ] + sums[ 1 ] + sums[ 2 ] ) / 3.0 / kCount;
                const float  spread = static_cast<float>( std::sqrt( std::max( squares / kCount - middle * middle, 1.0 ) ) );
                const float  scale  = tone.mContrast / spread;
                for( std::size_t i = 0; i < kCount; ++i )
                {
                    const std::uint8_t* const p     = &texture.mPixels[ i * 3 ];
                    const float               light = static_cast<float>( p[ 0 ] + p[ 1 ] + p[ 2 ] ) / 3.0F - static_cast<float>( middle );
                    const Color               own{ p[ 0 ] - mean.mR - light, p[ 1 ] - mean.mG - light, p[ 2 ] - mean.mB - light };
                    mPixels[ i ] = tone.mMean + ( Color{ light, light, light } + own * tone.mSaturation ) * scale;
                }
            }

            Color at( float u, float v, float scale ) const
            {
                constexpr int kMask = GroundTexture::kSize - 1;
                u *= scale;
                v *= scale;
                const float floorU = std::floor( u );
                const float floorV = std::floor( v );
                const int   x      = static_cast<int>( floorU ) & kMask;
                const int   y      = static_cast<int>( floorV ) & kMask;
                const auto  pixel  = [ this ]( int px, int py ) -> const Color& {
                    return mPixels[ static_cast<std::size_t>( py & kMask ) * GroundTexture::kSize + static_cast<std::size_t>( px & kMask ) ];
                };
                return mixed( mixed( pixel( x, y ), pixel( x + 1, y ), u - floorU ),
                              mixed( pixel( x, y + 1 ), pixel( x + 1, y + 1 ), u - floorU ), v - floorV );
            }
            // Two scales together hide that the texture repeats.
            Color layered( float u, float v, float scale ) const
            {
                return at( u, v, scale ) * 0.62F + at( v + 311.0F, u + 97.0F, scale * 0.43F ) * 0.38F;
            }
        };

        struct Relief
        {
            Field mCover;
            Field mDepth;
            Field mHeight;
            Field mLiquid;
            Field mMountain;
        };

        Relief reliefOf( const PlanetMap& map, PlanetType type, std::uint32_t seed )
        {
            const int   size     = map.mSize * kSamples;
            const Field warpX    = layeredNoise( size, 48, seed, 5 );
            const Field warpY    = layeredNoise( size, 48, seed + 50, 5 );
            const bool  hasBeach = type == PlanetType::Thea || type == PlanetType::Ice;
            // Soft and irregular borders instead of tile edges.
            const auto soft = [ & ]( const auto& matches, float spread, float warp ) {
                Field mask( size );
                for( int y = 0; y < size; ++y )
                {
                    for( int x = 0; x < size; ++x )
                        mask.at( x, y ) = matches( x / kSamples, y / kSamples ) ? 1.0F : 0.0F;
                }
                const Field smooth = blurred( mask, spread );
                Field       result( size );
                inParallel( size, [ & ]( int y ) {
                    for( int x = 0; x < size; ++x )
                    {
                        result.at( x, y ) = smooth.between( static_cast<float>( x ) + warpY.at( x, y ) * warp,
                                                            static_cast<float>( y ) + warpX.at( x, y ) * warp );
                    }
                } );
                return result;
            };
            const auto isNextToLiquid = [ & ]( int x, int y ) {
                for( int dy = -1; dy <= 1; ++dy )
                {
                    for( int dx = -1; dx <= 1; ++dx )
                    {
                        if( x + dx >= 0 && y + dy >= 0 && x + dx < map.mSize && y + dy < map.mSize
                            && terrainOf( map, x + dx, y + dy ) == Terrain::Liquid )
                            return true;
                    }
                }
                return false;
            };

            Relief relief;
            relief.mLiquid = soft( [ & ]( int x, int y ) { return terrainOf( map, x, y ) == Terrain::Liquid; }, 13.0F, 9.0F );
            relief.mCover  = soft(
            [ & ]( int x, int y ) {
                const Terrain terrain = terrainOf( map, x, y );
                return terrain == Terrain::Mountain || ( terrain == Terrain::Cover && !( hasBeach && isNextToLiquid( x, y ) ) );
            },
            11.0F, 9.0F );
            relief.mMountain = soft( [ & ]( int x, int y ) { return terrainOf( map, x, y ) == Terrain::Mountain; }, 9.0F, 7.0F );

            // How far inside a mountain, in samples.
            Field inside( size );
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                    inside.at( x, y ) = relief.mMountain.at( x, y ) > 0.5F ? 1e6F : 0.0F;
            }
            const auto nearer = [ & ]( int x, int y, int dx, int dy, float step ) {
                if( x + dx >= 0 && y + dy >= 0 && x + dx < size && y + dy < size )
                    inside.at( x, y ) = std::min( inside.at( x, y ), inside.at( x + dx, y + dy ) + step );
            };
            for( int y = 0; y < size; ++y )
            {
                for( int x = 0; x < size; ++x )
                {
                    nearer( x, y, -1, 0, 1.0F );
                    nearer( x, y, 0, -1, 1.0F );
                    nearer( x, y, -1, -1, 1.414F );
                    nearer( x, y, 1, -1, 1.414F );
                }
            }
            for( int y = size - 1; y >= 0; --y )
            {
                for( int x = size - 1; x >= 0; --x )
                {
                    nearer( x, y, 1, 0, 1.0F );
                    nearer( x, y, 0, 1, 1.0F );
                    nearer( x, y, 1, 1, 1.414F );
                    nearer( x, y, -1, 1, 1.414F );
                }
            }

            const Field ridges = layeredNoise( size, 40, seed + 9, 5 );
            const Field fine   = layeredNoise( size, 10, seed + 20, 3 );
            const Field hills  = layeredNoise( size, 120, seed + 3, 4 );
            relief.mHeight     = Field( size );
            relief.mDepth      = Field( size );
            inParallel( size, [ & ]( int y ) {
                for( int x = 0; x < size; ++x )
                {
                    const float liquid = relief.mLiquid.at( x, y );
                    float       height = ( 3.0F * hills.at( x, y ) + 0.5F * fine.at( x, y ) + 9.0F )
                                   * std::pow( std::clamp( ( 0.5F - liquid ) * 5.0F, 0.0F, 1.0F ), 0.7F );
                    const float bump  = std::clamp( ( relief.mMountain.at( x, y ) - 0.42F ) * 6.0F, 0.0F, 1.0F );
                    const float ridge = std::clamp( 1.0F - std::abs( ridges.at( x, y ) ) * 0.9F, -1.0F, 1.0F );
                    const float depth = std::min( inside.at( x, y ) / static_cast<float>( kSamples ), 30.0F );
                    height += bump
                              * ( 12.0F + 40.0F * ( 1.0F - std::exp( -depth / 1.2F ) ) * ( 0.62F + 0.5F * ridge ) + 3.0F * fine.at( x, y ) );
                    // Special sites lie on level ground.
                    for( const SpecialSite& site : map.mSites )
                    {
                        const float distance = std::hypot( static_cast<float>( x ) / kSamples - static_cast<float>( site.mTileX ) - 0.5F,
                                                           static_cast<float>( y ) / kSamples - static_cast<float>( site.mTileY ) - 0.5F );
                        float       flat     = std::clamp( ( 2.7F - distance ) / 0.8F, 0.0F, 1.0F );
                        flat                 = flat * flat * ( 3.0F - 2.0F * flat );
                        height               = height * ( 1.0F - flat ) + 8.0F * flat;
                    }
                    relief.mHeight.at( x, y ) = height;
                    relief.mDepth.at( x, y )  = std::clamp( ( liquid - 0.5F ) * 3.2F, 0.0F, 1.0F );
                }
            } );
            return relief;
        }

        void writePixel( LandscapePicture& picture, int x, int y, const Color& color, float alpha )
        {
            std::uint8_t* const pixel = &picture.mPixels[ static_cast<std::size_t>( y * picture.mWidth + x ) * 4 ];
            pixel[ 0 ]                = static_cast<std::uint8_t>( std::clamp( color.mR, 0.0F, 255.0F ) );
            pixel[ 1 ]                = static_cast<std::uint8_t>( std::clamp( color.mG, 0.0F, 255.0F ) );
            pixel[ 2 ]                = static_cast<std::uint8_t>( std::clamp( color.mB, 0.0F, 255.0F ) );
            pixel[ 3 ]                = static_cast<std::uint8_t>( alpha * 255.0F );
        }

    } // namespace

    std::array<const char*, 4> landscapeTextureNames( PlanetType type )
    {
        switch( type )
        {
            case PlanetType::Desert: return { "Ground102", "Ground097", "Ground093C", "Rock061" };
            case PlanetType::Vulcanic: return { "Rock062", "Ground095A", "Lava004", "Rock061" };
            case PlanetType::Ice: return { "Snow006", "Ice004", "Ice003", "Rock061" };
            default: return { "Grass005", "Ground080", "", "Rock061" };
        }
    }

    LandscapePicture reducedPicture( const LandscapePicture& picture )
    {
        constexpr int    kFactor = kPictureReduction;
        LandscapePicture result;
        result.mWidth  = picture.mWidth / kFactor;
        result.mHeight = picture.mHeight / kFactor;
        result.mPixels.resize( static_cast<std::size_t>( result.mWidth ) * static_cast<std::size_t>( result.mHeight ) * 4 );
        for( int y = 0; y < result.mHeight; ++y )
        {
            for( int x = 0; x < result.mWidth; ++x )
            {
                std::array<int, 4> sums{};
                for( int i = 0; i < kFactor * kFactor; ++i )
                {
                    const std::size_t from = static_cast<std::size_t>( ( y * kFactor + i / kFactor ) * picture.mWidth + x * kFactor
                                                                       + i % kFactor )
                                             * 4;
                    const int alpha = picture.mPixels[ from + 3 ];
                    for( std::size_t c = 0; c < 3; ++c )
                        sums[ c ] += picture.mPixels[ from + c ] * alpha;
                    sums[ 3 ] += alpha;
                }
                const std::size_t to = static_cast<std::size_t>( y * result.mWidth + x ) * 4;
                for( std::size_t c = 0; c < 3; ++c )
                    result.mPixels[ to + c ] = static_cast<std::uint8_t>( sums[ 3 ] > 0 ? sums[ c ] / sums[ 3 ] : 0 );
                result.mPixels[ to + 3 ] = static_cast<std::uint8_t>( sums[ 3 ] / ( kFactor * kFactor ) );
            }
        }
        return result;
    }

    LandscapePicture renderLandscape( const PlanetMap& map, PlanetType type, const LandscapeTextures& textures, std::uint32_t seed,
                                      int threads )
    {
        sThreads              = std::max( threads, 1 );
        const Recipe&  recipe = recipeOf( type );
        const Material ground( textures.mGround, recipe.mGround );
        const Material cover( textures.mCover, recipe.mCover );
        const Material rock( textures.mRock, recipe.mRock );
        const Material liquid( textures.mLiquid, recipe.mLiquid );
        const Relief   relief = reliefOf( map, type, seed );
        const Field&   height = relief.mHeight;
        const int      size   = height.mSize;

        // The light comes from the left of the picture.
        constexpr float kLightX = -0.8011F;
        constexpr float kLightY = -0.1803F;
        constexpr float kLightZ = 0.5708F;
        const float     run     = std::hypot( kLightX, kLightY );
        const Field     smooth  = blurred( height, 9.0F );
        Field           light( size );
        Field           slope( size );
        Field           hardShadow( size );
        inParallel( size, [ & ]( int y ) {
            for( int x = 0; x < size; ++x )
            {
                const float gradientX = ( height.at( std::min( x + 1, size - 1 ), y ) - height.at( std::max( x - 1, 0 ), y ) )
                                        / ( 2.0F * kSpacing );
                const float gradientY = ( height.at( x, std::min( y + 1, size - 1 ) ) - height.at( x, std::max( y - 1, 0 ) ) )
                                        / ( 2.0F * kSpacing );
                slope.at( x, y ) = std::hypot( gradientX, gradientY );
                light.at( x, y ) = std::clamp( ( -gradientX * kLightX - gradientY * kLightY + kLightZ )
                                               / std::sqrt( 1.0F + gradientX * gradientX + gradientY * gradientY ),
                                               0.0F, 1.0F )
                                   / kLightZ;
                float shadow = 0.0F;
                for( int i = 1; i < 70 && shadow < 1.0F; i += 2 )
                {
                    const float step   = static_cast<float>( i );
                    const float higher = height.between( static_cast<float>( x ) + kLightX / run * step,
                                                         static_cast<float>( y ) + kLightY / run * step );
                    shadow             = std::max( shadow,
                                                   std::clamp( ( higher - step * kSpacing * kLightZ / run - height.at( x, y ) ) / 4.0F, 0.0F, 1.0F ) );
                }
                hardShadow.at( x, y ) = shadow;
            }
        } );
        const Field shadows = blurred( hardShadow, 1.2F );
        const Field macro   = layeredNoise( size, 90, seed + 70, 4 );
        const Field grains  = layeredNoise( size, 6, seed + 80, 2 );
        const Field waves   = layeredNoise( size, 14, seed + 90, 3 );
        const Field glints  = layeredNoise( size, 7, seed + 95, 2 );
        const Field ridges  = layeredNoise( size, 24, seed + 60, 3 );
        const Field floes   = type == PlanetType::Ice ? layeredNoise( size, 40, seed + 30, 5 ) : Field( 2 );

        // The highest point near each tile, where the search for the visible ground starts.
        Field highest( map.mSize );
        for( int y = 0; y < size; ++y )
        {
            for( int x = 0; x < size; ++x )
                highest.at( x / kSamples, y / kSamples ) = std::max( highest.at( x / kSamples, y / kSamples ), height.at( x, y ) );
        }

        LandscapePicture picture;
        const float      extent = static_cast<float>( map.mSize ) * kTile;
        picture.mWidth          = static_cast<int>( extent * 2.0F * kTurn ) + 2 * kSideMargin;
        picture.mHeight         = static_cast<int>( extent * kTurn ) + 2 * kTopMargin;
        picture.mPixels.resize( static_cast<std::size_t>( picture.mWidth ) * static_cast<std::size_t>( picture.mHeight ) * 4 );
        picture.mMountainTiles.resize( picture.mPixels.size() / 4 );
        picture.mLiquid.resize( picture.mPixels.size() / 4 );
        inParallel( picture.mHeight, [ & ]( int py ) {
            for( int px = 0; px < picture.mWidth; ++px )
            {
                const float across = ( static_cast<float>( px ) - static_cast<float>( picture.mWidth ) * 0.5F ) * kTurn;
                const float down   = ( static_cast<float>( py ) - static_cast<float>( picture.mHeight ) * 0.5F ) / kTurn;
                const float baseU  = extent * 0.5F + across + down;
                const float baseV  = extent * 0.5F - across + down;
                if( std::hypot( baseU - extent * 0.5F, baseV - extent * 0.5F ) > extent * 0.5F + 120.0F )
                    continue;
                const int tileX = static_cast<int>( std::floor( baseU / kTile ) );
                const int tileY = static_cast<int>( std::floor( baseV / kTile ) );
                float     start = 0.0F;
                for( int offset = 0; offset < 16; ++offset )
                {
                    const int x = tileX + offset % 4 - 1;
                    const int y = tileY + offset / 4 - 1;
                    if( x >= 0 && y >= 0 && x < map.mSize && y < map.mSize )
                        start = std::max( start, highest.at( x, y ) );
                }
                // The line of sight is above the planet only between two heights: coming from the
                // front it enters there and leaves at the back.
                constexpr float kShift  = kSteepness / kTurn; // Per unit of height.
                const float     centreU = baseU - extent * 0.5F;
                const float     centreV = baseV - extent * 0.5F;
                const float     limit   = extent * 0.5F;
                const float     half    = ( centreU + centreV ) * 0.5F / kShift;
                const float square = half * half - ( centreU * centreU + centreV * centreV - limit * limit ) * 0.5F / ( kShift * kShift );
                if( square < 0.0F )
                    continue;
                const float entry  = std::sqrt( square ) - half;
                const float exit   = -std::sqrt( square ) - half;
                const float radius = static_cast<float>( map.mSize ) * 0.5F;

                // In front the ground ends in a cliff, which goes on below the surface.
                const float frontU = baseU + entry * kShift;
                const float frontV = baseV + entry * kShift;
                const float edge   = height.between( frontU / kSpacing, frontV / kSpacing );
                if( entry <= edge )
                {
                    const float normalU = ( frontU - extent * 0.5F ) / limit;
                    const float normalV = ( frontV - extent * 0.5F ) / limit;
                    const float facing  = std::clamp( ( normalU + normalV ) * kTurn, 0.0F, 1.0F );
                    const float along   = std::atan2( normalV, normalU ) * limit;
                    const float ragged  = std::clamp( ridges.between( frontU / kSpacing, frontV / kSpacing ), -1.0F, 1.0F );
                    const float depth   = ( kCliffDepth + 4.0F * ragged ) * std::sqrt( facing );
                    const float alpha   = std::clamp( entry + depth, 0.0F, 1.0F );
                    if( alpha <= 0.0F )
                        continue;
                    const float sunny = std::max( normalU * kLightX + normalV * kLightY, 0.0F );
                    const float lower = ramp( edge - entry, 0.0F, edge + depth );
                    Color       color = rock.at( along, entry * 2.2F, 1.4F ) * ( ( 0.55F + 0.55F * sunny ) * ( 1.0F - 0.6F * lower ) );
                    // Liquids run a little over the edge.
                    const float flowing = ramp( relief.mLiquid.between( frontU / kSpacing, frontV / kSpacing ), 0.485F, 0.515F )
                                          * ramp( entry, -6.0F - 2.0F * ragged, -3.0F );
                    if( flowing > 0.0F )
                    {
                        const Color flow = type == PlanetType::Thea || type == PlanetType::Ice
                                           ? mixed( recipe.mShallow, recipe.mDeep, 0.5F )
                                           : liquid.at( along, entry * 2.2F, 1.3F );
                        color            = mixed( color, flow * 0.75F, flowing );
                    }
                    writePixel( picture, px, py, color, alpha );
                    continue;
                }

                // From above until the line of sight meets the ground.
                const float lowest = std::max( exit, 0.0F );
                float       z      = std::min( std::ceil( start ), entry );
                while( z > lowest && height.between( ( baseU + z * kShift ) / kSpacing, ( baseV + z * kShift ) / kSpacing ) < z )
                    z -= 1.0F;
                z             = std::max( z, lowest );
                const float u = baseU + z * kShift;
                const float v = baseV + z * kShift;
                // Past the back edge there is only space; hollows in the ground are no holes.
                if( exit > 0.0F && height.between( u / kSpacing, v / kSpacing ) < z - 1.0F )
                    continue;
                const float distance = std::hypot( u - extent * 0.5F, v - extent * 0.5F ) / kTile;
                // Soft at the back; in front the cliff goes on.
                const float alpha = u + v > extent ? 1.0F : ramp( -distance, -radius, -( radius - 0.03F ) );
                if( alpha <= 0.0F )
                    continue;

                const float sx       = u / kSpacing;
                const float sy       = v / kSpacing;
                const float h        = height.between( sx, sy );
                const float wetness  = relief.mLiquid.between( sx, sy );
                const float mountain = relief.mMountain.between( sx, sy );
                const float depth    = relief.mDepth.between( sx, sy );
                const float steep    = slope.between( sx, sy );
                const float grain    = grains.between( sx, sy );
                const float shadow   = shadows.between( sx, sy );
                const float variety  = 1.0F + 0.07F * macro.between( sx, sy );
                const float wet      = ramp( wetness, 0.485F, 0.515F );

                Color color{};
                if( wet < 1.0F )
                {
                    color       = mixed( ground.layered( u, v, 1.15F ), cover.layered( u, v, 1.15F ),
                                         ramp( relief.mCover.between( sx, sy ) + grain * 0.05F, 0.44F, 0.56F ) );
                    float rocky = std::max( ramp( mountain + grain * 0.03F, 0.40F, 0.50F ) * ramp( steep, 0.18F, 0.6F ),
                                            ramp( steep, 0.75F, 1.25F ) * recipe.mCliffShare );
                    rocky       = std::max( rocky, ramp( mountain, 0.55F, 0.75F ) );
                    if( rocky > 0.0F )
                    {
                        // Steep faces get the texture from the side.
                        const Color face = rock.at( ( u + v ) * 0.5F, h * 2.2F + ( u - v ) * 0.25F, 1.4F ) * 0.55F
                                           + rock.layered( u, v, 0.9F ) * 0.45F;
                        color = mixed( color, face, rocky );
                    }
                    const float peak = ramp( h + grain * 4.0F, 36.0F, 50.0F ) * ramp( -steep, -1.5F, -0.5F ) * ramp( mountain, 0.5F, 0.7F )
                                       * recipe.mPeakShare;
                    color                  = mixed( color, recipe.mPeak, peak ) * variety;
                    const float covered    = std::clamp( ( smooth.between( sx, sy ) - h ) / 22.0F, 0.0F, 0.45F );
                    const float brightness = ( 0.50F + 0.58F * light.between( sx, sy ) * ( 1.0F - 0.62F * shadow ) ) * ( 1.0F - covered );
                    const float dark       = 1.0F - std::clamp( brightness, 0.0F, 1.0F );
                    color = color * Color{ brightness * 1.03F - dark * 0.02F, brightness + dark * 0.02F, brightness * 0.94F + dark * 0.10F };
                }

                const float wave  = waves.between( sx, sy );
                const float glint = glints.between( sx, sy );
                const bool  isDry = wetness < 0.5F;
                float       open  = wet; // Without ice floes.
                Color       water = mixed( recipe.mShallow, recipe.mDeep, depth );
                if( type == PlanetType::Vulcanic )
                {
                    const float crack = std::clamp( 1.0F - std::abs( wave + 0.4F * glint ) * 1.5F, 0.0F, 1.0F );
                    water             = liquid.at( u, v, 1.3F ) * ( 0.62F + 0.38F * ( 1.0F - depth ) )
                            + Color{ 255, 170, 50 } * ( crack * crack * 0.30F );
                    if( isDry )
                        color = color + Color{ 88, 30, 4 } * std::exp( -( 0.5F - wetness ) * 9.0F );
                }
                else if( type == PlanetType::Desert )
                {
                    water = liquid.layered( u, v, 1.15F ) * ( variety * ( 0.90F + 0.10F * depth ) );
                }
                else
                {
                    const auto  line = []( float value ) { return std::exp( -( value / 0.012F ) * ( value / 0.012F ) ); };
                    const float foam = line( wetness - 0.535F - 0.012F * wave ) + 0.45F * line( wetness - 0.60F - 0.02F * wave );
                    water            = water + Color{ 0.8F, 1.0F, 1.0F } * ( wave * 5.0F + std::clamp( glint - 1.1F, 0.0F, 2.0F ) * 22.0F )
                            + Color{ 70, 70, 70 } * foam;
                    if( isDry )
                        color = color * ( 1.0F - 0.28F * std::exp( -std::clamp( 0.49F - wetness, 0.0F, 1.0F ) * 30.0F ) );
                    if( type == PlanetType::Ice )
                    {
                        const float floe = std::clamp( ( wave * 0.5F + floes.between( sx, sy ) - 0.55F ) * 6.0F, 0.0F, 1.0F )
                                           * ( 1.0F - 0.4F * depth );
                        water = mixed( water, liquid.at( u, v, 0.8F ), floe );
                        open *= 1.0F - floe;
                    }
                }
                color = mixed( color, water * ( 1.0F - 0.35F * shadow ), wet ) * ( 1.0F - 0.35F * ramp( distance, radius - 3.0F, radius ) );

                writePixel( picture, px, py, color, alpha );

                picture.mLiquid[ static_cast<std::size_t>( py * picture.mWidth + px ) ] = static_cast<std::uint8_t>( open * 255.0F );

                // The foot and the level ground of special sites cover nothing.
                constexpr float kLowestMountain = 13.0F;
                const int       groundX         = std::clamp( static_cast<int>( u / kTile ), 0, map.mSize - 1 );
                const int       groundY         = std::clamp( static_cast<int>( v / kTile ), 0, map.mSize - 1 );
                if( h > kLowestMountain && terrainOf( map, groundX, groundY ) == Terrain::Mountain )
                {
                    picture.mMountainTiles[ static_cast<std::size_t>( py * picture.mWidth + px ) ] = static_cast<std::uint16_t>(
                    groundY * map.mSize + groundX + 1 );
                }
            }
        } );
        return picture;
    }

} // namespace gm
