// library includes
#include <algorithm>
#include <stdexcept>
#include <string>

// project includes
#include "TestMatch.hpp"
#include "core/Diplomacy.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"

namespace gm::test
{

    TestMatch::TestMatch( const MatchOptions& options )
    {
        std::string error;
        if( !mRules.initializeMatch( mWorld, createMatchSetup( options ), error ) )
            throw std::runtime_error( "Could not create the test match: " + error );
        for( const auto& [ firstId, first ] : mWorld.mFactions )
        {
            for( const auto& [ secondId, second ] : mWorld.mFactions )
            {
                if( firstId < secondId && !first.mIsNeutral && !second.mIsNeutral )
                    diplomacy::startWar( mWorld, firstId, secondId );
            }
        }
    }

    BuildingInstance TestMatch::addBuilding( std::uint32_t planetId, BuildingType type )
    {
        BuildingInstance               building;
        const Planet*                  planet     = mWorld.findPlanet( planetId );
        std::vector<BuildingInstance>& others     = mWorld.mBuildings[ planetId ];
        static_cast<SurfaceBuilding&>( building ) = buildingDefinition( type )->mSurface;
        building.mTileX                           = mWorld.mPlanetMaps.at( planetId ).mSize / 2;
        building.mTileY                           = building.mTileX;
        if( const BuildingInstance* centre = mWorld.findBuildingOfType( planetId, BuildingType::CommandCenter ) )
        {
            building.mTileX = centre->mTileX;
            building.mTileY = centre->mTileY;
        }
        if( !findSurfaceBuildingPlacement( *planet, mWorld.mPlanetMaps.at( planetId ), building, others ) )
            throw std::runtime_error( "No free site for a test building" );
        building.mId        = mWorld.mNextBuildingId++;
        building.mFactionId = planet->mOwnerFactionId;
        building.mType      = type;
        others.push_back( building );
        return building;
    }

    std::uint32_t TestMatch::addShip( std::uint32_t factionId, ShipType type, const Vec2& position )
    {
        const ShipDefinition* definition = shipDefinition( type );
        Ship                  ship;
        ship.mId                  = mWorld.mNextShipId++;
        ship.mFactionId           = factionId;
        ship.mPosition            = position;
        ship.mSpeed               = definition->mSpeed;
        ship.mSensorRange         = definition->mSensorRange;
        ship.mRadius              = definition->mRadius;
        ship.mType                = type;
        ship.mHitPoints           = definition->mHitPoints;
        mWorld.mShips[ ship.mId ] = ship;
        return ship.mId;
    }

    void TestMatch::advance( double seconds, double stepSeconds )
    {
        const int steps = static_cast<int>( seconds / stepSeconds + 0.5 );
        for( int step = 0; step < steps; ++step )
        {
            mRules.updateEconomy( mWorld, stepSeconds );
            mRules.updateConstruction( mWorld, stepSeconds );
            mRules.updateShips( mWorld, stepSeconds );
            mRules.updateCombat( mWorld, stepSeconds );
            mRules.updateRepairs( mWorld, stepSeconds );
            mRules.updateOutcome( mWorld, stepSeconds );
            diplomacy::update( mWorld, stepSeconds );
        }
    }

    std::size_t TestMatch::buildingCount( std::uint32_t planetId, BuildingType type ) const
    {
        const auto it = mWorld.mBuildings.find( planetId );
        if( it == mWorld.mBuildings.end() )
            return 0;
        return static_cast<std::size_t>( std::count_if( it->second.begin(), it->second.end(),
                                                        [ type ]( const BuildingInstance& building ) { return building.mType == type; } ) );
    }

    Faction& TestMatch::faction( std::uint32_t factionId )
    {
        return *mWorld.findFaction( factionId );
    }

    std::uint32_t TestMatch::freePlanet() const
    {
        for( const Planet& planet : mWorld.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == 0 && mRules.canColonize( mWorld, kPlayer, planet.mId ) )
                return planet.mId;
        }
        throw std::runtime_error( "No planet to colonize" );
    }

    Planet& TestMatch::homeworld( std::uint32_t factionId )
    {
        return *mWorld.findPlanet( faction( factionId ).mHomeworldId );
    }

    std::uint32_t TestMatch::neutralFaction() const
    {
        for( const auto& [ factionId, faction ] : mWorld.mFactions )
        {
            if( faction.mIsNeutral )
                return factionId;
        }
        throw std::runtime_error( "No neutral faction" );
    }

    bool TestMatch::order( std::uint32_t factionId, std::uint32_t planetId, BuildingType type )
    {
        const std::optional<Vec2> site = mRules.findBuildingSite( mWorld, factionId, planetId, type );
        return site && mRules.execute( mWorld, PlaceBuilding{ factionId, planetId, *site, type } );
    }

    Vec2 TestMatch::positionOf( std::uint32_t planetId, const SurfaceBuilding& building ) const
    {
        return planetMapTileCenter( *mWorld.findPlanet( planetId ), mWorld.mPlanetMaps.at( planetId ), building.mTileX, building.mTileY );
    }

    const std::vector<ConstructionOrder>& TestMatch::queue( std::uint32_t planetId ) const
    {
        static const std::vector<ConstructionOrder> empty;
        const auto                                  it = mWorld.mConstructionQueues.find( planetId );
        return it == mWorld.mConstructionQueues.end() ? empty : it->second;
    }

    void TestMatch::revealGalaxy()
    {
        for( auto& [ factionId, faction ] : mWorld.mFactions )
        {
            (void)factionId;
            explore( faction, mWorld.mGalaxy.planets(), {}, 2.0 * ( mWorld.mHalfExtent.mX + mWorld.mHalfExtent.mY ) );
        }
    }

    void TestMatch::setRelation( std::uint32_t factionId, std::uint32_t otherId, Attitude attitude )
    {
        diplomacy::startWar( mWorld, factionId, otherId );
        for( Relation& relation : mWorld.mRelations )
        {
            if( &relation == diplomacy::findRelation( mWorld, factionId, otherId ) )
                relation.mAttitudes = { attitude, attitude };
        }
    }

    Vec2 TestMatch::settlementPosition( std::uint32_t planetId ) const
    {
        const BuildingInstance* centre = mWorld.findBuildingOfType( planetId, BuildingType::CommandCenter );
        if( !centre )
            throw std::runtime_error( "No command centre on the planet" );
        return positionOf( planetId, *centre );
    }

} // namespace gm::test
