// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <random>

// project includes
#include "render/LiquidMotion.hpp"

namespace gm
{
    namespace
    {

        constexpr int   kPhases   = 4096; // Steps of a full turn.
        constexpr float kFullTurn = 6.28318530718F;

        // Whole numbers per picture and per series let both start over without a seam.
        struct Wave
        {
            int mAcross{ 0 };
            int mDown{ 0 };
            int mTurns{ 0 };
            int mPhase{ 0 };
        };

        // Between the fewest and the most waves per picture. The directions differ by up to this
        // part of a full turn.
        std::vector<Wave> randomWaves( int count, float fewest, float most, int turns, float spread, std::uint32_t seed )
        {
            // Only the plain numbers of the generator are the same with every compiler.
            std::mt19937 random( seed );
            const auto   share = [ &random ] { return static_cast<float>( random() % 10000U ) / 10000.0F; };

            std::vector<Wave> waves;
            for( int i = 0; i < count; ++i )
            {
                const float number    = fewest + ( most - fewest ) * share();
                const float direction = share() * spread * kFullTurn;
                Wave        wave;
                wave.mAcross = static_cast<int>( std::lround( std::cos( direction ) * number ) );
                wave.mDown   = static_cast<int>( std::lround( std::sin( direction ) * number ) );
                wave.mTurns  = 1 + static_cast<int>( share() * static_cast<float>( turns ) );
                wave.mPhase  = static_cast<int>( share() * static_cast<float>( kPhases ) );
                waves.push_back( wave );
            }
            return waves;
        }

        // The sum of all waves, with a spread of about 1.
        std::vector<float> heights( const std::vector<Wave>& waves, int frame )
        {
            static const std::array<float, kPhases> kSines = [] {
                std::array<float, kPhases> sines{};
                for( int i = 0; i < kPhases; ++i )
                    sines[ static_cast<std::size_t>( i ) ] = std::sin( static_cast<float>( i ) * kFullTurn / kPhases );
                return sines;
            }();
            constexpr int      kSize = LiquidMotion::kSize;
            std::vector<float> result( static_cast<std::size_t>( kSize ) * kSize );
            const float        scale = std::sqrt( 2.0F / static_cast<float>( waves.size() ) );
            for( const Wave& wave : waves )
            {
                const int start = wave.mPhase + wave.mTurns * frame * ( kPhases / LiquidMotion::kFrames );
                for( int y = 0; y < kSize; ++y )
                {
                    for( int x = 0; x < kSize; ++x )
                    {
                        const int phase = start + ( wave.mAcross * x + wave.mDown * y ) * ( kPhases / kSize );
                        result[ static_cast<std::size_t>( y * kSize + x ) ] += kSines[ static_cast<std::size_t>( phase & ( kPhases - 1 ) ) ]
                                                                               * scale;
                    }
                }
            }
            return result;
        }

        float lavaLight( float height, float wide )
        {
            return std::clamp( ( height * 0.8F + wide * 0.5F - 0.2F ) * 0.9F, 0.0F, 1.0F );
        }

        // Short crests that gather in some places.
        float waterLight( float height, float wide )
        {
            const float crest = std::clamp( ( height - 0.9F ) / 1.6F, 0.0F, 1.0F );
            return crest * std::clamp( 0.6F + wide * 0.4F, 0.0F, 1.0F );
        }

    } // namespace

    LiquidGrid liquidGrid( const LandscapePicture& picture )
    {
        LiquidGrid grid;
        grid.mPictureWidth  = picture.mWidth;
        grid.mPictureHeight = picture.mHeight;
        grid.mColumns       = picture.mWidth / LiquidGrid::kCellWidth + 1;
        grid.mRows          = picture.mHeight / LiquidGrid::kCellHeight + 1;
        grid.mStrength.assign( static_cast<std::size_t>( grid.mColumns ) * static_cast<std::size_t>( grid.mRows ), 255 );
        for( int y = 0; y < picture.mHeight; ++y )
        {
            for( int x = 0; x < picture.mWidth; ++x )
            {
                // Each pixel limits the corners of its cell.
                const std::uint8_t liquid = picture.mLiquid[ static_cast<std::size_t>( y * picture.mWidth + x ) ];
                for( int corner = 0; liquid < 255 && corner < 4; ++corner )
                {
                    const int column = x / LiquidGrid::kCellWidth + corner % 2;
                    const int row    = y / LiquidGrid::kCellHeight + corner / 2;
                    if( column >= grid.mColumns || row >= grid.mRows )
                        continue;
                    std::uint8_t& strength = grid.mStrength[ static_cast<std::size_t>( row * grid.mColumns + column ) ];
                    strength               = std::min( strength, liquid );
                }
            }
        }
        if( std::ranges::all_of( grid.mStrength, []( int strength ) { return strength == 0; } ) )
            grid.mStrength.clear();
        return grid;
    }

    LiquidMotion liquidMotion( PlanetType type )
    {
        // Quicksand stands still.
        if( type == PlanetType::Desert )
            return {};
        const bool              isLava = type == PlanetType::Vulcanic;
        const std::vector<Wave> fine   = isLava ? randomWaves( 20, 4.0F, 10.0F, 2, 1.0F, 11 ) : randomWaves( 36, 9.0F, 26.0F, 4, 0.3F, 7 );
        const std::vector<Wave> wide   = randomWaves( 8, 1.0F, 3.5F, 1, 1.0F, 23 );

        LiquidMotion motion;
        motion.mDrift    = isLava ? 14.0F : 0.0F;
        motion.mExtent   = isLava ? 640.0F : 560.0F;
        motion.mSeconds  = isLava ? 20.0F : 14.0F;
        motion.mStrength = isLava ? 0.6F : 0.42F;
        for( int frame = 0; frame < LiquidMotion::kFrames; ++frame )
        {
            const std::vector<float>   height = heights( fine, frame );
            const std::vector<float>   places = heights( wide, frame );
            std::vector<std::uint8_t>& pixels = motion.mPictures.emplace_back( height.size() * 4, static_cast<std::uint8_t>( 255 ) );
            for( std::size_t i = 0; i < height.size(); ++i )
            {
                const float light   = isLava ? lavaLight( height[ i ], places[ i ] ) : waterLight( height[ i ], places[ i ] );
                pixels[ i * 4 + 3 ] = static_cast<std::uint8_t>( light * 255.0F );
            }
        }
        return motion;
    }

} // namespace gm
