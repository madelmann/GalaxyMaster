// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "navigation/Movement.hpp"

namespace gm::navigation
{

    void updateShip( Ship& ship, double deltaSeconds )
    {
        if( !ship.hasDestination || deltaSeconds <= 0.0 )
            return;

        const Vec2   delta     = ship.destination - ship.position;
        const double remaining = std::hypot( delta.x, delta.y );
        if( remaining < 1.0 )
        {
            ship.position       = ship.destination;
            ship.hasDestination = false;
            return;
        }

        const double travel = std::min( ship.speed * deltaSeconds, remaining );
        ship.position += delta * ( travel / remaining );
    }

} // namespace gm::navigation
