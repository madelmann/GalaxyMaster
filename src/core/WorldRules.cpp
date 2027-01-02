// library includes
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <unordered_map>
#include <variant>

// project includes
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "core/WorldRules.hpp"
#include "navigation/Movement.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/PlanetGenerator.hpp"
#include "world/Ships.hpp"
#include "world/SpecialSites.hpp"
#include "world/Technologies.hpp"

namespace gm
{
    namespace
    {

        // Free space between ships that wait next to each other.
        constexpr double kShipClearance = 0.3;

        // Distance that new ships keep from buildings, and between the places tried.
        constexpr double kBuildingGap   = 4.0;
        constexpr double kLaunchSpacing = 2.0;

        // A round area where no other ship may stop.
        struct Place
        {
            Vec2   mPosition{};
            double mRadius{ 0.0 };
        };

        // Pursuing ships stop at this share of their weapon range.
        constexpr double kPursuitRange = 0.8;

        // Something to fire at: a ship or a building.
        struct Target
        {
            std::uint32_t mShipId{ 0 };
            std::uint32_t mBuildingId{ 0 };
            Vec2          mPosition{};
            bool          mIsDefence{ false };
            std::uint32_t mFactionId{ 0 };
        };

        std::optional<Target> attackableBuilding( const WorldState& world, const Planet& planet, const Vec2& position );
        double                distanceBetween( const Vec2& a, const Vec2& b );
        Vec2 freePosition( const WorldState& world, const Vec2& centre, const Vec2& direction, double radius, double spacing,
                           const std::vector<Place>& taken );
        std::vector<BuildingInstance> occupiedSites( const WorldState& world, std::uint32_t planetId );
        std::optional<Target>         orderedBuilding( const WorldState& world, const Planet& planet, const Ship& ship );
        std::vector<Place> restingPlaces( const WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& ignoredIds );

        // Completes the chosen technology once the pooled research covers its cost.
        // Any surplus is lost, so that nothing can be saved up.
        void advanceResearch( const WorldState& world, Faction& faction )
        {
            if( !faction.mCurrentResearch )
                return;
            const TechnologyDefinition* definition = technologyDefinition( *faction.mCurrentResearch );
            if( !definition || faction.mResearchPoints < definition->mResearchRequired )
                return;
            faction.mResearchPoints = 0.0;
            faction.mTechnologies.push_back( definition->mTechnology );
            faction.mCurrentResearch = std::nullopt;
            if( definition->mTechnology != Technology::EnhancedRadar )
                return;
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                if( planet.mOwnerFactionId == faction.mId )
                    explore( faction, world.mGalaxy.planets(), planet.mPosition, planetSight( faction, planet ) );
            }
        }

        // Steers a ship that attacks a planet into range of its next target there.
        void approachAttackedPlanet( const WorldState& world, Ship& ship )
        {
            if( ship.mAttackedPlanetId == 0 )
                return;
            const Planet*               planet     = world.findPlanet( ship.mAttackedPlanetId );
            const ShipDefinition*       definition = shipDefinition( ship.mType );
            const std::optional<Target> target     = planet && definition
                                                 && diplomacy::canAttack( world, ship.mFactionId, planet->mOwnerFactionId )
                                                     ? orderedBuilding( world, *planet, ship )
                                                     : std::nullopt;
            if( !target )
            {
                ship.mAttackedPlanetId = 0;
                ship.mTargetBuildingId = 0;
                ship.mHasDestination   = false;
                return;
            }
            ship.mDestination    = target->mPosition;
            ship.mHasDestination = surfaceDistance( ship.mPosition, target->mPosition ) > definition->mWeaponRange * kPursuitRange;
        }

        // The planet's defence nearest to this position. Without any defence left, its
        // command centre.
        std::optional<Target> attackableBuilding( const WorldState& world, const Planet& planet, const Vec2& position )
        {
            std::optional<Target> best;
            const auto            buildingsIt = world.mBuildings.find( planet.mId );
            if( buildingsIt == world.mBuildings.end() )
                return best;
            for( const BuildingInstance& building : buildingsIt->second )
            {
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                const bool                isCentre   = building.mType == BuildingType::CommandCenter;
                if( !definition || definition->mHitPoints <= 0.0 || ( !isCentre && definition->mWeaponRange <= 0.0 ) )
                    continue;
                const Target candidate{ 0, building.mId, WorldRules::buildingPosition( world, planet, building ), !isCentre,
                                        planet.mOwnerFactionId };
                if( !best || ( candidate.mIsDefence && !best->mIsDefence )
                    || ( candidate.mIsDefence == best->mIsDefence
                         && surfaceDistance( candidate.mPosition, position ) < surfaceDistance( best->mPosition, position ) ) )
                {
                    best = candidate;
                }
            }
            return best;
        }

        // Picks another place near the destination if a ship has stopped there meanwhile.
        void avoidTakenDestination( const WorldState& world, Ship& ship )
        {
            constexpr double kLookAhead = 4.0; // In ship radii.
            if( distanceBetween( ship.mPosition, ship.mDestination ) > kLookAhead * ship.mRadius )
                return;
            const bool taken = std::any_of( world.mShips.begin(), world.mShips.end(), [ &ship ]( const auto& entry ) {
                const Ship& other = entry.second;
                return other.mId != ship.mId && !other.mHasDestination
                       && distanceBetween( other.mPosition, ship.mDestination ) < other.mRadius + ship.mRadius;
            } );
            if( taken )
            {
                ship.mDestination = freePosition( world, ship.mDestination, { 1.0, 0.0 }, ship.mRadius, 2.0 * ship.mRadius + kShipClearance,
                                                  restingPlaces( world, ship.mFactionId, { ship.mId } ) );
            }
        }

        // Everything about an order except its site.
        bool canOrderBuilding( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                               const BuildingDefinition& definition )
        {
            const Faction* faction = world.findFaction( factionId );
            const Planet*  planet  = world.findPlanet( planetId );
            return faction && planet && planet->mOwnerFactionId == factionId && !faction->mResources.isExhausted()
                   && faction->mResources.mCredits >= WorldRules::orderPrice( *faction, definition.mPrice )
                   && isUnlocked( *faction, definition ) && world.hasBuilding( planetId, BuildingType::CommandCenter )
                   && !WorldRules::isBuildQueueFull( world, planetId )
                   && ( definition.mType != BuildingType::CommandCenter || !world.hasBuilding( planetId, BuildingType::CommandCenter ) );
        }

        // Space beyond the outermost planets that ships can still reach.
        constexpr double kGalaxyMargin = 50.0;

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

        // Something new is built here.
        void clearRuins( WorldState& world, std::uint32_t planetId, const SurfaceBuilding& building )
        {
            const auto it = world.mRuins.find( planetId );
            if( it == world.mRuins.end() )
                return;
            std::erase_if( it->second, [ &building ]( const Ruin& ruin ) { return footprintsOverlap( ruin, building ); } );
            if( it->second.empty() )
                world.mRuins.erase( it );
        }

        Destruction destructionOf( const WorldState& world, const Planet& planet, const BuildingInstance& building )
        {
            const auto   mapIt = world.mPlanetMaps.find( planet.mId );
            const double tiles = std::max( building.mVisualWidthTiles, building.mVisualHeightTiles ) * 0.5;
            const double size  = mapIt != world.mPlanetMaps.end() ? 2.0 * planet.mRadius / mapIt->second.mSize : 1.0;
            return { WorldRules::buildingPosition( world, planet, building ), tiles * size, planet.mOwnerFactionId, planet.mId,
                     building.mType };
        }

        double distanceBetween( const Vec2& a, const Vec2& b )
        {
            return std::hypot( a.mX - b.mX, a.mY - b.mY );
        }

