// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "ui/QuickSelection.hpp"

namespace gm
{

    std::optional<Vec2> centralShipPosition( const WorldState& world, const std::vector<std::uint32_t>& shipIds )
    {
        std::vector<Vec2> positions;
        Vec2              sum{};
        for( const std::uint32_t shipId : shipIds )
        {
            if( const Ship* ship = world.findShip( shipId ) )
            {
                positions.push_back( ship->mPosition );
                sum = sum + ship->mPosition;
            }
        }
        if( positions.empty() )
            return std::nullopt;
        const Vec2 centre = sum * ( 1.0 / static_cast<double>( positions.size() ) );
        const auto distance = [ &centre ]( const Vec2& position ) { return std::hypot( position.mX - centre.mX, position.mY - centre.mY ); };
        return *std::min_element( positions.begin(), positions.end(),
                                  [ & ]( const Vec2& a, const Vec2& b ) { return distance( a ) < distance( b ); } );
    }

    std::string StoredGroups::label( const std::vector<const Ship*>& ships ) const
    {
        std::string text;
        for( std::size_t key = 1; key <= mGroups.size(); ++key )
        {
            const std::size_t                 digit = key % mGroups.size();
            const std::vector<std::uint32_t>& group = mGroups[ digit ];
            const bool                        isIn  = std::any_of( ships.begin(), ships.end(), [ &group ]( const Ship* ship ) {
                return std::find( group.begin(), group.end(), ship->mId ) != group.end();
            } );
            if( isIn )
                text += ( text.empty() ? "" : " " ) + std::to_string( digit );
        }
        return text;
    }

    std::uint32_t nextOwnPlanet( const WorldState& world, std::uint32_t factionId, std::uint32_t currentId, int direction )
    {
        std::vector<std::uint32_t> planetIds;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == factionId )
                planetIds.push_back( planet.mId );
        }
        if( planetIds.empty() )
            return 0;
        std::sort( planetIds.begin(), planetIds.end() );
        const auto current = std::find( planetIds.begin(), planetIds.end(), currentId );
        if( current == planetIds.end() )
        {
            const Faction* faction = world.findFaction( factionId );
            const bool     hasHome = faction && std::binary_search( planetIds.begin(), planetIds.end(), faction->mHomeworldId );
            return hasHome ? faction->mHomeworldId : planetIds.front();
        }
        const std::size_t index = static_cast<std::size_t>( current - planetIds.begin() );
        const std::size_t step  = direction < 0 ? planetIds.size() - 1 : 1;
        return planetIds[ ( index + step ) % planetIds.size() ];
    }

    void StoredGroups::removeLost( const WorldState& world, std::uint32_t factionId )
    {
        for( std::vector<std::uint32_t>& group : mGroups )
        {
            std::erase_if( group, [ & ]( std::uint32_t shipId ) {
                const Ship* ship = world.findShip( shipId );
                return !ship || ship->mFactionId != factionId;
            } );
        }
    }

    const std::vector<std::uint32_t>& StoredGroups::ships( std::size_t digit ) const
    {
        return mGroups.at( digit );
    }

    void StoredGroups::store( std::size_t digit, const std::vector<std::uint32_t>& shipIds )
    {
        if( shipIds.empty() )
            return;
        std::vector<std::uint32_t>& target = mGroups.at( digit );
        for( std::vector<std::uint32_t>& group : mGroups )
        {
            std::erase_if(
            group, [ &shipIds ]( std::uint32_t shipId ) { return std::find( shipIds.begin(), shipIds.end(), shipId ) != shipIds.end(); } );
        }
        target = shipIds;
    }

    StoredGroups::StoredGroups( const ShipIdsByDigit& groups )
    {
        // Older saves can have a ship in several groups. Of those, the last one keeps it.
        for( std::size_t digit = 0; digit < groups.size(); ++digit )
            store( digit, groups[ digit ] );
    }

} // namespace gm
