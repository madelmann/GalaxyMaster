// library includes
#include <cmath>
#include <numbers>

// project includes
#include "render/EngineTrail.hpp"
#include "render/ShipHeading.hpp"

namespace gm
{

    std::vector<EngineGlow> engineTrail( const Vec2& heading, std::uint32_t seed, double seconds )
    {
        constexpr int    kSpots  = 6;
        constexpr double kStern  = 0.36; // From the middle of the ship.
        constexpr double kLength = 0.5;
        // Along the direction that the picture shows, so that both always line up.
        constexpr double kStep  = 2.0 * std::numbers::pi / kShipHeadings;
        const double     course = std::round( std::atan2( heading.mX, -heading.mY ) / kStep ) * kStep;
        const Vec2       back{ -std::sin( course ), std::cos( course ) };
        const double     flicker = 0.85 + 0.15 * std::sin( seconds * 23.0 + seed * 1.7 );

        std::vector<EngineGlow> glows;
        glows.reserve( kSpots );
        for( int i = 0; i < kSpots; ++i )
        {
            const double share    = static_cast<double>( i ) / kSpots; // 0 at the stern.
            const double distance = kStern + kLength * share * flicker;
            glows.push_back( { back.mX * distance, back.mY * distance, 0.17 * ( 1.0 - 0.7 * share ), 0.9 * ( 1.0 - share ) * flicker } );
        }
        return glows;
    }

} // namespace gm
