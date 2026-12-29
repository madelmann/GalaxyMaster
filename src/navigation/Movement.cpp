// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "navigation/Movement.hpp"

namespace gm::navigation
{

    void updateShip( Ship& ship, double deltaSeconds )
    {
        if( !ship.mHasDestination || deltaSeconds <= 0.0 )
            return;

        const Vec2   delta     = ship.mDestination - ship.mPosition;
        const double remaining = std::hypot( delta.mX, delta.mY );
        if( remaining < 1.0 )
        {
            ship.mPosition       = ship.mDestination;
            ship.mHasDestination = false;
            return;
        }

        ship.mHeading       = delta * ( 1.0 / remaining );
        const double travel = std::min( ship.mSpeed * deltaSeconds, remaining );
        ship.mPosition += delta * ( travel / remaining );
    }

} // namespace gm::navigation
