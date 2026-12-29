#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // Everyone sees this far beyond the rim of their own planets. It stays below the
    // smallest gap between planets, so a homeworld alone reveals no other planet.
    inline constexpr double kPlanetSightMargin = 40.0;

    // Empty map covering -halfExtent to +halfExtent in both directions.
    ExploredMap createExploredMap( const Vec2& halfExtent );
    // Uncovers the area and discovers every planet that reaches well into it.
    void explore( Faction& faction, const std::vector<Planet>& planets, const Vec2& position, double range );
    bool hasDiscovered( const Faction& faction, std::uint32_t planetId );
    bool isExplored( const ExploredMap& map, int cellX, int cellY );
    // Centre of the closest cell that has not been seen, or nothing if all have.
    std::optional<Vec2> nearestUnexplored( const ExploredMap& map, const Vec2& position );

} // namespace gm
