// library includes
#include <algorithm>
#include <vector>

// project includes
#include "ui/ViewLimits.hpp"
#include "world/Technologies.hpp"

namespace gm
{
    namespace
    {

        // Of the galaxy's width and height, before the galaxy view is open.
        constexpr double kNearbyShare = 0.4;

    } // namespace

    int farthestZoomLevel( const WorldState& world, std::uint32_t factionId )
    {
        const Faction* faction = world.findFaction( factionId );
        if( !faction || !hasGalaxyMap( world, factionId ) )
            return 2;
        return hasTechnology( *faction, Technology::DeepSpaceReconnaissance ) ? 0 : 1;
    }

    bool hasGalaxyMap( const WorldState& world, std::uint32_t factionId )
    {
        const Faction* faction = world.findFaction( factionId );
        if( !faction )
            return false;
        const std::vector<std::uint32_t>& discovered = faction->mDiscoveredPlanetIds;
        if( std::any_of( discovered.begin(), discovered.end(),
                         [ faction ]( std::uint32_t planetId ) { return planetId != faction->mHomeworldId; } ) )
            return true;
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::any_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
            return planet.mOwnerFactionId == factionId
                   && ( world.hasBuilding( planet.mId, BuildingType::Starport )
                        || world.hasBuilding( planet.mId, BuildingType::LargeStarport ) );
        } );
    }

    ViewArea viewArea( const WorldState& world, std::uint32_t factionId )
    {
        const Vec2&    galaxy    = world.mHalfExtent;
        const Faction* faction   = world.findFaction( factionId );
        const Planet*  homeworld = faction ? world.findPlanet( faction->mHomeworldId ) : nullptr;
        if( !homeworld || farthestZoomLevel( world, factionId ) == 0 )
            return { {}, galaxy };
        const Vec2 half = galaxy * kNearbyShare;
        const Vec2 room = galaxy - half;
        return { { std::clamp( homeworld->mPosition.mX, -room.mX, room.mX ), std::clamp( homeworld->mPosition.mY, -room.mY, room.mY ) },
                 half };
    }

} // namespace gm
