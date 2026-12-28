// library includes
#include <algorithm>
#include <cmath>
#include <limits>
#include <variant>

// project includes
#include "core/Economy.hpp"
#include "core/WorldRules.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

namespace gm
{
    namespace
    {

        // Completes the chosen technology once the pooled research covers its cost.
        void advanceResearch( Faction& faction )
        {
            if( !faction.mCurrentResearch )
                return;
            const TechnologyDefinition* definition = technologyDefinition( *faction.mCurrentResearch );
            if( !definition || faction.mResearchPoints < definition->mResearchRequired )
                return;
            faction.mResearchPoints -= definition->mResearchRequired;
            faction.mTechnologies.push_back( definition->mTechnology );
            faction.mCurrentResearch = std::nullopt;
        }

        // Everything about an order except its site.
        bool canOrderBuilding( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                               const BuildingDefinition& definition )
        {
            const Faction* faction = world.findFaction( factionId );
            const Planet*  planet  = world.findPlanet( planetId );
            return faction && planet && planet->mOwnerFactionId == factionId && !faction->mResources.inDebt()
                   && isUnlocked( *faction, definition ) && !WorldRules::isBuildQueueFull( world, planetId )
                   && ( definition.mType != BuildingType::CommandCenter || !world.hasBuilding( planetId, BuildingType::CommandCenter ) );
        }

        // Gives factions without a homeworld the planet farthest from all others.
        bool chooseHomeworlds( const Galaxy& galaxy, MatchSetup& setup )
        {
            for( MatchFactionSetup& faction : setup.mFactions )
            {
                if( faction.mHomeworldId != 0 )
                    continue;
                double bestDistance = 0.0;
                for( const Planet& candidate : galaxy.planets() )
                {
                    double distance = std::numeric_limits<double>::max();
                    for( const MatchFactionSetup& other : setup.mFactions )
                    {
                        const Planet* homeworld = galaxy.findPlanet( other.mHomeworldId );
                        if( homeworld )
                        {
                            distance = std::min( distance, std::hypot( candidate.mPosition.mX - homeworld->mPosition.mX,
                                                                       candidate.mPosition.mY - homeworld->mPosition.mY ) );
                        }
                    }
                    if( distance > bestDistance )
                    {
                        bestDistance         = distance;
                        faction.mHomeworldId = candidate.mId;
                    }
                }
                if( faction.mHomeworldId == 0 )
                    return false;
            }
            return true;
        }

        bool coversTile( const BuildingInstance& building, int tileX, int tileY )
        {
            return std::any_of( building.mFootprint.begin(), building.mFootprint.end(), [ & ]( const TileOffset& offset ) {
                return building.mTileX + offset.mX == tileX && building.mTileY + offset.mY == tileY;
            } );
        }

        // Share of the planet's surface that can be built on.
        double landShare( const Planet& planet, const PlanetMap& map )
        {
            int land  = 0;
            int total = 0;
            for( int y = 0; y < map.mSize; ++y )
            {
                for( int x = 0; x < map.mSize; ++x )
                {
                    if( !planetMapTileIsWithinPlanet( planet, map, x, y ) )
                        continue;
                    ++total;
                    if( map.at( x, y ).mPassable )
                        ++land;
                }
            }
            return total == 0 ? 0.0 : static_cast<double>( land ) / total;
        }

        // Tiles are taken by completed buildings and by every queued order.
        std::vector<BuildingInstance> occupiedSites( const WorldState& world, std::uint32_t planetId )
        {
            std::vector<BuildingInstance> sites;
            const auto                    buildingsIt = world.mBuildings.find( planetId );
            if( buildingsIt != world.mBuildings.end() )
                sites = buildingsIt->second;
            const auto queueIt = world.mConstructionQueues.find( planetId );
            if( queueIt != world.mConstructionQueues.end() )
            {
                for( const ConstructionOrder& order : queueIt->second )
                {
                    sites.push_back( order.mBuilding );
                }
            }
            return sites;
        }

