// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "core/MatchSetup.hpp"

namespace gm
{
    namespace
    {

        // The bounds grow with the number of planets, so the distances stay similar.
        struct GalaxyDimensions
        {
            std::size_t mPlanetsPerBiome;
            double      mHalfWidth;
            double      mHalfHeight;
        };

        GalaxyDimensions galaxyDimensions( GalaxySize size )
        {
            switch( size )
            {
                case GalaxySize::Small: return { 4, 430.0, 250.0 };
                // With its margin about twice as wide as high, like the view between the bars of a
                // widescreen display, so that it fits there as a whole.
                case GalaxySize::Medium: return { 8, 618.0, 276.0 };
                case GalaxySize::Large: return { 14, 948.0, 552.0 };
            }
            return { 8, 618.0, 276.0 };
        }

        // Deals the profiles so that three opponents get three different ones.
        AIProfile mixedProfile( std::uint32_t seed, int index )
        {
            const int first = static_cast<int>( seed % kOpponentProfileCount );
            const int step  = seed / kOpponentProfileCount % 2 == 0 ? 1 : kOpponentProfileCount - 1;
            return static_cast<AIProfile>( ( first + step * index ) % kOpponentProfileCount );
        }

        // From 0 to 1. It is mixed from the seed by hand, because the standard distributions
        // differ between compilers.
        double rolledShare( std::uint32_t seed, int index )
        {
            std::uint32_t mixed = seed * 2654435761U + static_cast<std::uint32_t>( index ) * 40503U;
            mixed               = ( mixed ^ ( mixed >> 16U ) ) * 73244475U;
            mixed ^= mixed >> 16U;
            return static_cast<double>( mixed % 1001U ) / 1000.0;
        }

        // A value from the range of the profile.
        double rolledAggression( std::uint32_t seed, int index, AIProfile profile )
        {
            const double share = rolledShare( seed, index );
            switch( profile )
            {
                case AIProfile::Settler: return 0.3 * share;
                case AIProfile::Defender: return 0.6 * share;
                case AIProfile::Conqueror: return 0.5 + 0.5 * share;
                case AIProfile::Neutral: break;
            }
            return 0.0;
        }

    } // namespace

    MatchSetup createMatchSetup( const MatchOptions& options )
    {
        const GalaxyDimensions dimensions = galaxyDimensions( options.mGalaxySize );
        MatchSetup             setup;
        setup.mGalaxy.mSeed = options.mGalaxySeed;
        setup.mGalaxy.mAdditionalPlanetsByBiome.fill( dimensions.mPlanetsPerBiome );
        setup.mGalaxy.mHalfWidth  = dimensions.mHalfWidth;
        setup.mGalaxy.mHalfHeight = dimensions.mHalfHeight;
        setup.mLocalFactionId     = 1;

        // The player comes first and starts in the centre. Each opponent gets a
        // species with a different home biome.
        const int factionCount = 1 + std::clamp( options.mOpponents, 0, kMaxOpponents );
        for( int index = 0; index < factionCount; ++index )
        {
            const auto type = static_cast<PlanetType>(
            ( static_cast<std::size_t>( options.mHomeworldType ) + static_cast<std::size_t>( index ) ) % kPlanetBiomeCount );
            MatchFactionSetup faction;
            faction.mId                = static_cast<std::uint32_t>( index + 1 );
            faction.mName              = std::string( planetTypeName( type ) ) + " Union";
            faction.mSpecies           = { planetTypeName( type ), type };
            faction.mHomeworldId       = index == 0 ? 1 : 0;
            faction.mStartingResources = { creditAmount( options.mStartingCredits ) };
            faction.mControlledByAI    = index != 0;
            faction.mProfile           = options.mOpponentProfile.value_or( mixedProfile( options.mGalaxySeed, index ) );
            faction.mDifficulty        = options.mDifficulty;
            faction.mAggression        = rolledAggression( options.mGalaxySeed, index, faction.mProfile );
            setup.mFactions.push_back( faction );
        }
        // They come last, so that they take what the homeworlds leave.
        for( int index = 0; index < neutralPlanetCount( options.mGalaxySize ); ++index )
        {
            MatchFactionSetup faction;
            faction.mId                 = static_cast<std::uint32_t>( factionCount + index + 1 );
            faction.mStartingResources  = { creditAmount( options.mStartingCredits ) };
            faction.mControlledByAI     = true;
            faction.mProfile            = AIProfile::Neutral;
            faction.mIsNeutral          = true;
            faction.mDevelopmentSeconds = std::lerp( kFastestDevelopmentSeconds, kSlowestDevelopmentSeconds,
                                                     rolledShare( options.mGalaxySeed, factionCount + index ) );
            setup.mFactions.push_back( faction );
        }
        return setup;
    }

    double creditAmount( StartingCredits credits )
    {
        switch( credits )
        {
            case StartingCredits::Low: return 500.0;
            case StartingCredits::Normal: return 1000.0;
            case StartingCredits::High: return 2500.0;
        }
        return 1000.0;
    }

    int neutralPlanetCount( GalaxySize size )
    {
        switch( size )
        {
            case GalaxySize::Small: return 2;
            case GalaxySize::Medium: return 3;
            case GalaxySize::Large: return 5;
        }
        return 3;
    }

    std::size_t planetCount( GalaxySize size )
    {
        // The first homeworld comes in addition to the planets per biome.
        return galaxyDimensions( size ).mPlanetsPerBiome * kPlanetBiomeCount + 1;
    }

} // namespace gm
