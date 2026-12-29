// library includes
#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

// project includes
#include "world/Galaxy.hpp"

namespace gm
{
    static_assert( static_cast<std::size_t>( PlanetType::Ice ) + 1 == kPlanetBiomeCount );

    Planet* Galaxy::findPlanet( std::uint32_t id )
    {
        const auto it = std::find_if( mPlanets.begin(), mPlanets.end(), [ id ]( const Planet& p ) { return p.mId == id; } );
        return it == mPlanets.end() ? nullptr : &*it;
    }

    const Planet* Galaxy::findPlanet( std::uint32_t id ) const
    {
        const auto it = std::find_if( mPlanets.begin(), mPlanets.end(), [ id ]( const Planet& p ) { return p.mId == id; } );
        return it == mPlanets.end() ? nullptr : &*it;
    }

    bool Galaxy::generate( const GalaxyGenerationConfig& config, std::string& error )
    {
        mPlanets.clear();
        if( config.mHalfWidth <= 0.0 || config.mHalfHeight <= 0.0 || config.mMinimumRadius <= 0.0
            || config.mMaximumRadius < config.mMinimumRadius || config.mHomeworldExclusionRadius < 0.0 || config.mMinimumPlanetGap < 0.0 )
        {
            error = "Invalid galaxy generation settings.";
            return false;
        }

        std::mt19937                           rng( config.mSeed );
        std::uniform_real_distribution<double> xDist( -config.mHalfWidth, config.mHalfWidth );
        std::uniform_real_distribution<double> yDist( -config.mHalfHeight, config.mHalfHeight );
        std::uniform_real_distribution<double> radiusDist( config.mMinimumRadius, config.mMaximumRadius );
        std::uniform_int_distribution<int>     planetProductionDist( 5, 20 );

        std::size_t requestedPlanetCount = 1;
        for( std::size_t count : config.mAdditionalPlanetsByBiome )
            requestedPlanetCount += count;
        mPlanets.reserve( requestedPlanetCount );

        Planet homeworld;
        homeworld.mId          = 1;
        homeworld.mPosition    = { 0.0, 0.0 };
        homeworld.mType        = PlanetType::Thea;
        homeworld.mRadius      = kHomeworldRadius;
        homeworld.mIsHomeworld = true;
        homeworld.mBaseEnergy  = kHomeworldBaseEnergy;
        mPlanets.push_back( homeworld );

        std::vector<PlanetType> additionalTypes;
        additionalTypes.reserve( requestedPlanetCount - 1 );
        for( std::size_t biomeIndex = 0; biomeIndex < config.mAdditionalPlanetsByBiome.size(); ++biomeIndex )
        {
            const PlanetType type = static_cast<PlanetType>( biomeIndex );
            additionalTypes.insert( additionalTypes.end(), config.mAdditionalPlanetsByBiome[ biomeIndex ], type );
        }
        std::shuffle( additionalTypes.begin(), additionalTypes.end(), rng );

        constexpr int kMaxPlacementAttempts = 10000;
        for( PlanetType type : additionalTypes )
        {
            bool placed = false;
            for( int attempt = 0; attempt < kMaxPlacementAttempts && !placed; ++attempt )
            {
                Planet planet;
                planet.mId       = static_cast<std::uint32_t>( mPlanets.size() + 1 );
                planet.mPosition = { xDist( rng ), yDist( rng ) };
                planet.mRadius   = radiusDist( rng );
                planet.mType     = type;
                // Richness ranges from 80% to 140%, energy from 5 to 20.
                planet.mIndustryRichness = 0.6 + planetProductionDist( rng ) * 0.04;
                planet.mBaseEnergy       = planetProductionDist( rng );
                planet.mResearchRichness = 0.6 + planetProductionDist( rng ) * 0.04;

                if( std::hypot( planet.mPosition.mX, planet.mPosition.mY ) < config.mHomeworldExclusionRadius )
                {
                    continue;
                }
                const bool overlaps = std::any_of( mPlanets.begin(), mPlanets.end(), [ & ]( const Planet& other ) {
                    const double requiredDistance = planet.mRadius + other.mRadius + config.mMinimumPlanetGap;
                    return std::hypot( planet.mPosition.mX - other.mPosition.mX, planet.mPosition.mY - other.mPosition.mY )
                           < requiredDistance;
                } );
                if( overlaps )
                    continue;

                mPlanets.push_back( planet );
                placed = true;
            }
            if( !placed )
            {
                error = "Could not place all planets with the requested spacing. Reduce biome counts or spacing.";
                mPlanets.clear();
                return false;
            }
        }

        error.clear();
        return true;
    }

    void Galaxy::restore( std::vector<Planet> planets )
    {
        mPlanets = std::move( planets );
    }

} // namespace gm
