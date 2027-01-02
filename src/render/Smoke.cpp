// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "render/Smoke.hpp"

namespace gm
{
    namespace
    {

        constexpr double kLeastDamage = 0.25; // Lighter damage does not smoke.
        constexpr int    kPuffs       = 14;
        constexpr double kRiseSeconds = 4.0; // From the source until it has gone.

        // The same number between 0 and 1 for the same seed and index.
        double randomShare( std::uint32_t seed, std::uint32_t index )
        {
            std::uint32_t value = seed + index * 0x9E3779B9U;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            return static_cast<double>( ( value ^ ( value >> 16U ) ) & 0xFFFFU ) / 65535.0;
        }

    } // namespace

    double damageSmoke( double damageShare )
    {
        return damageShare < kLeastDamage ? 0.0 : std::min( damageShare, 1.0 );
    }

    std::vector<SmokePuff> smokePuffs( std::uint32_t seed, double seconds, double strength )
    {
        std::vector<SmokePuff> puffs;
        if( strength <= 0.0 )
            return puffs;
        puffs.reserve( kPuffs );
        const double start = randomShare( seed, 0 );
        for( int i = 0; i < kPuffs; ++i )
        {
            // The clouds follow each other evenly and start again at the source.
            const double time = seconds / kRiseSeconds + start + static_cast<double>( i ) / kPuffs;
            const double age  = time - std::floor( time );
            // A new cloud takes a slightly different way.
            const auto   round = static_cast<std::uint32_t>( std::floor( time ) ) * kPuffs + static_cast<std::uint32_t>( i ) + 1U;
            const double sway  = randomShare( seed, round * 2U ) - 0.5;
            SmokePuff    puff;
            puff.mX       = sway * 0.35 * age + 0.3 * age * age; // A light wind to the right.
            puff.mY       = -( 0.9 + 0.5 * strength ) * age;
            puff.mRadius  = ( 0.13 + 0.25 * age ) * ( 0.7 + 0.5 * strength ) * ( 0.8 + 0.4 * randomShare( seed, round * 2U + 1U ) );
            puff.mOpacity = std::min( age * 6.0, 1.0 ) * ( 1.0 - age * age ) * ( 0.65 + 0.35 * strength );
            puffs.push_back( puff );
        }
        return puffs;
    }

} // namespace gm