        // Gives every faction the same starting conditions and its species' biome. Types
        // are swapped with an unclaimed planet where possible so the configured biome
        // counts are preserved.
        void prepareHomeworlds( Galaxy& galaxy, const MatchSetup& setup )
        {
            const auto isHomeworld = [ & ]( std::uint32_t planetId ) {
                return std::any_of( setup.mFactions.begin(), setup.mFactions.end(),
                                    [ & ]( const MatchFactionSetup& faction ) { return faction.mHomeworldId == planetId; } );
            };
            for( const MatchFactionSetup& faction : setup.mFactions )
            {
                Planet* homeworld = galaxy.findPlanet( faction.mHomeworldId );
                if( !homeworld )
                    continue;
                homeworld->mIsHomeworld      = true;
                homeworld->mRadius           = kHomeworldRadius;
                homeworld->mBaseEnergy       = kHomeworldBaseEnergy;
                homeworld->mIndustryRichness = 1.0;
                homeworld->mResearchRichness = 1.0;

                const PlanetType wanted = faction.mSpecies.mHomeworldType;
                if( homeworld->mType == wanted )
                    continue;
                for( const Planet& candidate : galaxy.planets() )
                {
                    if( candidate.mType != wanted || isHomeworld( candidate.mId ) )
                        continue;
                    galaxy.findPlanet( candidate.mId )->mType = homeworld->mType;
                    break;
                }
                homeworld->mType = wanted;
            }
        }

    } // namespace

    bool WorldRules::apply( WorldState& world, const CancelConstruction& command )
    {
        return cancelOrder( world, command.mControllerId, command.mPlanetId, command.mOrderId );
    }

    bool WorldRules::apply( WorldState& world, const ColonizePlanet& command )
    {
        return colonizePlanetAtWorldPosition( world, command.mControllerId, command.mWorldPosition );
    }

    bool WorldRules::apply( WorldState& world, const DemolishBuilding& command )
    {
        return demolishAt( world, command.mControllerId, command.mWorldPosition );
    }

    bool WorldRules::apply( WorldState& world, const MoveShips& command )
    {
        return moveShips( world, command.mControllerId, command.mShipIds, command.mDestination );
    }

