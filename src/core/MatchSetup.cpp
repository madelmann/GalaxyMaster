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
            std::size_t planetsPerBiome;
            double      halfWidth;
            double      halfHeight;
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

    std::size_t planetCount( GalaxySize size )
    {
        // The first homeworld comes in addition to the planets per biome.
        return galaxyDimensions( size ).planetsPerBiome * kPlanetBiomeCount + 1;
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

    MatchSetup createMatchSetup( const MatchOptions& options )
    {
        const GalaxyDimensions dimensions = galaxyDimensions( options.galaxySize );
        MatchSetup             setup;
        setup.galaxy.seed = options.galaxySeed;
        setup.galaxy.additionalPlanetsByBiome.fill( dimensions.planetsPerBiome );
        setup.galaxy.halfWidth           = dimensions.halfWidth;
        setup.galaxy.halfHeight          = dimensions.halfHeight;
        setup.localFactionId             = 1;
        setup.revealGalaxyToLocalFaction = true;

        // The player comes first and starts in the centre. Each opponent gets a
        // species with a different home biome.
        const int factionCount = 1 + std::clamp( options.opponents, 0, kMaxOpponents );
        for( int index = 0; index < factionCount; ++index )
        {
            const auto type = static_cast<PlanetType>(
            ( static_cast<std::size_t>( options.homeworldType ) + static_cast<std::size_t>( index ) ) % kPlanetBiomeCount );
            MatchFactionSetup faction;
            faction.id                = static_cast<std::uint32_t>( index + 1 );
            faction.name              = std::string( planetTypeName( type ) ) + " Union";
            faction.species           = { planetTypeName( type ), type };
            faction.homeworldId       = index == 0 ? 1 : 0;
            faction.startingResources = { creditAmount( options.startingCredits ) };
            faction.controlledByAI    = index != 0;
            setup.factions.push_back( faction );
        }
        return setup;
    }

} // namespace gm
