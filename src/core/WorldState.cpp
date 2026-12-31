// project includes
#include "core/WorldState.hpp"

namespace gm
{

    const BuildingInstance* WorldState::findBuilding( std::uint32_t planetId, std::uint32_t buildingId ) const
    {
        const auto it = mBuildings.find( planetId );
        if( it == mBuildings.end() )
            return nullptr;
        for( const BuildingInstance& building : it->second )
        {
            if( building.mId == buildingId )
                return &building;
        }
        return nullptr;
    }

    const BuildingInstance* WorldState::findBuildingOfType( std::uint32_t planetId, BuildingType type ) const
    {
        const auto it = mBuildings.find( planetId );
        if( it == mBuildings.end() )
            return nullptr;
        for( const BuildingInstance& building : it->second )
        {
            if( building.mType == type )
                return &building;
        }
        return nullptr;
    }

    Faction* WorldState::findFaction( std::uint32_t factionId )
    {
        const auto it = mFactions.find( factionId );
        return it == mFactions.end() ? nullptr : &it->second;
    }

    const Faction* WorldState::findFaction( std::uint32_t factionId ) const
    {
        const auto it = mFactions.find( factionId );
        return it == mFactions.end() ? nullptr : &it->second;
    }

    const ConstructionOrder* WorldState::findOrder( std::uint32_t planetId, std::uint32_t orderId ) const
    {
        const auto it = mConstructionQueues.find( planetId );
        if( it == mConstructionQueues.end() )
            return nullptr;
        for( const ConstructionOrder& order : it->second )
        {
            if( order.mId == orderId )
                return &order;
        }
        return nullptr;
    }

    Planet* WorldState::findPlanet( std::uint32_t planetId )
    {
        return mGalaxy.findPlanet( planetId );
    }

    const Planet* WorldState::findPlanet( std::uint32_t planetId ) const
    {
        return mGalaxy.findPlanet( planetId );
    }

    Ship* WorldState::findShip( std::uint32_t shipId )
    {
        const auto it = mShips.find( shipId );
        return it == mShips.end() ? nullptr : &it->second;
    }

    const Ship* WorldState::findShip( std::uint32_t shipId ) const
    {
        const auto it = mShips.find( shipId );
        return it == mShips.end() ? nullptr : &it->second;
    }

    bool WorldState::hasBuilding( std::uint32_t planetId, BuildingType type ) const
    {
        return findBuildingOfType( planetId, type ) != nullptr;
    }

    Faction& WorldState::localFaction()
    {
        return mFactions.at( mLocalFactionId );
    }

    const Faction& WorldState::localFaction() const
    {
        return mFactions.at( mLocalFactionId );
    }

    MatchResult WorldState::resultFor( std::uint32_t factionId ) const
    {
        const Faction* faction = findFaction( factionId );
        if( faction && faction->mIsDefeated )
            return MatchResult::Defeat;
        return factionId != 0 && factionId == mWinnerFactionId ? MatchResult::Victory : MatchResult::Open;
    }

} // namespace gm
