// library includes
#include <algorithm>
#include <cmath>
#include <optional>

// project includes
#include "ai/NeutralAI.hpp"
#include "world/Exploration.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    const std::array<BuildingType, 10> NeutralAI::kBuildingPlan{ {
    BuildingType::DrillingTower,
    BuildingType::Laboratory,
    BuildingType::TradingPost,
    BuildingType::Laboratory,
    BuildingType::Windtrap,
    BuildingType::Laboratory,
    BuildingType::IronMine,
    BuildingType::Starport,
    BuildingType::RocketTower,
    BuildingType::RocketTower,
    } };

    void NeutralAI::commandShips( const WorldState& world, const WorldRules& worldRules, const Faction& faction,
                                  std::vector<GameCommand>& commands ) const
    {
        std::vector<const Ship*>   ships;
        std::vector<std::uint32_t> targets; // Planets that a colony ship is on its way to.
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            if( ship.mFactionId != mFactionId )
                continue;
            ships.push_back( &ship );
            if( ship.mTargetPlanetId != 0 )
                targets.push_back( ship.mTargetPlanetId );
        }
        // The map has no fixed order, but decisions should not depend on that.
        std::sort( ships.begin(), ships.end(), []( const Ship* a, const Ship* b ) { return a->mId < b->mId; } );

        std::vector<const Planet*> freePlanets;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( std::find( targets.begin(), targets.end(), planet.mId ) == targets.end()
                && worldRules.canColonize( world, mFactionId, planet.mId ) )
                freePlanets.push_back( &planet );
        }

        const auto          fleetSize      = std::count_if( ships.begin(), ships.end(),
                                                            []( const Ship* ship ) { return ship->mType == ShipType::Warship; } );
        const std::uint32_t raidedPlanetId = fleetSize >= kRaidFleetSize ? nearestRivalPlanet( world, faction ) : 0;

        bool        hasScout = false;
        std::size_t warships = 0;
        for( const Ship* ship : ships )
        {
            hasScout = hasScout || ship->mType == ShipType::Scout;
            if( ship->mType == ShipType::Warship )
            {
                ++warships;
                commandWarship( world, *ship, raidedPlanetId, commands );
                continue;
            }
            if( ship->mHasDestination )
                continue;
            if( ship->mType == ShipType::Scout )
            {
                if( const std::optional<Vec2> target = nearestUnexplored( faction.mExplored, ship->mPosition ) )
                    commands.emplace_back( MoveShips{ mFactionId, { ship->mId }, *target } );
            }
            else if( ship->mType == ShipType::ColonyShip && !freePlanets.empty() )
            {
                const auto distance = [ ship ]( const Planet* planet ) {
                    return std::hypot( planet->mPosition.mX - ship->mPosition.mX, planet->mPosition.mY - ship->mPosition.mY );
                };
                const auto nearest = std::min_element( freePlanets.begin(), freePlanets.end(), [ & ]( const Planet* a, const Planet* b ) {
                    return distance( a ) < distance( b );
                } );
                commands.emplace_back( ColonizePlanet{ mFactionId, ship->mId, ( *nearest )->mId } );
                freePlanets.erase( nearest );
            }
        }

        const auto buildingsIt = world.mBuildings.find( mHomeworldId );
        if( buildingsIt == world.mBuildings.end() || faction.mResources.inDebt() )
            return;
        const std::vector<Planet>& planets        = world.mGalaxy.planets();
        const auto                 colonies       = std::count_if( planets.begin(), planets.end(),
                                                                   [ this ]( const Planet& planet ) { return planet.mOwnerFactionId == mFactionId; } );
        const std::size_t          wantedWarships = std::min( 1 + static_cast<std::size_t>( colonies ) / kPlanetsPerWarship, kMaxWarships );
        for( const BuildingInstance& building : buildingsIt->second )
        {
            // One order at a time, so that buildings are not held up for long.
            if( building.mType != BuildingType::Starport || building.mFactionId != mFactionId || world.mShipQueues.contains( building.mId ) )
                continue;
            if( !hasScout && nearestUnexplored( faction.mExplored, {} ) )
            {
                commands.emplace_back( BuildShip{ mFactionId, mHomeworldId, building.mId, ShipType::Scout } );
                hasScout = true;
            }
            else if( hasTechnology( faction, Technology::Warships ) && warships < wantedWarships )
            {
                commands.emplace_back( BuildShip{ mFactionId, mHomeworldId, building.mId, ShipType::Warship } );
                ++warships;
            }
            else if( !freePlanets.empty() )
            {
                commands.emplace_back( BuildShip{ mFactionId, mHomeworldId, building.mId, ShipType::ColonyShip } );
                freePlanets.pop_back();
            }
        }
    }

    void NeutralAI::commandWarship( const WorldState& world, const Ship& warship, std::uint32_t raidedPlanetId,
                                    std::vector<GameCommand>& commands ) const
    {
        if( warship.mTargetShipId != 0 )
            return;
        const auto distance = [ &warship ]( const Vec2& position ) {
            return std::hypot( position.mX - warship.mPosition.mX, position.mY - warship.mPosition.mY );
        };
        const Ship* target = nullptr;
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            if( ship.mFactionId == mFactionId || !WorldRules::isInSight( world, mFactionId, ship.mPosition ) )
                continue;
            if( !target || distance( ship.mPosition ) < distance( target->mPosition )
                || ( distance( ship.mPosition ) == distance( target->mPosition ) && shipId < target->mId ) )
            {
                target = &ship;
            }
        }
        if( target )
        {
            commands.emplace_back( AttackShip{ mFactionId, { warship.mId }, target->mId } );
            return;
        }

        if( warship.mAttackedPlanetId != 0 )
            return;
        if( raidedPlanetId != 0 )
        {
            commands.emplace_back( AttackPlanet{ mFactionId, { warship.mId }, raidedPlanetId } );
            return;
        }

        // Without a target it returns to guard the homeworld.
        const Planet* homeworld = world.findPlanet( mHomeworldId );
        if( warship.mHasDestination || !homeworld )
            return;
        const double gap = distance( homeworld->mPosition );
        if( gap <= homeworld->mRadius + 4.0 * kGuardDistance )
            return;
        const Vec2 outwards = ( warship.mPosition - homeworld->mPosition ) * ( 1.0 / gap );
        commands.emplace_back(
        MoveShips{ mFactionId, { warship.mId }, homeworld->mPosition + outwards * ( homeworld->mRadius + kGuardDistance ) } );
    }

    void NeutralAI::configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue )
    {
        mFactionId                = factionIdValue;
        mHomeworldId              = homeworldIdValue;
        mUpdateAccumulatorSeconds = 0.0;
        mNextBuildingIndex        = 0;
    }

    void NeutralAI::moveBase( const WorldState& world )
    {
        const Planet* base = world.findPlanet( mHomeworldId );
        if( base && base->mOwnerFactionId == mFactionId )
            return;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId != mFactionId )
                continue;
            mHomeworldId       = planet.mId;
            mNextBuildingIndex = 0;
            return;
        }
    }

    std::uint32_t NeutralAI::nearestRivalPlanet( const WorldState& world, const Faction& faction ) const
    {
        const Planet* base            = world.findPlanet( mHomeworldId );
        std::uint32_t nearest         = 0;
        double        nearestDistance = 0.0;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( !base || planet.mOwnerFactionId == 0 || planet.mOwnerFactionId == mFactionId || !hasDiscovered( faction, planet.mId ) )
                continue;
            const double distance = std::hypot( planet.mPosition.mX - base->mPosition.mX, planet.mPosition.mY - base->mPosition.mY );
            if( nearest == 0 || distance < nearestDistance )
            {
                nearest         = planet.mId;
                nearestDistance = distance;
            }
        }
        return nearest;
    }

    void NeutralAI::onPlacementResult( std::uint32_t factionIdValue, BuildingType buildingType, bool succeeded )
    {
        if( !succeeded || factionIdValue != mFactionId || mNextBuildingIndex >= kBuildingPlan.size() )
        {
            return;
        }
        if( kBuildingPlan[ mNextBuildingIndex ] != buildingType )
            return;
        ++mNextBuildingIndex;
    }

    std::vector<GameCommand> NeutralAI::update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds )
    {
        std::vector<GameCommand> commands;
        mUpdateAccumulatorSeconds += deltaSeconds;
        if( mUpdateAccumulatorSeconds < kUpdateIntervalSeconds )
            return commands;
        mUpdateAccumulatorSeconds -= kUpdateIntervalSeconds;

        const Faction* faction = world.findFaction( mFactionId );
        if( !faction )
            return commands;
        if( !faction->mCurrentResearch )
        {
            for( const TechnologyDefinition& definition : technologyDefinitions() )
            {
                if( !canResearch( *faction, definition.mTechnology ) )
                    continue;
                commands.emplace_back( SelectResearch{ mFactionId, definition.mTechnology } );
                break;
            }
        }

        moveBase( world );
        commandShips( world, worldRules, *faction, commands );

        if( mNextBuildingIndex >= kBuildingPlan.size() )
            return commands;
        const BuildingType        buildingType = kBuildingPlan[ mNextBuildingIndex ];
        const std::optional<Vec2> site         = worldRules.findBuildingSite( world, mFactionId, mHomeworldId, buildingType );
        if( site )
        {
            commands.emplace_back( PlaceBuilding{ mFactionId, mHomeworldId, *site, buildingType } );
        }
        return commands;
    }

} // namespace gm
