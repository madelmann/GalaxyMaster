// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "core/WorldRules.hpp"
#include "render/ShipGroups.hpp"

namespace gm
{
    namespace
    {

        // The strongest ships represent a group, so that an armed group looks like one.
        int rank( const Ship& ship )
        {
            switch( ship.mType )
            {
                case ShipType::Battleship: return 0;
                case ShipType::Destroyer: return 1;
                case ShipType::Bomber: return 2;
                case ShipType::Fighter: return 3;
                case ShipType::ColonyShip: return 4;
                case ShipType::Scout: return 5;
            }
            return 6;
        }

    } // namespace

    std::vector<ShipGroup> shipGroups( const WorldState& world, const Camera& camera )
    {
        std::vector<const Ship*> ships;
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            if( ship.mFactionId == world.mLocalFactionId || WorldRules::isInSight( world, world.mLocalFactionId, ship.mPosition ) )
                ships.push_back( &ship );
        }
        // The map has no fixed order, but groups should not change from frame to frame.
        std::sort( ships.begin(), ships.end(),
                   []( const Ship* a, const Ship* b ) { return rank( *a ) != rank( *b ) ? rank( *a ) < rank( *b ) : a->mId < b->mId; } );

        std::vector<ShipGroup> groups;
        for( const Ship* ship : ships )
        {
            const auto group = std::find_if( groups.begin(), groups.end(), [ & ]( const ShipGroup& candidate ) {
                const Ship& shown = *candidate.mShips.front();
                return !camera.allowsBuildingPlacement() && shown.mFactionId == ship->mFactionId
                       && std::hypot( shown.mPosition.mX - ship->mPosition.mX, shown.mPosition.mY - ship->mPosition.mY ) * camera.mZoom
                          < camera.shipScreenSize( shown );
            } );
            if( group == groups.end() )
                groups.push_back( { { ship } } );
            else
                group->mShips.push_back( ship );
        }
        return groups;
    }

} // namespace gm
