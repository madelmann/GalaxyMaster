// library includes
#include <algorithm>
#include <cmath>
#include <random>

// project includes
#include "world/Galaxy.hpp"

namespace gm
{
    static_assert( static_cast<std::size_t>( PlanetType::Ice ) + 1 == kPlanetBiomeCount );

    bool Galaxy::generate( const GalaxyGenerationConfig& config, std::string& error )
    {
        planets_.clear();
        if( config.halfWidth <= 0.0 || config.halfHeight <= 0.0 || config.minimumRadius <= 0.0
            || config.maximumRadius < config.minimumRadius || config.homeworldExclusionRadius < 0.0 || config.minimumPlanetGap < 0.0 )
        {
            error = "Invalid galaxy generation settings.";
            return false;
        }

        std::mt19937                           rng( config.seed );
        std::uniform_real_distribution<double> xDist( -config.halfWidth, config.halfWidth );
        std::uniform_real_distribution<double> yDist( -config.halfHeight, config.halfHeight );
        std::uniform_real_distribution<double> radiusDist( config.minimumRadius, config.maximumRadius );
        std::uniform_int_distribution<int>     planetProductionDist( 5, 20 );

        std::size_t requestedPlanetCount = 1;
        for( std::size_t count : config.additionalPlanetsByBiome )
            requestedPlanetCount += count;
        planets_.reserve( requestedPlanetCount );

        Planet homeworld;
        homeworld.id          = 1;
        homeworld.position    = { 0.0, 0.0 };
        homeworld.type        = PlanetType::Thea;
        homeworld.radius      = kHomeworldRadius;
        homeworld.isHomeworld = true;
        homeworld.baseEnergy  = kHomeworldBaseEnergy;
        planets_.push_back( homeworld );

        std::vector<PlanetType> additionalTypes;
        additionalTypes.reserve( requestedPlanetCount - 1 );
        for( std::size_t biomeIndex = 0; biomeIndex < config.additionalPlanetsByBiome.size(); ++biomeIndex )
        {
            const PlanetType type = static_cast<PlanetType>( biomeIndex );
            additionalTypes.insert( additionalTypes.end(), config.additionalPlanetsByBiome[ biomeIndex ], type );
        }
        std::shuffle( additionalTypes.begin(), additionalTypes.end(), rng );

        constexpr int kMaxPlacementAttempts = 10000;
        for( PlanetType type : additionalTypes )
        {
            bool placed = false;
            for( int attempt = 0; attempt < kMaxPlacementAttempts && !placed; ++attempt )
            {
                Planet planet;
                planet.id       = static_cast<std::uint32_t>( planets_.size() + 1 );
                planet.position = { xDist( rng ), yDist( rng ) };
                planet.radius   = radiusDist( rng );
                planet.type     = type;
                // Richness ranges from 80% to 140%, energy from 5 to 20.
                planet.industryRichness = 0.6 + planetProductionDist( rng ) * 0.04;
                planet.baseEnergy       = planetProductionDist( rng );
                planet.researchRichness = 0.6 + planetProductionDist( rng ) * 0.04;

                if( std::hypot( planet.position.x, planet.position.y ) < config.homeworldExclusionRadius )
                {
                    continue;
                }
                const bool overlaps = std::any_of( planets_.begin(), planets_.end(), [ & ]( const Planet& other ) {
                    const double requiredDistance = planet.radius + other.radius + config.minimumPlanetGap;
                    return std::hypot( planet.position.x - other.position.x, planet.position.y - other.position.y ) < requiredDistance;
                } );
                if( overlaps )
                    continue;

                planets_.push_back( planet );
                placed = true;
            }
            if( !placed )
            {
                error = "Could not place all planets with the requested spacing. Reduce biome counts or spacing.";
                planets_.clear();
                return false;
            }
        }

        error.clear();
        return true;
    }

    Planet* Galaxy::findPlanet( std::uint32_t id )
    {
        const auto it = std::find_if( planets_.begin(), planets_.end(), [ id ]( const Planet& p ) { return p.id == id; } );
        return it == planets_.end() ? nullptr : &*it;
    }

    const Planet* Galaxy::findPlanet( std::uint32_t id ) const
    {
        const auto it = std::find_if( planets_.begin(), planets_.end(), [ id ]( const Planet& p ) { return p.id == id; } );
        return it == planets_.end() ? nullptr : &*it;
    }

} // namespace gm