    bool WorldRules::apply( WorldState& world, const PlaceBuilding& command )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, command.mControllerId, command.mWorldPosition,
                                                                         command.mType );
        return preview && preview->mPlanetId == command.mPlanetId
               && placeBuildingAtWorldPosition( world, command.mControllerId, command.mWorldPosition, command.mType );
    }

    bool WorldRules::apply( WorldState& world, const SelectResearch& command )
    {
        return selectResearch( world, command.mControllerId, command.mTechnology );
    }

    bool WorldRules::cancelOrder( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t orderId )
    {
        const auto queueIt = world.mConstructionQueues.find( planetId );
        if( queueIt == world.mConstructionQueues.end() )
            return false;
        const auto removed = std::erase_if(
        queueIt->second, [ & ]( const ConstructionOrder& order ) { return order.mId == orderId && order.mFactionId == factionId; } );
        if( queueIt->second.empty() )
            world.mConstructionQueues.erase( queueIt );
        return removed > 0;
    }

    bool WorldRules::cancelOrderAt( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const ConstructionOrder* order = findOrderAt( world, factionId, position );
        return order && cancelOrder( world, factionId, order->mPlanetId, order->mId );
    }

    bool WorldRules::colonizePlanet( WorldState& world, std::uint32_t planetId, std::uint32_t factionId )
    {
        Planet* planet = world.mGalaxy.findPlanet( planetId );
        if( !planet )
            return false;
        if( planet->mOwnerFactionId != 0 && planet->mOwnerFactionId == factionId )
            return false;

        // Reject planets without a command-centre site before changing any state.
        if( !world.hasBuilding( planetId, BuildingType::CommandCenter ) )
        {
            const auto mapIt = world.mPlanetMaps.find( planetId );
            if( mapIt == world.mPlanetMaps.end()
                || !mPlacementService.findCommandCenter( *planet, mapIt->second, world.mBuildings[ planetId ] ) )
            {
                return false;
            }
        }

        for( BuildingInstance& building : world.mBuildings[ planetId ] )
        {
            building.mFactionId = factionId;
        }
        planet->mOwnerFactionId = factionId;
        world.mConstructionQueues.erase( planetId );
        return placeCommandCenter( world, planetId );
    }

    bool WorldRules::colonizePlanetAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const std::optional<PlacementPreview> preview = previewColonization( world, factionId, position );
        if( !preview || !preview->mCanPlace )
            return false;
        if( !colonizePlanet( world, preview->mPlanetId, factionId ) )
            return false;

        // The preview has already confirmed that the faction can afford this.
        Faction* faction = world.findFaction( factionId );
        return faction && faction->mResources.subtract( { economy::kColonyCost } );
    }

    bool WorldRules::demolishAt( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const BuildingInstance* building = findBuildingAt( world, factionId, position );
        if( !building )
            return cancelOrderAt( world, factionId, position );
        if( building->mType == BuildingType::CommandCenter )
            return false;

        const std::uint32_t buildingId = building->mId;
        for( auto& [ planetId, buildings ] : world.mBuildings )
        {
            (void)planetId;
            if( std::erase_if( buildings, [ buildingId ]( const BuildingInstance& candidate ) { return candidate.mId == buildingId; } ) > 0 )
            {
                return true;
            }
        }
        return false;
    }

    bool WorldRules::execute( WorldState& world, const GameCommand& command )
    {
        return std::visit( [ & ]( const auto& value ) { return apply( world, value ); }, command );
    }

    const BuildingInstance* WorldRules::findBuildingAt( const WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        for( const auto& [ planetId, buildings ] : world.mBuildings )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    mapIt  = world.mPlanetMaps.find( planetId );
            int           tileX  = 0;
            int           tileY  = 0;
            if( !planet || mapIt == world.mPlanetMaps.end()
                || !planetMapTileAtWorldPosition( *planet, mapIt->second, position, tileX, tileY ) )
            {
                continue;
            }
            for( const BuildingInstance& building : buildings )
            {
                if( building.mFactionId == factionId && coversTile( building, tileX, tileY ) )
                {
                    return &building;
                }
            }
        }
        return nullptr;
    }

    std::optional<Vec2> WorldRules::findBuildingSite( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                                                      BuildingType type ) const
    {
        const BuildingDefinition* definition = buildingDefinition( type );
        const Planet*             planet     = world.findPlanet( planetId );
        const auto                mapIt      = world.mPlanetMaps.find( planetId );
        if( !definition || !planet || mapIt == world.mPlanetMaps.end() || !canOrderBuilding( world, factionId, planetId, *definition ) )
        {
            return std::nullopt;
        }
        SurfaceBuilding site = definition->mSurface;
        if( !findSurfaceBuildingPlacement( *planet, mapIt->second, site, occupiedSites( world, planetId ) ) )
        {
            return std::nullopt;
        }
        return planetMapTileCenter( *planet, mapIt->second, site.mTileX, site.mTileY );
    }

    const ConstructionOrder* WorldRules::findOrderAt( const WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        for( const auto& [ planetId, queue ] : world.mConstructionQueues )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    mapIt  = world.mPlanetMaps.find( planetId );
            int           tileX  = 0;
            int           tileY  = 0;
            if( !planet || mapIt == world.mPlanetMaps.end()
                || !planetMapTileAtWorldPosition( *planet, mapIt->second, position, tileX, tileY ) )
            {
                continue;
            }
            for( const ConstructionOrder& order : queue )
            {
                if( order.mFactionId == factionId && coversTile( order.mBuilding, tileX, tileY ) )
                {
                    return &order;
                }
            }
        }
        return nullptr;
    }

    bool WorldRules::initializeMatch( WorldState& world, const MatchSetup& requestedSetup, std::string& error )
    {
        MatchSetup setup = requestedSetup;
        world            = WorldState{};

        if( !world.mGalaxy.generate( setup.mGalaxy, error ) )
            return false;
        if( !chooseHomeworlds( world.mGalaxy, setup ) )
        {
            error = "The galaxy has too few planets for all players.";
            return false;
        }
        prepareHomeworlds( world.mGalaxy, setup );

        for( const Planet& planet : world.mGalaxy.planets() )
        {
            PlanetMap     map;
            std::uint32_t mapSeed = setup.mGalaxy.mSeed ^ ( planet.mId * 0x9E3779B9U );
            const int     mapSize = planetMapSizeForRadius( planet.mRadius );
            if( !generatePlanetMap( map, planet.mType, mapSeed, mapSize ) )
            {
                error = "Could not generate surface map.";
                return false;
            }
            // A homeworld that is mostly water would leave no room to play.
            constexpr double kMinimumHomeworldLand = 0.6;
            constexpr int    kMaxMapAttempts       = 100;
            for( int attempt = 1; planet.mIsHomeworld && attempt < kMaxMapAttempts && landShare( planet, map ) < kMinimumHomeworldLand;
                 ++attempt )
            {
                generatePlanetMap( map, planet.mType, ++mapSeed, mapSize );
            }
            world.mPlanetMaps.emplace( planet.mId, std::move( map ) );
        }

        world.mLocalFactionId = setup.mLocalFactionId;
        for( const MatchFactionSetup& factionSetup : setup.mFactions )
        {
            Faction faction;
            faction.mId          = factionSetup.mId;
            faction.mName        = factionSetup.mName;
            faction.mSpecies     = factionSetup.mSpecies;
            faction.mHomeworldId = factionSetup.mHomeworldId;
            faction.mResources   = factionSetup.mStartingResources;
            if( setup.mRevealGalaxyToLocalFaction && factionSetup.mId == setup.mLocalFactionId )
            {
                for( const Planet& planet : world.mGalaxy.planets() )
                {
                    faction.mDiscoveredPlanetIds.push_back( planet.mId );
                }
            }
            world.mFactions.emplace( faction.mId, faction );

            Planet* homeworld = world.mGalaxy.findPlanet( faction.mHomeworldId );
            if( homeworld )
                homeworld->mOwnerFactionId = faction.mId;
        }

        for( const MatchFactionSetup& factionSetup : setup.mFactions )
        {
            if( !placeCommandCenter( world, factionSetup.mHomeworldId ) )
            {
                error = "Could not place the command centre on a homeworld.";
                return false;
            }
        }

        error.clear();
        return true;
    }

    bool WorldRules::isBuildQueueFull( const WorldState& world, std::uint32_t planetId )
    {
        const auto it = world.mConstructionQueues.find( planetId );
        return it != world.mConstructionQueues.end() && it->second.size() >= kMaxBuildQueueLength;
    }

    bool WorldRules::moveShips( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                const Vec2& destination )
    {
        bool moved = false;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship* ship = world.findShip( shipId );
            if( !ship || ship->mFactionId != factionId )
                continue;
            ship->mDestination    = destination;
            ship->mHasDestination = true;
            moved                 = true;
        }
        return moved;
    }

    bool WorldRules::placeBuildingAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position, BuildingType type )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, factionId, position, type );
        if( !preview || !preview->mCanPlace )
            return false;

        const BuildingDefinition* definition = buildingDefinition( type );
        if( !definition )
            return false;

        BuildingInstance building;
        building.mTileX                   = preview->mBuilding.mTileX;
        building.mTileY                   = preview->mBuilding.mTileY;
        building.mVisualWidthTiles        = preview->mBuilding.mVisualWidthTiles;
        building.mVisualHeightTiles       = preview->mBuilding.mVisualHeightTiles;
        building.mVisualPivotOffsetXTiles = preview->mBuilding.mVisualPivotOffsetXTiles;
        building.mVisualPivotOffsetYTiles = preview->mBuilding.mVisualPivotOffsetYTiles;
        building.mFootprint               = preview->mBuilding.mFootprint;
        building.mId                      = world.mNextBuildingId++;
        building.mFactionId               = factionId;
        building.mType                    = type;

        ConstructionOrder order;
        order.mId                  = building.mId;
        order.mPlanetId            = preview->mPlanetId;
        order.mFactionId           = factionId;
        order.mBuildingType        = type;
        order.mBuilding            = building;
        order.mRequiredIndustry    = definition->mIndustryRequired;
        order.mAccumulatedIndustry = 0;
        world.mConstructionQueues[ preview->mPlanetId ].push_back( std::move( order ) );
        return true;
    }

    bool WorldRules::placeCommandCenter( WorldState& world, std::uint32_t planetId )
    {
        const Planet* planet = world.mGalaxy.findPlanet( planetId );
        const auto    mapIt  = world.mPlanetMaps.find( planetId );
        if( !planet || mapIt == world.mPlanetMaps.end() )
            return false;

        std::vector<BuildingInstance>& existing = world.mBuildings[ planetId ];
        if( world.hasBuilding( planetId, BuildingType::CommandCenter ) )
            return true;

        const std::optional<SurfaceBuilding> center = mPlacementService.findCommandCenter( *planet, mapIt->second, existing );
        if( !center )
            return false;

        BuildingInstance building;
        building.mTileX                   = center->mTileX;
        building.mTileY                   = center->mTileY;
        building.mVisualWidthTiles        = center->mVisualWidthTiles;
        building.mVisualHeightTiles       = center->mVisualHeightTiles;
        building.mVisualPivotOffsetXTiles = center->mVisualPivotOffsetXTiles;
        building.mVisualPivotOffsetYTiles = center->mVisualPivotOffsetYTiles;
        building.mFootprint               = center->mFootprint;
        building.mId                      = world.mNextBuildingId++;
        building.mFactionId               = planet->mOwnerFactionId;
        building.mType                    = BuildingType::CommandCenter;
        existing.push_back( building );
        return true;
    }

    std::optional<PlacementPreview> WorldRules::previewBuilding( const WorldState& world, std::uint32_t factionId, const Vec2& position,
                                                                 BuildingType type ) const
    {
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const double dx = position.mX - planet.mPosition.mX;
            const double dy = position.mY - planet.mPosition.mY;
            if( dx * dx + dy * dy > planet.mRadius * planet.mRadius || planet.mOwnerFactionId != factionId )
            {
                continue;
            }
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() )
                return std::nullopt;
            const BuildingDefinition* definition = buildingDefinition( type );
            PlacementPreview          preview;
            preview.mPlanetId = planet.mId;
            preview.mType     = type;
            int tileX         = 0;
            int tileY         = 0;
            if( !definition || !planetMapCoordinatesAtWorldPosition( planet, mapIt->second, position, tileX, tileY ) )
            {
                return std::nullopt;
            }
            preview.mBuilding        = definition->mSurface;
            preview.mBuilding.mTileX = tileX;
            preview.mBuilding.mTileY = tileY;
            preview.mCanPlace        = canOrderBuilding( world, factionId, planet.mId, *definition )
                                && mPlacementService.canPlaceSurfaceBuilding( planet, mapIt->second, preview.mBuilding,
                                                                              occupiedSites( world, planet.mId ) );
            return preview;
        }
        return std::nullopt;
    }

    std::optional<PlacementPreview> WorldRules::previewColonization( const WorldState& world, std::uint32_t factionId,
                                                                     const Vec2& position ) const
    {
        const Faction* faction = world.findFaction( factionId );
        if( !faction )
            return std::nullopt;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const double dx = position.mX - planet.mPosition.mX;
            const double dy = position.mY - planet.mPosition.mY;
            if( dx * dx + dy * dy > planet.mRadius * planet.mRadius || planet.mOwnerFactionId != 0 )
            {
                continue;
            }
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() )
                return std::nullopt;
            std::vector<BuildingInstance>        noExistingBuildings;
            const std::optional<SurfaceBuilding> center = mPlacementService.findCommandCenter( planet, mapIt->second, noExistingBuildings );
            if( !center )
                return std::nullopt;
            return PlacementPreview{ *center,
                                     faction->mResources.canAfford( { economy::kColonyCost } )
                                     && mPlacementService.canPlaceSurfaceBuilding( planet, mapIt->second, *center, noExistingBuildings ),
                                     planet.mId };
        }
        return std::nullopt;
    }

    bool WorldRules::selectResearch( WorldState& world, std::uint32_t factionId, Technology technology )
    {
        Faction* faction = world.findFaction( factionId );
        if( !faction || !canResearch( *faction, technology ) )
            return false;
        faction->mCurrentResearch = technology;
        return true;
    }

    void WorldRules::updateConstruction( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        for( auto it = world.mConstructionQueues.begin(); it != world.mConstructionQueues.end(); )
        {
            const std::uint32_t             planetId = it->first;
            std::vector<ConstructionOrder>& queue    = it->second;
            Planet*                         planet   = world.findPlanet( planetId );
            if( !planet || queue.empty() )
            {
                it = world.mConstructionQueues.erase( it );
                continue;
            }
            ConstructionOrder& order = queue.front();
            order.mAccumulatedIndustry += economy::colonyOutput( world, *planet ).mIndustry * deltaSeconds;
            if( order.mAccumulatedIndustry >= order.mRequiredIndustry )
            {
                world.mBuildings[ planetId ].push_back( order.mBuilding );
                queue.erase( queue.begin() );
            }
            // An empty queue has no entry in the map.
            if( queue.empty() )
                it = world.mConstructionQueues.erase( it );
            else
                ++it;
        }
    }

    void WorldRules::updateEconomy( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        for( auto& [ factionId, faction ] : world.mFactions )
        {
            double& accumulator = world.mEconomyAccumulatorSeconds[ factionId ];
            accumulator += deltaSeconds;
            if( accumulator < 1.0 )
                continue;

            const int wholeSeconds = static_cast<int>( accumulator );
            accumulator -= static_cast<double>( wholeSeconds );

            const economy::EmpireOutput output = economy::empireOutput( world, factionId );
            faction.mResources.add( { output.mCredits * wholeSeconds } );
            faction.mResearchPoints += output.mResearch * wholeSeconds;
            advanceResearch( faction );
        }
    }

} // namespace gm
