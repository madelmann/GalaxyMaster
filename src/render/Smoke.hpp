#pragma once

// library includes
#include <cstdint>
#include <vector>

namespace gm
{

    // One cloud of a smoke column. Only a picture; the match does not know about it.
    struct SmokePuff
    {
        double mX{ 0.0 };       // From the source, in widths of what is smoking.
        double mY{ 0.0 };       // Negative is up.
        double mRadius{ 0.0 };  // In the same unit.
        double mOpacity{ 0.0 }; // 0 to 1.
    };

    // How thick the smoke of a building is that has lost this share of its hit points; 0
    // for none.
    double damageSmoke( double damageShare );
    // The clouds above one source at this time. The same arguments give the same clouds,
    // and different seeds make columns look different.
    std::vector<SmokePuff> smokePuffs( std::uint32_t seed, double seconds, double strength );

} // namespace gm
