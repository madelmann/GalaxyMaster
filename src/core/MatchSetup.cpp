// library includes
#include <algorithm>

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
                case GalaxySize::Medium: return { 8, 600.0, 350.0 };
                case GalaxySize::Large: return { 14, 790.0, 460.0 };
            }
            return { 8, 600.0, 350.0 };
        }

    } // namespace

    MatchSetup createMatchSetup( const MatchOptions& options )
    {
        const GalaxyDimensions dimensions = galaxyDimensions( options.mGalaxySize );
        MatchSetup             setup;
        setup.mGalaxy.mSeed = options.mGalaxySeed;
        setup.mGalaxy.mAdditionalPlanetsByBiome.fill( dimensions.mPlanetsPerBiome );
        setup.mGalaxy.mHalfWidth          = dimensions.mHalfWidth;
        setup.mGalaxy.mHalfHeight         = dimensions.mHalfHeight;
        setup.mLocalFactionId             = 1;
        setup.mRevealGalaxyToLocalFaction = true;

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

    std::size_t planetCount( GalaxySize size )
    {
        // The first homeworld comes in addition to the planets per biome.
        return galaxyDimensions( size ).mPlanetsPerBiome * kPlanetBiomeCount + 1;
    }

} // namespace gm
