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

        // Tiles are taken by completed buildings and by every queued order.
        std::vector<BuildingInstance> occupiedSites( const WorldState& world, std::uint32_t planetId )
        {
            std::vector<BuildingInstance> sites;
            const auto                    buildingsIt = world.buildings.find( planetId );
            if( buildingsIt != world.buildings.end() )
                sites = buildingsIt->second;
            const auto queueIt = world.constructionQueues.find( planetId );
            if( queueIt != world.constructionQueues.end() )
            {
                for( const ConstructionOrder& order : queueIt->second )
                {
                    sites.push_back( order.building );
                }
            }
            return sites;
        }

        // Everything about an order except its site.
        bool canOrderBuilding( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                               const BuildingDefinition& definition )
        {
            const Faction* faction = world.findFaction( factionId );
            const Planet*  planet  = world.findPlanet( planetId );
            return faction && planet && planet->ownerFactionId == factionId && !faction->resources.inDebt()
                   && isUnlocked( *faction, definition ) && !WorldRules::isBuildQueueFull( world, planetId )
                   && ( definition.type != BuildingType::CommandCenter || !world.hasBuilding( planetId, BuildingType::CommandCenter ) );
        }

        bool coversTile( const BuildingInstance& building, int tileX, int tileY )
        {
            return std::any_of( building.footprint.begin(), building.footprint.end(), [ & ]( const TileOffset& offset ) {
                return building.tileX + offset.x == tileX && building.tileY + offset.y == tileY;
            } );
        }

        // Completes the chosen technology once the pooled research covers its cost.
        void advanceResearch( Faction& faction )
        {
            if( !faction.currentResearch )
                return;
            const TechnologyDefinition* definition = technologyDefinition( *faction.currentResearch );
            if( !definition || faction.researchPoints < definition->researchRequired )
                return;
            faction.researchPoints -= definition->researchRequired;
            faction.technologies.push_back( definition->technology );
            faction.currentResearch = std::nullopt;
        }

        // Gives factions without a homeworld the planet farthest from all others.
        bool chooseHomeworlds( const Galaxy& galaxy, MatchSetup& setup )
        {
            for( MatchFactionSetup& faction : setup.factions )
            {
                if( faction.homeworldId != 0 )
                    continue;
                double bestDistance = 0.0;
                for( const Planet& candidate : galaxy.planets() )
                {
                    double distance = std::numeric_limits<double>::max();
                    for( const MatchFactionSetup& other : setup.factions )
                    {
                        const Planet* homeworld = galaxy.findPlanet( other.homeworldId );
                        if( homeworld )
                        {
                            distance = std::min( distance, std::hypot( candidate.position.x - homeworld->position.x,
                                                                       candidate.position.y - homeworld->position.y ) );
                        }
                    }
                    if( distance > bestDistance )
                    {
                        bestDistance        = distance;
                        faction.homeworldId = candidate.id;
                    }
                }
                if( faction.homeworldId == 0 )
                    return false;
            }
            return true;
        }

        // Share of the planet's surface that can be built on.
        double landShare( const Planet& planet, const PlanetMap& map )
        {
            int land  = 0;
            int total = 0;
            for( int y = 0; y < map.size; ++y )
            {
                for( int x = 0; x < map.size; ++x )
                {
                    if( !planetMapTileIsWithinPlanet( planet, map, x, y ) )
                        continue;
                    ++total;
                    if( map.at( x, y ).passable )
                        ++land;
                }
            }
            return total == 0 ? 0.0 : static_cast<double>( land ) / total;
        }

        // Gives every faction the same starting conditions and its species' biome. Types
        // are swapped with an unclaimed planet where possible so the configured biome
        // counts are preserved.
        void prepareHomeworlds( Galaxy& galaxy, const MatchSetup& setup )
        {
            const auto isHomeworld = [ & ]( std::uint32_t planetId ) {
                return std::any_of( setup.factions.begin(), setup.factions.end(),
                                    [ & ]( const MatchFactionSetup& faction ) { return faction.homeworldId == planetId; } );
            };
            for( const MatchFactionSetup& faction : setup.factions )
            {
                Planet* homeworld = galaxy.findPlanet( faction.homeworldId );
                if( !homeworld )
                    continue;
                homeworld->isHomeworld      = true;
                homeworld->radius           = kHomeworldRadius;
                homeworld->baseEnergy       = kHomeworldBaseEnergy;
                homeworld->industryRichness = 1.0;
                homeworld->researchRichness = 1.0;

                const PlanetType wanted = faction.species.homeworldType;
                if( homeworld->type == wanted )
                    continue;
                for( const Planet& candidate : galaxy.planets() )
                {
                    if( candidate.type != wanted || isHomeworld( candidate.id ) )
                        continue;
                    galaxy.findPlanet( candidate.id )->type = homeworld->type;
                    break;
                }
                homeworld->type = wanted;
            }
        }

    } // namespace

    bool WorldRules::execute( WorldState& world, const GameCommand& command )
    {
        return std::visit( [ & ]( const auto& value ) { return apply( world, value ); }, command );
    }

    bool WorldRules::apply( WorldState& world, const PlaceBuilding& command )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, command.controllerId, command.worldPosition, command.type );
        return preview && preview->planetId == command.planetId
               && placeBuildingAtWorldPosition( world, command.controllerId, command.worldPosition, command.type );
    }

    bool WorldRules::apply( WorldState& world, const CancelConstruction& command )
    {
        return cancelOrder( world, command.controllerId, command.planetId, command.orderId );
    }

    bool WorldRules::apply( WorldState& world, const DemolishBuilding& command )
    {
        return demolishAt( world, command.controllerId, command.worldPosition );
    }

    bool WorldRules::apply( WorldState& world, const SelectResearch& command )
    {
        return selectResearch( world, command.controllerId, command.technology );
    }

    bool WorldRules::apply( WorldState& world, const ColonizePlanet& command )
    {
        return colonizePlanetAtWorldPosition( world, command.controllerId, command.worldPosition );
    }

    bool WorldRules::apply( WorldState& world, const MoveShips& command )
    {
        return moveShips( world, command.controllerId, command.shipIds, command.destination );
    }

    const ConstructionOrder* WorldRules::findOrderAt( const WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        for( const auto& [ planetId, queue ] : world.constructionQueues )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    mapIt  = world.planetMaps.find( planetId );
            int           tileX  = 0;
            int           tileY  = 0;
            if( !planet || mapIt == world.planetMaps.end()
                || !planetMapTileAtWorldPosition( *planet, mapIt->second, position, tileX, tileY ) )
            {
                continue;
            }
            for( const ConstructionOrder& order : queue )
            {
                if( order.factionId == factionId && coversTile( order.building, tileX, tileY ) )
                {
                    return &order;
                }
            }
        }
        return nullptr;
    }

    const BuildingInstance* WorldRules::findBuildingAt( const WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        for( const auto& [ planetId, buildings ] : world.buildings )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    mapIt  = world.planetMaps.find( planetId );
            int           tileX  = 0;
            int           tileY  = 0;
            if( !planet || mapIt == world.planetMaps.end()
                || !planetMapTileAtWorldPosition( *planet, mapIt->second, position, tileX, tileY ) )
            {
                continue;
            }
            for( const BuildingInstance& building : buildings )
            {
                if( building.factionId == factionId && coversTile( building, tileX, tileY ) )
                {
                    return &building;
                }
            }
        }
        return nullptr;
    }

    bool WorldRules::isBuildQueueFull( const WorldState& world, std::uint32_t planetId )
    {
        const auto it = world.constructionQueues.find( planetId );
        return it != world.constructionQueues.end() && it->second.size() >= kMaxBuildQueueLength;
    }

    bool WorldRules::initializeMatch( WorldState& world, const MatchSetup& requestedSetup, std::string& error )
    {
        MatchSetup setup = requestedSetup;
        world            = WorldState{};

        if( !world.galaxy.generate( setup.galaxy, error ) )
            return false;
        if( !chooseHomeworlds( world.galaxy, setup ) )
        {
            error = "The galaxy has too few planets for all players.";
            return false;
        }
        prepareHomeworlds( world.galaxy, setup );

        for( const Planet& planet : world.galaxy.planets() )
        {
            PlanetMap     map;
            std::uint32_t mapSeed = setup.galaxy.seed ^ ( planet.id * 0x9E3779B9U );
            const int     mapSize = planetMapSizeForRadius( planet.radius );
            if( !generatePlanetMap( map, planet.type, mapSeed, mapSize ) )
            {
                error = "Could not generate surface map.";
                return false;
            }
            // A homeworld that is mostly water would leave no room to play.
            constexpr double kMinimumHomeworldLand = 0.6;
            constexpr int    kMaxMapAttempts       = 100;
            for( int attempt = 1; planet.isHomeworld && attempt < kMaxMapAttempts && landShare( planet, map ) < kMinimumHomeworldLand;
                 ++attempt )
            {
                generatePlanetMap( map, planet.type, ++mapSeed, mapSize );
            }
            world.planetMaps.emplace( planet.id, std::move( map ) );
        }

        world.localFactionId = setup.localFactionId;
        for( const MatchFactionSetup& factionSetup : setup.factions )
        {
            Faction faction;
            faction.id          = factionSetup.id;
            faction.name        = factionSetup.name;
            faction.species     = factionSetup.species;
            faction.homeworldId = factionSetup.homeworldId;
            faction.resources   = factionSetup.startingResources;
            if( setup.revealGalaxyToLocalFaction && factionSetup.id == setup.localFactionId )
            {
                for( const Planet& planet : world.galaxy.planets() )
                {
                    faction.discoveredPlanetIds.push_back( planet.id );
                }
            }
            world.factions.emplace( faction.id, faction );

            Planet* homeworld = world.galaxy.findPlanet( faction.homeworldId );
            if( homeworld )
                homeworld->ownerFactionId = faction.id;
        }

        for( const MatchFactionSetup& factionSetup : setup.factions )
        {
            if( !placeCommandCenter( world, factionSetup.homeworldId ) )
            {
                error = "Could not place the command centre on a homeworld.";
                return false;
            }
        }

        error.clear();
        return true;
    }

    bool WorldRules::placeCommandCenter( WorldState& world, std::uint32_t planetId )
    {
        const Planet* planet = world.galaxy.findPlanet( planetId );
        const auto    mapIt  = world.planetMaps.find( planetId );
        if( !planet || mapIt == world.planetMaps.end() )
            return false;

        std::vector<BuildingInstance>& existing = world.buildings[ planetId ];
        if( world.hasBuilding( planetId, BuildingType::CommandCenter ) )
            return true;

        const std::optional<SurfaceBuilding> center = placementService_.findCommandCenter( *planet, mapIt->second, existing );
        if( !center )
            return false;

        BuildingInstance building;
        building.tileX                   = center->tileX;
        building.tileY                   = center->tileY;
        building.visualWidthTiles        = center->visualWidthTiles;
        building.visualHeightTiles       = center->visualHeightTiles;
        building.visualPivotOffsetXTiles = center->visualPivotOffsetXTiles;
        building.visualPivotOffsetYTiles = center->visualPivotOffsetYTiles;
        building.footprint               = center->footprint;
        building.id                      = world.nextBuildingId++;
        building.factionId               = planet->ownerFactionId;
        building.type                    = BuildingType::CommandCenter;
        existing.push_back( building );
        return true;
    }

    bool WorldRules::colonizePlanet( WorldState& world, std::uint32_t planetId, std::uint32_t factionId )
    {
        Planet* planet = world.galaxy.findPlanet( planetId );
        if( !planet )
            return false;
        if( planet->ownerFactionId != 0 && planet->ownerFactionId == factionId )
            return false;

        // Reject planets without a command-centre site before changing any state.
        if( !world.hasBuilding( planetId, BuildingType::CommandCenter ) )
        {
            const auto mapIt = world.planetMaps.find( planetId );
            if( mapIt == world.planetMaps.end()
                || !placementService_.findCommandCenter( *planet, mapIt->second, world.buildings[ planetId ] ) )
            {
                return false;
            }
        }

        for( BuildingInstance& building : world.buildings[ planetId ] )
        {
            building.factionId = factionId;
        }
        planet->ownerFactionId = factionId;
        world.constructionQueues.erase( planetId );
        return placeCommandCenter( world, planetId );
    }

    std::optional<PlacementPreview> WorldRules::previewBuilding( const WorldState& world, std::uint32_t factionId, const Vec2& position,
                                                                 BuildingType type ) const
    {
        for( const Planet& planet : world.galaxy.planets() )
        {
            const double dx = position.x - planet.position.x;
            const double dy = position.y - planet.position.y;
            if( dx * dx + dy * dy > planet.radius * planet.radius || planet.ownerFactionId != factionId )
            {
                continue;
            }
            const auto mapIt = world.planetMaps.find( planet.id );
            if( mapIt == world.planetMaps.end() )
                return std::nullopt;
            const BuildingDefinition* definition = buildingDefinition( type );
            PlacementPreview          preview;
            preview.planetId = planet.id;
            preview.type     = type;
            int tileX        = 0;
            int tileY        = 0;
            if( !definition || !planetMapCoordinatesAtWorldPosition( planet, mapIt->second, position, tileX, tileY ) )
            {
                return std::nullopt;
            }
            preview.building       = definition->surface;
            preview.building.tileX = tileX;
            preview.building.tileY = tileY;
            preview.canPlace       = canOrderBuilding( world, factionId, planet.id, *definition )
                               && placementService_.canPlaceSurfaceBuilding( planet, mapIt->second, preview.building,
                                                                             occupiedSites( world, planet.id ) );
            return preview;
        }
        return std::nullopt;
    }

    std::optional<Vec2> WorldRules::findBuildingSite( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                                                      BuildingType type ) const
    {
        const BuildingDefinition* definition = buildingDefinition( type );
        const Planet*             planet     = world.findPlanet( planetId );
        const auto                mapIt      = world.planetMaps.find( planetId );
        if( !definition || !planet || mapIt == world.planetMaps.end() || !canOrderBuilding( world, factionId, planetId, *definition ) )
        {
            return std::nullopt;
        }
        SurfaceBuilding site = definition->surface;
        if( !findSurfaceBuildingPlacement( *planet, mapIt->second, site, occupiedSites( world, planetId ) ) )
        {
            return std::nullopt;
        }
        return planetMapTileCenter( *planet, mapIt->second, site.tileX, site.tileY );
    }

    bool WorldRules::placeBuildingAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position, BuildingType type )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, factionId, position, type );
        if( !preview || !preview->canPlace )
            return false;

        const BuildingDefinition* definition = buildingDefinition( type );
        if( !definition )
            return false;

        BuildingInstance building;
        building.tileX                   = preview->building.tileX;
        building.tileY                   = preview->building.tileY;
        building.visualWidthTiles        = preview->building.visualWidthTiles;
        building.visualHeightTiles       = preview->building.visualHeightTiles;
        building.visualPivotOffsetXTiles = preview->building.visualPivotOffsetXTiles;
        building.visualPivotOffsetYTiles = preview->building.visualPivotOffsetYTiles;
        building.footprint               = preview->building.footprint;
        building.id                      = world.nextBuildingId++;
        building.factionId               = factionId;
        building.type                    = type;

        ConstructionOrder order;
        order.id                  = building.id;
        order.planetId            = preview->planetId;
        order.factionId           = factionId;
        order.buildingType        = type;
        order.building            = building;
        order.requiredIndustry    = definition->industryRequired;
        order.accumulatedIndustry = 0;
        world.constructionQueues[ preview->planetId ].push_back( std::move( order ) );
        return true;
    }

    std::optional<PlacementPreview> WorldRules::previewColonization( const WorldState& world, std::uint32_t factionId,
                                                                     const Vec2& position ) const
    {
        const Faction* faction = world.findFaction( factionId );
        if( !faction )
            return std::nullopt;
        for( const Planet& planet : world.galaxy.planets() )
        {
            const double dx = position.x - planet.position.x;
            const double dy = position.y - planet.position.y;
            if( dx * dx + dy * dy > planet.radius * planet.radius || planet.ownerFactionId != 0 )
            {
                continue;
            }
            const auto mapIt = world.planetMaps.find( planet.id );
            if( mapIt == world.planetMaps.end() )
                return std::nullopt;
            std::vector<BuildingInstance>        noExistingBuildings;
            const std::optional<SurfaceBuilding> center = placementService_.findCommandCenter( planet, mapIt->second, noExistingBuildings );
            if( !center )
                return std::nullopt;
            return PlacementPreview{ *center,
                                     faction->resources.canAfford( { economy::kColonyCost } )
                                     && placementService_.canPlaceSurfaceBuilding( planet, mapIt->second, *center, noExistingBuildings ),
                                     planet.id };
        }
        return std::nullopt;
    }

    bool WorldRules::colonizePlanetAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const std::optional<PlacementPreview> preview = previewColonization( world, factionId, position );
        if( !preview || !preview->canPlace )
            return false;
        if( !colonizePlanet( world, preview->planetId, factionId ) )
            return false;

        // The preview has already confirmed that the faction can afford this.
        Faction* faction = world.findFaction( factionId );
        return faction && faction->resources.subtract( { economy::kColonyCost } );
    }

    bool WorldRules::cancelOrder( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t orderId )
    {
        const auto queueIt = world.constructionQueues.find( planetId );
        if( queueIt == world.constructionQueues.end() )
            return false;
        const auto removed = std::erase_if(
        queueIt->second, [ & ]( const ConstructionOrder& order ) { return order.id == orderId && order.factionId == factionId; } );
        if( queueIt->second.empty() )
            world.constructionQueues.erase( queueIt );
        return removed > 0;
    }

    bool WorldRules::cancelOrderAt( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const ConstructionOrder* order = findOrderAt( world, factionId, position );
        return order && cancelOrder( world, factionId, order->planetId, order->id );
    }

    bool WorldRules::demolishAt( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const BuildingInstance* building = findBuildingAt( world, factionId, position );
        if( !building )
            return cancelOrderAt( world, factionId, position );
        if( building->type == BuildingType::CommandCenter )
            return false;

        const std::uint32_t buildingId = building->id;
        for( auto& [ planetId, buildings ] : world.buildings )
        {
            (void)planetId;
            if( std::erase_if( buildings, [ buildingId ]( const BuildingInstance& candidate ) { return candidate.id == buildingId; } ) > 0 )
            {
                return true;
            }
        }
        return false;
    }

    bool WorldRules::selectResearch( WorldState& world, std::uint32_t factionId, Technology technology )
    {
        Faction* faction = world.findFaction( factionId );
        if( !faction || !canResearch( *faction, technology ) )
            return false;
        faction->currentResearch = technology;
        return true;
    }

    bool WorldRules::moveShips( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                const Vec2& destination )
    {
        bool moved = false;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship* ship = world.findShip( shipId );
            if( !ship || ship->factionId != factionId )
                continue;
            ship->destination    = destination;
            ship->hasDestination = true;
            moved                = true;
        }
        return moved;
    }

    void WorldRules::updateEconomy( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        for( auto& [ factionId, faction ] : world.factions )
        {
            double& accumulator = world.economyAccumulatorSeconds[ factionId ];
            accumulator += deltaSeconds;
            if( accumulator < 1.0 )
                continue;

            const int wholeSeconds = static_cast<int>( accumulator );
            accumulator -= static_cast<double>( wholeSeconds );

            const economy::EmpireOutput output = economy::empireOutput( world, factionId );
            faction.resources.add( { output.credits * wholeSeconds } );
            faction.researchPoints += output.research * wholeSeconds;
            advanceResearch( faction );
        }
    }

    void WorldRules::updateConstruction( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        for( auto it = world.constructionQueues.begin(); it != world.constructionQueues.end(); )
        {
            const std::uint32_t             planetId = it->first;
            std::vector<ConstructionOrder>& queue    = it->second;
            Planet*                         planet   = world.findPlanet( planetId );
            if( !planet || queue.empty() )
            {
                it = world.constructionQueues.erase( it );
                continue;
            }
            ConstructionOrder& order = queue.front();
            order.accumulatedIndustry += economy::colonyOutput( world, *planet ).industry * deltaSeconds;
            if( order.accumulatedIndustry >= order.requiredIndustry )
            {
                world.buildings[ planetId ].push_back( order.building );
                queue.erase( queue.begin() );
            }
            // An empty queue has no entry in the map.
            if( queue.empty() )
                it = world.constructionQueues.erase( it );
            else
                ++it;
        }
    }

} // namespace gm