        // Without its command centre a planet cannot build anything, and without any
        // defence as well nobody holds it. Its other buildings wait for a new owner.
        void dropUnheldPlanet( WorldState& world, std::uint32_t planetId )
        {
            Planet* planet = world.findPlanet( planetId );
            if( !planet || world.hasBuilding( planetId, BuildingType::CommandCenter ) )
                return;
            world.mConstructionQueues.erase( planetId );
            std::erase_if( world.mShipQueues, [ planetId ]( const auto& entry ) { return entry.second.front().mPlanetId == planetId; } );
            if( attackableBuilding( world, *planet, planet->mPosition ) )
                return;
            planet->mLastOwnerFactionId = planet->mOwnerFactionId;
            planet->mOwnerFactionId     = 0;
            for( BuildingInstance& building : world.mBuildings[ planetId ] )
            {
                building.mFactionId  = 0;
                building.mIsRepaired = false;
            }
        }

        // The free position for a ship of this radius that is nearest the centre,
        // searched in rings
        // with this spacing. They start in this direction.
        Vec2 freePosition( const WorldState& world, const Vec2& centre, const Vec2& direction, double radius, double spacing,
                           const std::vector<Place>& taken )
        {
            constexpr int    kMaxRings = 40;
            constexpr double kFullTurn = 6.28318530718;
            for( int ring = 0; ring < kMaxRings; ++ring )
            {
                const int places = std::max( 6 * ring, 1 );
                for( int i = 0; i < places; ++i )
                {
                    const double angle    = std::atan2( direction.mY, direction.mX ) + kFullTurn * i / places;
                    const Vec2   position = centre + Vec2{ std::cos( angle ), std::sin( angle ) } * ( ring * spacing );
                    if( std::abs( position.mX ) > world.mHalfExtent.mX || std::abs( position.mY ) > world.mHalfExtent.mY )
                        continue;
                    if( std::none_of( taken.begin(), taken.end(), [ & ]( const Place& place ) {
                            return distanceBetween( position, place.mPosition ) < radius + place.mRadius;
                        } ) )
                    {
                        return position;
                    }
                }
            }
            return centre;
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

        // Puts a completed ship into space beside its Starport.
        void launchShip( WorldState& world, const Planet& planet, std::uint32_t starportId, std::uint32_t factionId, ShipType type )
        {
            const ShipDefinition*   definition = shipDefinition( type );
            Faction*                faction    = world.findFaction( factionId );
            const BuildingInstance* starport   = world.findBuilding( planet.mId, starportId );
            const auto              mapIt      = world.mPlanetMaps.find( planet.mId );
            if( !definition || !faction || !starport || mapIt == world.mPlanetMaps.end() )
                return;
            Ship ship;
            ship.mId          = world.mNextShipId++;
            ship.mFactionId   = factionId;
            ship.mName        = definition->mName + " " + std::to_string( ship.mId );
            ship.mSpeed       = definition->mSpeed;
            ship.mSensorRange = definition->mSensorRange;
            ship.mRadius      = definition->mRadius;
            ship.mType        = type;
            ship.mHitPoints   = definition->mHitPoints;

            // Towards the planet's centre, so that ships do not start beyond its rim.
            const Vec2   port      = planetMapTileCenter( planet, mapIt->second, starport->mTileX, starport->mTileY );
            const Vec2   inwards   = planet.mPosition - port;
            const double length    = std::hypot( inwards.mX, inwards.mY );
            const Vec2   direction = length > 0.0 ? inwards * ( 1.0 / length ) : Vec2{ 1.0, 0.0 };
            // Buildings stay uncovered, so that they can still be clicked.
            std::vector<Place> taken;
            for( const BuildingInstance& building : occupiedSites( world, planet.mId ) )
            {
                const double halfSize = building.mVisualWidthTiles * planet.mRadius / mapIt->second.mSize;
                taken.push_back( { planetMapTileCenter( planet, mapIt->second, building.mTileX, building.mTileY ),
                                   halfSize + kBuildingGap - ship.mRadius } );
            }
            for( const auto& [ otherId, other ] : world.mShips )
            {
                (void)otherId;
                taken.push_back( { other.mPosition, other.mRadius } );
            }
            ship.mPosition = freePosition( world, port, direction, ship.mRadius, kLaunchSpacing, taken );
            explore( *faction, world.mGalaxy.planets(), ship.mPosition, ship.mSensorRange );
            world.mShips.emplace( ship.mId, std::move( ship ) );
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

        void leaveRuin( WorldState& world, const Planet& planet, const BuildingInstance& building )
        {
            // The buildings of an abandoned planet keep the look of its last owner.
            const Faction* owner = world.findFaction( planet.mOwnerFactionId != 0 ? planet.mOwnerFactionId : planet.mLastOwnerFactionId );
            Ruin           ruin;
            static_cast<SurfaceBuilding&>( ruin ) = building;
            ruin.mType                            = building.mType;
            ruin.mSpecies                         = owner ? owner->mSpecies.mHomeworldType : PlanetType::Thea;
            world.mRuins[ planet.mId ].push_back( std::move( ruin ) );
        }

        // What a ship that attacks this planet aims at: the building it was sent to, or the
        // next one if it was sent to the whole planet.
        std::optional<Target> orderedBuilding( const WorldState& world, const Planet& planet, const Ship& ship )
        {
            if( ship.mTargetBuildingId == 0 )
                return attackableBuilding( world, planet, ship.mPosition );
            const BuildingInstance* building = world.findBuilding( planet.mId, ship.mTargetBuildingId );
            if( !building )
                return std::nullopt;
            return Target{ 0, building->mId, WorldRules::buildingPosition( world, planet, *building ),
                           building->mType != BuildingType::CommandCenter, planet.mOwnerFactionId };
        }

        // Gives every faction the same starting conditions and its species' biome. Types
        // are swapped with an unclaimed planet where possible so the configured biome
        // counts are preserved.
        void prepareHomeworlds( Galaxy& galaxy, MatchSetup& setup )
        {
            const auto isHomeworld = [ & ]( std::uint32_t planetId ) {
                return std::any_of( setup.mFactions.begin(), setup.mFactions.end(),
                                    [ & ]( const MatchFactionSetup& faction ) { return faction.mHomeworldId == planetId; } );
            };
            for( MatchFactionSetup& faction : setup.mFactions )
            {
                Planet* homeworld = galaxy.findPlanet( faction.mHomeworldId );
                if( !homeworld )
                    continue;
                if( faction.mIsNeutral )
                {
                    faction.mSpecies = { planetTypeName( homeworld->mType ), homeworld->mType };
                    faction.mName    = faction.mSpecies.mName + " Natives";
                    continue;
                }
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

        // Steers a ship with a target into weapon range and lets it hold there.
        void pursueTarget( const WorldState& world, Ship& ship )
        {
            if( ship.mTargetShipId == 0 )
                return;
            const Ship*           target     = world.findShip( ship.mTargetShipId );
            const ShipDefinition* definition = shipDefinition( ship.mType );
            if( !target || !definition || !diplomacy::canAttack( world, ship.mFactionId, target->mFactionId )
                || !WorldRules::isInSight( world, ship.mFactionId, target->mPosition ) )
            {
                ship.mTargetShipId   = 0;
                ship.mHasDestination = false;
                return;
            }
            ship.mDestination    = target->mPosition;
            ship.mHasDestination = distanceBetween( ship.mPosition, target->mPosition ) > definition->mWeaponRange * kPursuitRange;
        }

        // Where the other ships known to this faction wait or are about to stop.
        // For orders of buildings and ships.
        template <typename Order>
        void refund( WorldState& world, const Order& order )
        {
            if( Faction* faction = world.findFaction( order.mFactionId ) )
                faction->mResources.mCredits += order.mPaidCredits;
        }

        std::vector<Place> restingPlaces( const WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& ignoredIds )
        {
            std::vector<Place> places;
            for( const auto& [ shipId, ship ] : world.mShips )
            {
                if( std::find( ignoredIds.begin(), ignoredIds.end(), shipId ) != ignoredIds.end() )
                    continue;
                if( ship.mFactionId == factionId )
                    places.push_back( { ship.mHasDestination ? ship.mDestination : ship.mPosition, ship.mRadius } );
                else if( !ship.mHasDestination && WorldRules::isInSight( world, factionId, ship.mPosition ) )
                    places.push_back( { ship.mPosition, ship.mRadius } );
            }
            return places;
        }

        // Ends the research routes that are no longer possible and moves the credits of the
        // others. Returns the research that each faction gains or gives away in this time.
        std::map<std::uint32_t, double> settleResearch( WorldState& world, double seconds )
        {
            std::erase_if( world.mResearchRoutes, [ &world ]( const ResearchRoute& route ) { return !trade::isValid( world, route ); } );
            const std::vector<trade::RouteState> states = trade::researchRouteStates( world );
            std::map<std::uint32_t, double>      research;
            for( std::size_t i = 0; i < states.size(); ++i )
            {
                const ResearchRoute& route  = world.mResearchRoutes[ i ];
                const double         amount = states[ i ].mAmount * seconds;
                research[ route.mBuyerFactionId ] += amount;
                research[ route.mSellerFactionId ] -= amount;
                const double price = amount * states[ i ].mPrice;
                world.findFaction( route.mBuyerFactionId )->mResources.mCredits -= price;
                world.findFaction( route.mSellerFactionId )->mResources.mCredits += price;
            }
            return research;
        }

        // The buildings that their owners have chosen for repair. Each has the same rate,
        // whatever the output of its planet.
        void repairOrdered( WorldState& world, double deltaSeconds )
        {
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                const auto buildingsIt = world.mBuildings.find( planet.mId );
                if( buildingsIt == world.mBuildings.end() )
                    continue;
                for( BuildingInstance& building : buildingsIt->second )
                {
                    Faction* owner = building.mIsRepaired ? world.findFaction( building.mFactionId ) : nullptr;
                    if( !owner )
                        continue;
                    double&      credits    = owner->mResources.mCredits;
                    const double affordable = std::max( credits, 0.0 ) / WorldRules::kRepairCreditsPerHitPoint;
                    const double amount     = std::min( { WorldRules::kOrderedRepairRate * deltaSeconds, building.mDamage, affordable } );
                    building.mDamage -= amount;
                    building.mIsRepaired = building.mDamage > 0.0;
                    // Rounding must not take more than the last credit.
                    credits = std::max( credits - amount * WorldRules::kRepairCreditsPerHitPoint, std::min( credits, 0.0 ) );
                }
            }
        }

        // Whether any completed building on the planet can repair ships.
        bool repairsShips( const WorldState& world, const Planet& planet )
        {
            const auto it = world.mBuildings.find( planet.mId );
            return it != world.mBuildings.end()
                   && std::any_of( it->second.begin(), it->second.end(), []( const BuildingInstance& building ) {
                          const BuildingDefinition* definition = buildingDefinition( building.mType );
                          return definition && ( definition->mRepairRate > 0.0 || definition->mShipRepairRate > 0.0 );
                      } );
        }

        // Ends the routes that are no longer possible and moves the credits of the others.
        // Returns the industry that each planet gains or gives away in this step.
        std::map<std::uint32_t, double> settleTrade( WorldState& world, double deltaSeconds )
        {
            std::erase_if( world.mTradeRoutes, [ &world ]( const TradeRoute& route ) { return !trade::isValid( world, route ); } );
            const std::vector<trade::RouteState> states = trade::routeStates( world );
            std::map<std::uint32_t, double>      industry;
            for( std::size_t i = 0; i < states.size(); ++i )
            {
                const TradeRoute& route  = world.mTradeRoutes[ i ];
                const double      amount = states[ i ].mAmount * deltaSeconds;
                industry[ route.mReceiverPlanetId ] += amount;
                industry[ route.mSellerPlanetId ] -= amount;
                const double price = amount * states[ i ].mPrice;
                world.findFaction( route.mBuyerFactionId )->mResources.mCredits -= price;
                world.findFaction( route.mSellerFactionId )->mResources.mCredits += price;
            }
            return industry;
        }

        // The rival ship to fire at, or null if none is in range: the ordered one, then the
        // nearest of the preferred type, then the nearest.
        // The distance is measured with this function.
        const Ship* shipInRange( const WorldState& world, std::uint32_t factionId, const Vec2& position, double range,
                                 double ( *measure )( const Vec2&, const Vec2& ), std::uint32_t preferredId = 0,
                                 std::optional<ShipType> preferredType = std::nullopt )
        {
            const Ship* nearest         = nullptr;
            double      nearestDistance = range;
            for( const auto& [ shipId, ship ] : world.mShips )
            {
                const double distance = measure( position, ship.mPosition );
                if( ship.mFactionId == factionId || distance > range )
                    continue;
                if( shipId == preferredId )
                    return &ship;
                if( !diplomacy::isAtWar( world, factionId, ship.mFactionId ) )
                    continue;
                // The map has no fixed order; equal distances go to the older ship.
                const bool isPreferred  = ship.mType == preferredType;
                const bool hasPreferred = nearest && nearest->mType == preferredType;
                if( !nearest || ( isPreferred && !hasPreferred )
                    || ( isPreferred == hasPreferred
                         && ( distance < nearestDistance || ( distance == nearestDistance && shipId < nearest->mId ) ) ) )
                {
                    nearest         = &ship;
                    nearestDistance = distance;
                }
            }
            return nearest;
        }

        // What an armed ship fires at now, if anything is in range.
        std::optional<Target> targetInRange( const WorldState& world, const Ship& shooter, double range )
        {
            const Ship* ship = shipInRange( world, shooter.mFactionId, shooter.mPosition, range, distanceBetween, shooter.mTargetShipId,
                                            shipDefinition( shooter.mType )->mStrongAgainst );
            if( ship && ship->mId == shooter.mTargetShipId )
                return Target{ ship->mId, 0, ship->mPosition, false, ship->mFactionId };

            // A single building that the ship was sent to comes before everything else.
            const Planet* attacked = world.findPlanet( shooter.mAttackedPlanetId );
            if( attacked && shooter.mTargetBuildingId != 0 )
            {
                const std::optional<Target> building = orderedBuilding( world, *attacked, shooter );
                if( building && surfaceDistance( building->mPosition, shooter.mPosition ) <= range )
                    return building;
            }
            const std::uint32_t   attackedId = shooter.mTargetBuildingId == 0 ? shooter.mAttackedPlanetId : 0;
            std::optional<Target> defence;
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                const bool isTarget = planet.mId == attackedId || diplomacy::isAtWar( world, shooter.mFactionId, planet.mOwnerFactionId );
                if( !isTarget || planet.mOwnerFactionId == 0 || planet.mOwnerFactionId == shooter.mFactionId
                    || surfaceDistance( planet.mPosition, shooter.mPosition ) > planet.mRadius + range )
                {
                    continue;
                }
                const std::optional<Target> candidate = attackableBuilding( world, planet, shooter.mPosition );
                if( !candidate || surfaceDistance( candidate->mPosition, shooter.mPosition ) > range )
                    continue;
                // The command centre is only a target when the planet is under attack.
                if( candidate->mIsDefence ? !defence || !defence->mIsDefence
                                            || surfaceDistance( candidate->mPosition, shooter.mPosition )
                                               < surfaceDistance( defence->mPosition, shooter.mPosition )
                                          : planet.mId == attackedId && !defence )
                {
                    defence = candidate;
                }
            }
            const bool shipFirst = ship
                                   && ( !defence || !defence->mIsDefence
                                        || distanceBetween( ship->mPosition, shooter.mPosition )
                                           <= surfaceDistance( defence->mPosition, shooter.mPosition ) );
            return shipFirst ? Target{ ship->mId, 0, ship->mPosition, false, ship->mFactionId } : defence;
        }

    } // namespace

    bool WorldRules::apply( WorldState& world, const AnswerPeace& command )
    {
        return diplomacy::answerPeace( world, command.mControllerId, command.mFactionId, command.mAccepts, command.mPrice );
    }

    bool WorldRules::apply( WorldState& world, const AttackBuilding& command )
    {
        return attackBuilding( world, command.mControllerId, command.mShipIds, command.mPlanetId, command.mBuildingId );
    }

    bool WorldRules::apply( WorldState& world, const AttackPlanet& command )
    {
        return attackPlanet( world, command.mControllerId, command.mShipIds, command.mPlanetId );
    }

    bool WorldRules::apply( WorldState& world, const AttackShip& command )
    {
        return attackShip( world, command.mControllerId, command.mShipIds, command.mTargetShipId );
    }

    bool WorldRules::apply( WorldState& world, const BuildShip& command )
    {
        return buildShip( world, command.mControllerId, command.mPlanetId, command.mStarportId, command.mType );
    }

    bool WorldRules::apply( WorldState& world, const CancelConstruction& command )
    {
        return cancelOrder( world, command.mControllerId, command.mPlanetId, command.mOrderId );
    }

    bool WorldRules::apply( WorldState& world, const ColonizePlanet& command )
    {
        return sendColonyShip( world, command.mControllerId, command.mShipId, command.mPlanetId );
    }

    bool WorldRules::apply( WorldState& world, const DemolishBuilding& command )
    {
        return demolishAt( world, command.mControllerId, command.mWorldPosition );
    }

    bool WorldRules::apply( WorldState& world, const MoveShips& command )
    {
        return moveShips( world, command.mControllerId, command.mShipIds, command.mDestination );
    }

    bool WorldRules::apply( WorldState& world, const OfferPeace& command )
    {
        return diplomacy::offerPeace( world, command.mControllerId, command.mFactionId, command.mCredits );
    }

    bool WorldRules::apply( WorldState& world, const PlaceBuilding& command )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, command.mControllerId, command.mWorldPosition,
                                                                         command.mType );
        return preview && preview->mPlanetId == command.mPlanetId
               && placeBuildingAtWorldPosition( world, command.mControllerId, command.mWorldPosition, command.mType );
    }

    bool WorldRules::apply( WorldState& world, const RepairBuilding& command )
    {
        return repairAt( world, command.mControllerId, command.mWorldPosition, command.mStarts );
    }

    bool WorldRules::apply( WorldState& world, const ScrapShip& command )
    {
        return scrapShip( world, command.mControllerId, command.mShipId );
    }

    bool WorldRules::apply( WorldState& world, const SelectResearch& command )
    {
        return selectResearch( world, command.mControllerId, command.mTechnology );
    }

    bool WorldRules::apply( WorldState& world, const SetAttitude& command )
    {
        return diplomacy::setAttitude( world, command.mControllerId, command.mFactionId, command.mAttitude );
    }

    bool WorldRules::apply( WorldState& world, const SetResearchOffer& command )
    {
        Faction* faction = world.findFaction( command.mControllerId );
        if( !faction || !std::isfinite( command.mAmount ) || command.mAmount < 0.0 || !trade::isPrice( command.mPrice ) )
            return false;
        faction->mResearchOffer = command.mAmount;
        faction->mResearchPrice = command.mPrice;
        return true;
    }

    bool WorldRules::apply( WorldState& world, const SetResearchRoute& command )
    {
        return setResearchRoute( world, command.mControllerId, command.mSellerFactionId, command.mAmount, command.mPrice );
    }

    bool WorldRules::apply( WorldState& world, const SetTradeOffer& command )
    {
        Planet* planet = world.findPlanet( command.mPlanetId );
        if( !planet || planet->mOwnerFactionId != command.mControllerId || !std::isfinite( command.mAmount ) || command.mAmount < 0.0
            || !trade::isPrice( command.mPrice ) )
            return false;
        planet->mIndustryOffer = command.mAmount;
        planet->mIndustryPrice = command.mPrice;
        return true;
    }

    bool WorldRules::apply( WorldState& world, const SetTradeRoute& command )
    {
        return setTradeRoute( world, command.mControllerId, command.mSellerPlanetId, command.mReceiverPlanetId, command.mAmount,
                              command.mPrice );
    }

    bool WorldRules::attackBuilding( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                     std::uint32_t planetId, std::uint32_t buildingId )
    {
        const BuildingInstance*   building   = world.findBuilding( planetId, buildingId );
        const BuildingDefinition* definition = building ? buildingDefinition( building->mType ) : nullptr;
        if( !definition || definition->mHitPoints <= 0.0 || !attackPlanet( world, factionId, shipIds, planetId ) )
            return false;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship* ship = world.findShip( shipId );
            if( ship && ship->mFactionId == factionId && ship->mAttackedPlanetId == planetId )
                ship->mTargetBuildingId = buildingId;
        }
        return true;
    }

    bool WorldRules::attackPlanet( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                   std::uint32_t planetId )
    {
        const Faction* faction = world.findFaction( factionId );
        const Planet*  planet  = world.findPlanet( planetId );
        if( !faction || !planet || !diplomacy::canAttack( world, factionId, planet->mOwnerFactionId )
            || !hasDiscovered( *faction, planetId ) )
            return false;
        bool attacking = false;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship*                 ship       = world.findShip( shipId );
            const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
            if( !definition || ship->mFactionId != factionId || definition->mWeaponRange <= 0.0 )
                continue;
            ship->mAttackedPlanetId = planetId;
            ship->mTargetBuildingId = 0;
            ship->mTargetPlanetId   = 0;
            ship->mTargetShipId     = 0;
            attacking               = true;
        }
        return attacking;
    }

    bool WorldRules::attackShip( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                 std::uint32_t targetShipId )
    {
        const Ship* target = world.findShip( targetShipId );
        if( !target || !diplomacy::canAttack( world, factionId, target->mFactionId ) || !isInSight( world, factionId, target->mPosition ) )
            return false;
        bool attacking = false;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship*                 ship       = world.findShip( shipId );
            const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
            if( !definition || ship->mFactionId != factionId || definition->mWeaponRange <= 0.0 )
                continue;
            ship->mTargetShipId     = targetShipId;
            ship->mTargetPlanetId   = 0;
            ship->mAttackedPlanetId = 0;
            ship->mTargetBuildingId = 0;
            attacking               = true;
        }
        return attacking;
    }

    Vec2 WorldRules::buildingPosition( const WorldState& world, const Planet& planet, const SurfaceBuilding& building )
    {
        const auto mapIt = world.mPlanetMaps.find( planet.mId );
        if( mapIt == world.mPlanetMaps.end() )
            return planet.mPosition;
        const double tileSize = 2.0 * planet.mRadius / mapIt->second.mSize;
        return planetMapTileCenter( planet, mapIt->second, building.mTileX, building.mTileY )
               + gridToGalaxy( { building.mVisualPivotOffsetXTiles * tileSize, building.mVisualPivotOffsetYTiles * tileSize } );
    }

    bool WorldRules::buildShip( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t starportId, ShipType type )
    {
        const ShipDefinition*   definition = shipDefinition( type );
        Faction*                faction    = world.findFaction( factionId );
        const Planet*           planet     = world.findPlanet( planetId );
        const BuildingInstance* starport   = world.findBuilding( planetId, starportId );
        if( !definition || !faction || !planet || planet->mOwnerFactionId != factionId || faction->mResources.isExhausted() || !starport
            || starport->mType != definition->mBuiltAt || !world.hasBuilding( planetId, BuildingType::CommandCenter )
            || isShipQueueFull( world, starportId ) || faction->mResources.mCredits < orderPrice( *faction, definition->mPrice )
            || !isUnlocked( *faction, *definition ) )
        {
            return false;
        }
        const double price = orderPrice( *faction, definition->mPrice );
        // With the debug shortcut it is completed in the next step.
        const double industry = faction->mShortcuts.mInstantShips ? definition->mIndustryRequired : 0.0;
        faction->mResources.mCredits -= price;
        world.mShipQueues[ starportId ].push_back(
        { world.mNextBuildingId++, planetId, factionId, type, definition->mIndustryRequired, industry, price } );
        return true;
    }

    bool WorldRules::cancelOrder( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t orderId )
    {
        const auto isOrder = [ & ]( const auto& order ) {
            return order.mId == orderId && order.mPlanetId == planetId && order.mFactionId == factionId;
        };
        std::size_t removed = 0;
        for( auto& [ queuePlanetId, queue ] : world.mConstructionQueues )
        {
            (void)queuePlanetId;
            for( const ConstructionOrder& order : queue )
            {
                if( isOrder( order ) )
                    refund( world, order );
            }
            removed += std::erase_if( queue, isOrder );
        }
        for( auto& [ starportId, queue ] : world.mShipQueues )
        {
            (void)starportId;
            for( const ShipOrder& order : queue )
            {
                if( isOrder( order ) )
                    refund( world, order );
            }
            removed += std::erase_if( queue, isOrder );
        }
        // An empty queue has no entry in its map.
        std::erase_if( world.mConstructionQueues, []( const auto& entry ) { return entry.second.empty(); } );
        std::erase_if( world.mShipQueues, []( const auto& entry ) { return entry.second.empty(); } );
        return removed > 0;
    }

    bool WorldRules::cancelOrderAt( WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const ConstructionOrder* order = findOrderAt( world, factionId, position );
        return order && cancelOrder( world, factionId, order->mPlanetId, order->mId );
    }

    bool WorldRules::canColonize( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId ) const
    {
        const Faction* faction = world.findFaction( factionId );
        const Planet*  planet  = world.findPlanet( planetId );
        const auto     mapIt   = world.mPlanetMaps.find( planetId );
        if( !faction || !planet || !hasDiscovered( *faction, planetId ) || mapIt == world.mPlanetMaps.end()
            || world.hasBuilding( planetId, BuildingType::CommandCenter )
            || ( planet->mOwnerFactionId != 0 && planet->mOwnerFactionId != factionId ) )
        {
            return false;
        }
        return mPlacementService.canPlaceCommandCenter( *planet, mapIt->second, occupiedSites( world, planetId ) );
    }

    bool WorldRules::colonizePlanet( WorldState& world, std::uint32_t planetId, std::uint32_t factionId )
    {
        Planet* planet = world.mGalaxy.findPlanet( planetId );
        if( !planet )
            return false;
        if( planet->mOwnerFactionId == factionId && world.hasBuilding( planetId, BuildingType::CommandCenter ) )
            return false;

        // Reject planets without a command-centre site before changing any state.
        if( !world.hasBuilding( planetId, BuildingType::CommandCenter ) )
        {
            const auto mapIt = world.mPlanetMaps.find( planetId );
            if( mapIt == world.mPlanetMaps.end()
                || !mPlacementService.canPlaceCommandCenter( *planet, mapIt->second, world.mBuildings[ planetId ] ) )
            {
                return false;
            }
        }

        for( BuildingInstance& building : world.mBuildings[ planetId ] )
        {
            building.mFactionId  = factionId;
            building.mIsRepaired = false;
        }
        planet->mOwnerFactionId = factionId;
        planet->mIndustryOffer  = 0.0;
        planet->mIndustryPrice  = kDefaultTradePrice;
        world.mConstructionQueues.erase( planetId );
        std::erase_if( world.mShipQueues, [ planetId ]( const auto& entry ) { return entry.second.front().mPlanetId == planetId; } );
        if( Faction* faction = world.findFaction( factionId ) )
            explore( *faction, world.mGalaxy.planets(), planet->mPosition, planetSight( *faction, *planet ) );
        return placeCommandCenter( world, planetId );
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
            if( std::erase_if( buildings, [ buildingId ]( const BuildingInstance& candidate ) { return candidate.mId == buildingId; } ) == 0 )
                continue;
            // The orders of a Starport go with it.
            if( const auto queueIt = world.mShipQueues.find( buildingId ); queueIt != world.mShipQueues.end() )
            {
                for( const ShipOrder& order : queueIt->second )
                    refund( world, order );
                world.mShipQueues.erase( queueIt );
            }
            dropUnheldPlanet( world, planetId );
            return true;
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
        site.mTileX          = mapIt->second.mSize / 2;
        site.mTileY          = mapIt->second.mSize / 2;
        if( const BuildingInstance* centre = world.findBuildingOfType( planetId, BuildingType::CommandCenter ) )
        {
            site.mTileX = centre->mTileX;
            site.mTileY = centre->mTileY;
        }
        const std::optional<SurfaceBuilding> found = mPlacementService.findSite( *planet, mapIt->second, site,
                                                                                 occupiedSites( world, planetId ) );
        if( !found )
            return std::nullopt;
        return planetMapTileCenter( *planet, mapIt->second, found->mTileX, found->mTileY );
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
        world.mHalfExtent = { setup.mGalaxy.mHalfWidth + kGalaxyMargin, setup.mGalaxy.mHalfHeight + kGalaxyMargin };

        for( const Planet& planet : world.mGalaxy.planets() )
        {
            PlanetMap        map;
            std::uint32_t    mapSeed = setup.mGalaxy.mSeed ^ ( planet.mId * 0x9E3779B9U );
            const int        mapSize = planetMapSizeForRadius( planet.mRadius );
            const SiteCounts sites   = siteCounts( planet, mapSize, mapSeed );
            if( !generatePlanetMap( map, planet.mType, mapSeed, mapSize, sites ) )
            {
                error = "Could not generate surface map.";
                return false;
            }
            // Every planet needs room for a command centre and for its special sites. A homeworld
            // that is mostly water and mountains would leave no room to play.
            const bool isSettled = std::any_of(
            setup.mFactions.begin(), setup.mFactions.end(),
            [ &planet ]( const MatchFactionSetup& faction ) { return faction.mHomeworldId == planet.mId; } );
            constexpr double kMinimumHomeworldLand = 0.6;
            constexpr int    kMaxMapAttempts       = 100;
            const auto       isUsable              = [ & ]() {
                if( !mPlacementService.canPlaceCommandCenter( planet, map, {} )
                    || map.mSites.size() != static_cast<std::size_t>( sites.total() ) )
                    return false;
                return !isSettled || landShare( planet, map ) >= kMinimumHomeworldLand;
            };
            for( int attempt = 1; attempt < kMaxMapAttempts && !isUsable(); ++attempt )
            {
                generatePlanetMap( map, planet.mType, ++mapSeed, mapSize, sites );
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
            faction.mIsNeutral   = factionSetup.mIsNeutral;
            faction.mExplored    = createExploredMap( world.mHalfExtent );

            // Everything beyond the homeworld has to be discovered by ships.
            Planet* homeworld = world.mGalaxy.findPlanet( faction.mHomeworldId );
            if( homeworld )
            {
                homeworld->mOwnerFactionId = faction.mId;
                explore( faction, world.mGalaxy.planets(), homeworld->mPosition, planetSight( faction, *homeworld ) );
            }
            world.mFactions.emplace( faction.mId, std::move( faction ) );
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

    bool WorldRules::isInRepairRange( const Planet& planet, const Vec2& position )
    {
        return surfaceDistance( planet.mPosition, position ) <= planet.mRadius;
    }

    bool WorldRules::isInSight( const WorldState& world, std::uint32_t factionId, const Vec2& position )
    {
        const auto isNear = [ & ]( const Vec2& from, double range ) {
            return std::hypot( position.mX - from.mX, position.mY - from.mY ) <= range;
        };
        const Faction*             faction = world.findFaction( factionId );
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::any_of( world.mShips.begin(), world.mShips.end(),
                            [ & ]( const auto& entry ) {
                                return entry.second.mFactionId == factionId && isNear( entry.second.mPosition, entry.second.mSensorRange );
                            } )
               || std::any_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
                      return faction && planet.mOwnerFactionId == factionId && isNear( planet.mPosition, planetSight( *faction, planet ) );
                  } );
    }

    bool WorldRules::isShipQueueFull( const WorldState& world, std::uint32_t starportId )
    {
        const auto it = world.mShipQueues.find( starportId );
        return it != world.mShipQueues.end() && it->second.size() >= kMaxBuildQueueLength;
    }

    bool WorldRules::isUnderRepair( const WorldState& world, const Ship& ship )
    {
        const ShipDefinition* definition = shipDefinition( ship.mType );
        const Faction*        faction    = world.findFaction( ship.mFactionId );
        if( !definition || !faction || ship.mHitPoints >= definition->mHitPoints || faction->mResources.mCredits <= 0.0 )
            return false;
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::any_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
            return planet.mOwnerFactionId == ship.mFactionId && isInRepairRange( planet, ship.mPosition ) && repairsShips( world, planet );
        } );
    }

    bool WorldRules::moveShips( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds,
                                const Vec2& destination )
    {
        std::vector<Ship*> ships;
        double             radius = 0.0;
        for( const std::uint32_t shipId : shipIds )
        {
            Ship* ship = world.findShip( shipId );
            if( !ship || ship->mFactionId != factionId || std::find( ships.begin(), ships.end(), ship ) != ships.end() )
                continue;
            ships.push_back( ship );
            radius = std::max( radius, ship->mRadius );
        }
        const Vec2         centre{ std::clamp( destination.mX, -world.mHalfExtent.mX, world.mHalfExtent.mX ),
                           std::clamp( destination.mY, -world.mHalfExtent.mY, world.mHalfExtent.mY ) };
        std::vector<Place> taken = restingPlaces( world, factionId, shipIds );
        const bool         moved = !ships.empty();
        std::vector<Vec2>  places;
        Vec2               middle{};
        for( const Ship* ship : ships )
        {
            places.push_back( freePosition( world, centre, { 1.0, 0.0 }, radius, 2.0 * radius + kShipClearance, taken ) );
            taken.push_back( { places.back(), radius } );
            middle = middle + ship->mPosition * ( 1.0 / static_cast<double>( ships.size() ) );
        }
        // The first ships to arrive take the far places, so that later ones need not
        // push through them.
        const Vec2 course = centre - middle;
        std::stable_sort( places.begin(), places.end(), [ &course ]( const Vec2& a, const Vec2& b ) {
            return a.mX * course.mX + a.mY * course.mY > b.mX * course.mX + b.mY * course.mY;
        } );
        for( const Vec2& place : places )
        {
            const auto first       = std::min_element( ships.begin(), ships.end(), [ &place ]( const Ship* a, const Ship* b ) {
                return distanceBetween( a->mPosition, place ) * b->mSpeed < distanceBetween( b->mPosition, place ) * a->mSpeed;
            } );
            Ship&      ship        = **first;
            ship.mDestination      = place;
            ship.mHasDestination   = true;
            ship.mTargetPlanetId   = 0;
            ship.mTargetShipId     = 0;
            ship.mAttackedPlanetId = 0;
            ship.mTargetBuildingId = 0;
            ship.mDetourSide       = 0.0;
            ships.erase( first );
        }
        return moved;
    }

    double WorldRules::orderPrice( const Faction& faction, double listPrice )
    {
        return faction.mShortcuts.mFreeOrders ? 0.0 : listPrice;
    }

    bool WorldRules::placeBuildingAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position, BuildingType type )
    {
        const std::optional<PlacementPreview> preview = previewBuilding( world, factionId, position, type );
        if( !preview || !preview->mCanPlace )
            return false;

        const BuildingDefinition* definition = buildingDefinition( type );
        Faction*                  faction    = world.findFaction( factionId );
        if( !definition || !faction )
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
        order.mId               = building.mId;
        order.mPlanetId         = preview->mPlanetId;
        order.mFactionId        = factionId;
        order.mBuildingType     = type;
        order.mBuilding         = building;
        order.mRequiredIndustry = definition->mIndustryRequired;
        // With the debug shortcut it is completed in the next step.
        order.mAccumulatedIndustry = faction->mShortcuts.mInstantBuildings ? definition->mIndustryRequired : 0.0;
        order.mPaidCredits         = orderPrice( *faction, definition->mPrice );
        faction->mResources.mCredits -= order.mPaidCredits;
        clearRuins( world, preview->mPlanetId, order.mBuilding );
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
        clearRuins( world, planetId, building );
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
            preview.mBuilding                      = definition->mSurface;
            preview.mBuilding.mTileX               = tileX;
            preview.mBuilding.mTileY               = tileY;
            std::vector<BuildingInstance> occupied = occupiedSites( world, planet.mId );
            preview.mCanPlace                      = canOrderBuilding( world, factionId, planet.mId, *definition );
            // Pointing at a weaker variant replaces it, if there is room around it.
            const BuildingInstance* older = findBuildingAt( world, factionId, position );
            if( older && canReplace( type, older->mType ) )
            {
                std::erase_if( occupied, [ older ]( const BuildingInstance& building ) { return building.mId == older->mId; } );
                const std::optional<SurfaceBuilding> site = mPlacementService.findReplacementSite( planet, mapIt->second, preview.mBuilding,
                                                                                                   *older, occupied );
                preview.mBuilding                         = site.value_or( preview.mBuilding );
                preview.mCanPlace                         = preview.mCanPlace && site;
                return preview;
            }
            // On a matching site the building takes the place that gives the bonus.
            isMovedOntoSite( planet, mapIt->second, preview.mBuilding, occupied );
            preview.mCanPlace = preview.mCanPlace
                                && mPlacementService.canPlaceSurfaceBuilding( planet, mapIt->second, preview.mBuilding, occupied );
            return preview;
        }
        return std::nullopt;
    }

    bool WorldRules::repairAt( WorldState& world, std::uint32_t factionId, const Vec2& position, bool starts )
    {
        const BuildingInstance* found = findBuildingAt( world, factionId, position );
        if( !found || found->mIsRepaired == starts || ( starts && found->mDamage <= 0.0 ) )
            return false;
        const std::uint32_t buildingId = found->mId;
        for( auto& [ planetId, buildings ] : world.mBuildings )
        {
            (void)planetId;
            for( BuildingInstance& building : buildings )
            {
                if( building.mId == buildingId )
                    building.mIsRepaired = starts;
            }
        }
        return true;
    }

    bool WorldRules::scrapShip( WorldState& world, std::uint32_t factionId, std::uint32_t shipId )
    {
        const Ship* ship = world.findShip( shipId );
        if( !ship || ship->mFactionId != factionId )
            return false;
        world.mShips.erase( shipId );
        return true;
    }

    bool WorldRules::selectResearch( WorldState& world, std::uint32_t factionId, Technology technology )
    {
        Faction* faction = world.findFaction( factionId );
        if( !faction || !canResearch( *faction, technology ) )
            return false;
        faction->mCurrentResearch = technology;
        if( faction->mShortcuts.mInstantResearch )
        {
            faction->mResearchPoints = technologyDefinition( technology )->mResearchRequired;
            advanceResearch( world, *faction );
        }
        return true;
    }

    bool WorldRules::sendColonyShip( WorldState& world, std::uint32_t factionId, std::uint32_t shipId, std::uint32_t planetId )
    {
        const Ship* ship = world.findShip( shipId );
        if( !ship || ship->mType != ShipType::ColonyShip || !canColonize( world, factionId, planetId )
            || !moveShips( world, factionId, { shipId }, world.findPlanet( planetId )->mPosition ) )
        {
            return false;
        }
        // The planet itself is the goal, even if ships are waiting above it.
        Ship& colonyShip           = *world.findShip( shipId );
        colonyShip.mDestination    = world.findPlanet( planetId )->mPosition;
        colonyShip.mTargetPlanetId = planetId;
        return true;
    }

    bool WorldRules::setResearchRoute( WorldState& world, std::uint32_t factionId, std::uint32_t sellerId, double amount, double price )
    {
        if( !std::isfinite( amount ) || amount < 0.0 || !trade::isPrice( price ) || !trade::canBuyResearchFrom( world, factionId, sellerId ) )
            return false;
        const auto it = std::find_if( world.mResearchRoutes.begin(), world.mResearchRoutes.end(), [ & ]( const ResearchRoute& route ) {
            return route.mBuyerFactionId == factionId && route.mSellerFactionId == sellerId;
        } );
        if( it == world.mResearchRoutes.end() )
        {
            if( amount == 0.0 )
                return false;
            world.mResearchRoutes.push_back( { factionId, sellerId, amount, price } );
        }
        else if( amount == 0.0 )
        {
            world.mResearchRoutes.erase( it );
        }
        else
        {
            *it = { factionId, sellerId, amount, price };
        }
        return true;
    }

    bool WorldRules::setTradeRoute( WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId,
                                    std::uint32_t receiverPlanetId, double amount, double price )
    {
        const Planet* seller   = world.findPlanet( sellerPlanetId );
        const Planet* receiver = world.findPlanet( receiverPlanetId );
        if( !std::isfinite( amount ) || amount < 0.0 || !trade::isPrice( price ) || !receiver || receiver->mOwnerFactionId != factionId
            || !trade::canBuyFrom( world, factionId, sellerPlanetId ) )
            return false;
        const auto it = std::find_if( world.mTradeRoutes.begin(), world.mTradeRoutes.end(), [ & ]( const TradeRoute& route ) {
            return route.mBuyerFactionId == factionId && route.mSellerPlanetId == sellerPlanetId;
        } );
        if( it == world.mTradeRoutes.end() )
        {
            if( amount == 0.0 )
                return false;
            world.mTradeRoutes.push_back( { factionId, seller->mOwnerFactionId, sellerPlanetId, receiverPlanetId, amount, price } );
        }
        else if( amount == 0.0 )
        {
            world.mTradeRoutes.erase( it );
        }
        else
        {
            *it = { factionId, seller->mOwnerFactionId, sellerPlanetId, receiverPlanetId, amount, price };
        }
        return true;
    }

    double WorldRules::shieldStrength( const WorldState& world, const Planet& planet )
    {
        const auto buildingsIt = world.mBuildings.find( planet.mId );
        if( buildingsIt == world.mBuildings.end() )
            return 0.0;
        double strength = 0.0;
        for( const BuildingInstance& building : buildingsIt->second )
        {
            const BuildingDefinition* definition = buildingDefinition( building.mType );
            strength                             = std::max( strength, definition ? definition->mShield : 0.0 );
        }
        return strength > 0.0 ? strength * economy::colonyOutput( world, planet ).mEfficiency : 0.0;
    }

    CombatEvents WorldRules::updateCombat( WorldState& world, double deltaSeconds )
    {
        CombatEvents events;
        if( deltaSeconds <= 0.0 )
            return events;

        std::unordered_map<std::uint32_t, double> shipDamage;
        std::unordered_map<std::uint32_t, double> buildingDamage;
        for( auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            const ShipDefinition* definition = shipDefinition( ship.mType );
            if( !definition || definition->mWeaponRange <= 0.0 )
                continue;
            ship.mReloadSeconds = std::max( ship.mReloadSeconds - deltaSeconds, 0.0 );
            if( ship.mReloadSeconds > 0.0 )
                continue;
            const std::optional<Target> target = targetInRange( world, ship, definition->mWeaponRange );
            if( !target )
                continue;
            // Without a war only an order can lead to this shot, and it starts one.
            if( !diplomacy::isAtWar( world, ship.mFactionId, target->mFactionId ) )
                diplomacy::startWar( world, ship.mFactionId, target->mFactionId );
            if( target->mShipId != 0 )
                shipDamage[ target->mShipId ] += shotDamage( *definition, world.findShip( target->mShipId )->mType );
            else
                buildingDamage[ target->mBuildingId ] += definition->mShotDamage * definition->mBuildingFactor;
            events.mShots.push_back(
            { ship.mPosition, target->mPosition, ship.mFactionId, target->mFactionId, target->mShipId == 0, ship.mType } );
            ship.mReloadSeconds   = definition->mReloadSeconds;
            ship.mShotPosition    = target->mPosition;
            const double distance = distanceBetween( ship.mPosition, target->mPosition );
            if( !ship.mHasDestination && distance > 0.0 )
                ship.mHeading = ( target->mPosition - ship.mPosition ) * ( 1.0 / distance );
        }
        for( auto& [ planetId, buildings ] : world.mBuildings )
        {
            const Planet* planet = world.findPlanet( planetId );
            if( !planet || planet->mOwnerFactionId == 0 )
                continue;
            for( BuildingInstance& building : buildings )
            {
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                if( !definition || definition->mWeaponRange <= 0.0 )
                    continue;
                building.mReloadSeconds = std::max( building.mReloadSeconds - deltaSeconds, 0.0 );
                if( building.mReloadSeconds > 0.0 )
                    continue;
                const Ship* target = shipInRange( world, planet->mOwnerFactionId, buildingPosition( world, *planet, building ),
                                                  definition->mWeaponRange, surfaceDistance );
                if( !target )
                    continue;
                shipDamage[ target->mId ] += definition->mShotDamage;
                events.mShots.push_back( { buildingPosition( world, *planet, building ), target->mPosition, planet->mOwnerFactionId,
                                           target->mFactionId, false, ShipType::Fighter, building.mType } );
                building.mReloadSeconds = definition->mReloadSeconds;
                building.mShotPosition  = target->mPosition;
            }
        }

        for( const auto& [ shipId, amount ] : shipDamage )
        {
            Ship* ship = world.findShip( shipId );
            ship->mHitPoints -= amount;
            if( ship->mHitPoints > 0.0 )
                continue;
            events.mDestructions.push_back( { ship->mPosition, ship->mRadius, ship->mFactionId } );
            world.mShips.erase( shipId );
        }
        if( buildingDamage.empty() )
            return events;
        for( auto& [ planetId, buildings ] : world.mBuildings )
        {
            const Planet*     planet    = world.findPlanet( planetId );
            const double      passed    = planet ? 1.0 - shieldStrength( world, *planet ) : 1.0;
            const std::size_t destroyed = std::erase_if( buildings, [ & ]( BuildingInstance& building ) {
                const auto damage = buildingDamage.find( building.mId );
                if( damage == buildingDamage.end() )
                    return false;
                building.mDamage += damage->second * passed;
                if( building.mDamage < buildingDefinition( building.mType )->mHitPoints )
                    return false;
                // The ships that a Starport was to build are lost with it.
                world.mShipQueues.erase( building.mId );
                if( planet )
                {
                    events.mDestructions.push_back( destructionOf( world, *planet, building ) );
                    leaveRuin( world, *planet, building );
                }
                return true;
            } );
            if( destroyed > 0 )
                dropUnheldPlanet( world, planetId );
        }
        return events;
    }

    void WorldRules::updateConstruction( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        const std::map<std::uint32_t, double> traded = settleTrade( world, deltaSeconds );

        // Every queue of a planet gets the same share of its industry. The shares are
        // set before anything is completed, because that can change the output.
        std::map<std::uint32_t, double> shares;
        for( const auto& [ planetId, queue ] : world.mConstructionQueues )
        {
            (void)queue;
            shares[ planetId ] += 1.0;
        }
        for( const auto& [ starportId, queue ] : world.mShipQueues )
        {
            (void)starportId;
            shares[ queue.front().mPlanetId ] += 1.0;
        }
        for( auto& [ planetId, share ] : shares )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    bought = traded.find( planetId );
            const double  extra  = bought != traded.end() ? bought->second : 0.0;
            share                = planet ? ( economy::colonyOutput( world, *planet ).mIndustry * deltaSeconds + extra ) / share : 0.0;
        }

        for( auto& [ planetId, queue ] : world.mConstructionQueues )
        {
            ConstructionOrder& order = queue.front();
            order.mAccumulatedIndustry += shares.at( planetId );
            if( order.mAccumulatedIndustry < order.mRequiredIndustry )
                continue;
            // The weaker variants that it was built over make way only now.
            std::vector<BuildingInstance>& buildings = world.mBuildings[ planetId ];
            std::erase_if( buildings, [ &order ]( const BuildingInstance& older ) {
                return canReplace( order.mBuildingType, older.mType ) && footprintsOverlap( order.mBuilding, older );
            } );
            buildings.push_back( order.mBuilding );
            queue.erase( queue.begin() );
        }
        for( auto& [ starportId, queue ] : world.mShipQueues )
        {
            ShipOrder& order = queue.front();
            order.mAccumulatedIndustry += shares.at( order.mPlanetId );
            if( order.mAccumulatedIndustry < order.mRequiredIndustry )
                continue;
            if( const Planet* planet = world.findPlanet( order.mPlanetId ) )
                launchShip( world, *planet, starportId, order.mFactionId, order.mType );
            queue.erase( queue.begin() );
        }
        // An empty queue has no entry in its map.
        std::erase_if( world.mConstructionQueues, []( const auto& entry ) { return entry.second.empty(); } );
        std::erase_if( world.mShipQueues, []( const auto& entry ) { return entry.second.empty(); } );
    }

    void WorldRules::updateEconomy( WorldState& world, double deltaSeconds )
    {
        if( deltaSeconds <= 0.0 )
            return;

        // The economy moves in whole seconds, for all factions at once.
        world.mEconomySeconds += deltaSeconds;
        const double wholeSeconds = std::floor( world.mEconomySeconds );
        if( wholeSeconds < 1.0 )
            return;
        world.mEconomySeconds -= wholeSeconds;

        const std::map<std::uint32_t, double> traded = settleResearch( world, wholeSeconds );
        for( auto& [ factionId, faction ] : world.mFactions )
        {
            const economy::EmpireOutput output = economy::empireOutput( world, factionId );
            // There is no debt; what cannot be paid lowers the output instead.
            faction.mResources.mCredits = std::max( faction.mResources.mCredits + output.mCredits * wholeSeconds, 0.0 );
            // Research cannot be saved up; without a chosen technology it is lost.
            if( faction.mCurrentResearch )
            {
                const auto gain = traded.find( factionId );
                faction.mResearchPoints += output.mResearch * wholeSeconds + ( gain != traded.end() ? gain->second : 0.0 );
            }
            advanceResearch( world, faction );
        }
    }

    void WorldRules::updateOutcome( WorldState& world, double deltaSeconds )
    {
        world.mElapsedSeconds += deltaSeconds;
        const auto contestants = std::count_if( world.mFactions.begin(), world.mFactions.end(),
                                                []( const auto& entry ) { return !entry.second.mIsNeutral; } );
        if( world.mWinnerFactionId != 0 || contestants < 2 )
            return;

        std::uint32_t survivorId = 0;
        std::size_t   survivors  = 0;
        for( auto& [ factionId, faction ] : world.mFactions )
        {
            if( faction.mIsDefeated )
                continue;
            const std::uint32_t        id      = factionId;
            const std::vector<Planet>& planets = world.mGalaxy.planets();
            const bool                 canGoOn = std::any_of( planets.begin(), planets.end(),
                                                              [ id ]( const Planet& planet ) { return planet.mOwnerFactionId == id; } )
                                 || std::any_of( world.mShips.begin(), world.mShips.end(), [ id ]( const auto& entry ) {
                                        return entry.second.mFactionId == id && entry.second.mType == ShipType::ColonyShip;
                                    } );
            if( canGoOn && faction.mIsNeutral )
                continue;
            if( canGoOn )
            {
                survivorId = id;
                ++survivors;
                continue;
            }
            faction.mIsDefeated = true;
            std::erase_if( world.mShips, [ id ]( const auto& entry ) { return entry.second.mFactionId == id; } );
        }
        if( survivors == 1 )
            world.mWinnerFactionId = survivorId;
    }

    void WorldRules::updateRepairs( WorldState& world, double deltaSeconds )
    {
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            Faction*   owner       = world.findFaction( planet.mOwnerFactionId );
            const auto buildingsIt = world.mBuildings.find( planet.mId );
            if( !owner || owner->mResources.mCredits <= 0.0 || buildingsIt == world.mBuildings.end() )
                continue;
            double rate     = 0.0;
            double shipRate = 0.0;
            for( const BuildingInstance& building : buildingsIt->second )
            {
                if( const BuildingDefinition* definition = buildingDefinition( building.mType ) )
                {
                    rate += definition->mRepairRate;
                    shipRate += definition->mShipRepairRate;
                }
            }
            if( rate <= 0.0 && shipRate <= 0.0 )
                continue;

            std::vector<Ship*>             ships;
            std::vector<BuildingInstance*> buildings;
            for( auto& [ shipId, ship ] : world.mShips )
            {
                (void)shipId;
                const ShipDefinition* definition = shipDefinition( ship.mType );
                if( definition && ship.mFactionId == owner->mId && ship.mHitPoints < definition->mHitPoints
                    && isInRepairRange( planet, ship.mPosition ) )
                    ships.push_back( &ship );
            }
            for( BuildingInstance& building : buildingsIt->second )
            {
                if( building.mDamage > 0.0 )
                    buildings.push_back( &building );
            }
            if( ships.empty() && buildings.empty() )
                continue;

            const double shipCount     = static_cast<double>( ships.size() );
            const double buildingCount = static_cast<double>( buildings.size() );
            double buildingShare = rate * economy::colonyOutput( world, planet ).mEfficiency * deltaSeconds / ( shipCount + buildingCount );
            double shipShare     = buildingShare + ( ships.empty() ? 0.0 : shipRate * deltaSeconds / shipCount );
            const double wanted  = shipShare * shipCount + buildingShare * buildingCount;
            const double affordable = owner->mResources.mCredits / kRepairCreditsPerHitPoint;
            if( wanted > affordable )
            {
                buildingShare *= affordable / wanted;
                shipShare *= affordable / wanted;
            }
            double repaired = 0.0;
            // The map has no fixed order, but the sum should not depend on that.
            std::sort( ships.begin(), ships.end(), []( const Ship* a, const Ship* b ) { return a->mId < b->mId; } );
            for( Ship* ship : ships )
            {
                const double amount = std::min( shipShare, shipDefinition( ship->mType )->mHitPoints - ship->mHitPoints );
                ship->mHitPoints += amount;
                repaired += amount;
            }
            for( BuildingInstance* building : buildings )
            {
                const double amount = std::min( buildingShare, building->mDamage );
                building->mDamage -= amount;
                repaired += amount;
            }
            // Rounding must not take more than the last credit.
            owner->mResources.mCredits = std::max( owner->mResources.mCredits - repaired * kRepairCreditsPerHitPoint, 0.0 );
        }
        repairOrdered( world, deltaSeconds );
    }

    void WorldRules::updateShips( WorldState& world, double deltaSeconds )
    {
        // The map has no fixed order, but the outcome should not depend on that.
        std::vector<Ship*> ships;
        ships.reserve( world.mShips.size() );
        for( auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            ships.push_back( &ship );
        }
        std::sort( ships.begin(), ships.end(), []( const Ship* a, const Ship* b ) { return a->mId < b->mId; } );

        for( Ship* ship : ships )
        {
            pursueTarget( world, *ship );
            approachAttackedPlanet( world, *ship );
            if( !ship->mHasDestination )
                continue;
            if( ship->mTargetShipId == 0 && ship->mTargetPlanetId == 0 && ship->mAttackedPlanetId == 0 )
                avoidTakenDestination( world, *ship );
            navigation::updateShip( *ship, deltaSeconds, ships );
            if( Faction* faction = world.findFaction( ship->mFactionId ) )
                explore( *faction, world.mGalaxy.planets(), ship->mPosition, ship->mSensorRange );
        }

        for( Ship* ship : ships )
        {
            const Planet* target = world.findPlanet( ship->mTargetPlanetId );
            // Touching the planet is enough, as another ship may wait above it.
            if( !target || distanceBetween( target->mPosition, ship->mPosition ) > target->mRadius + ship->mRadius )
                continue;
            if( canColonize( world, ship->mFactionId, target->mId ) && colonizePlanet( world, target->mId, ship->mFactionId ) )
            {
                world.mShips.erase( ship->mId );
                continue;
            }
            // Someone else was faster; the ship waits for new orders.
            ship->mHasDestination = false;
            ship->mTargetPlanetId = 0;
        }
    }

} // namespace gm
