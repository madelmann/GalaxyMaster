// library includes
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <tuple>

// project includes
#include "ai/NeutralAI.hpp"
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    namespace
    {

        // What the AI wants on a planet, in this order.
        using BuildingPlan = std::vector<BuildingType>;

        const BuildingPlan kHomeworldPlan{
            BuildingType::DrillingTower, BuildingType::Laboratory,      BuildingType::TradingPost,    BuildingType::Laboratory,
            BuildingType::Windtrap,      BuildingType::Laboratory,      BuildingType::IronMine,       BuildingType::Starport,
            BuildingType::RocketTower,   BuildingType::RocketTower,     BuildingType::ResearchCentre, BuildingType::Repair,
            BuildingType::FusionReactor, BuildingType::LargeStarport,   BuildingType::Refinery,       BuildingType::CannonTower,
            BuildingType::FusionReactor, BuildingType::ShieldGenerator, BuildingType::CannonTower,
        };
        // Its towers come before the Starport, and Trading Posts pay for them.
        const BuildingPlan kFortressPlan{
            BuildingType::DrillingTower, BuildingType::Laboratory,     BuildingType::TradingPost,   BuildingType::Laboratory,
            BuildingType::Windtrap,      BuildingType::Laboratory,     BuildingType::IronMine,      BuildingType::TradingPost,
            BuildingType::RocketTower,   BuildingType::RocketTower,    BuildingType::Starport,      BuildingType::TradingPost,
            BuildingType::RocketTower,   BuildingType::RocketTower,    BuildingType::TradingPost,   BuildingType::RocketTower,
            BuildingType::RocketTower,   BuildingType::ResearchCentre, BuildingType::Repair,        BuildingType::FusionReactor,
            BuildingType::Refinery,      BuildingType::CannonTower,    BuildingType::FusionReactor, BuildingType::ShieldGenerator,
            BuildingType::CannonTower,   BuildingType::LargeStarport,
        };
        const BuildingPlan kFortressColonyPlan{
            BuildingType::TradingPost, BuildingType::RocketTower,     BuildingType::RocketTower, BuildingType::TradingPost,
            BuildingType::RocketTower, BuildingType::Laboratory,      BuildingType::TradingPost, BuildingType::RocketTower,
            BuildingType::CannonTower, BuildingType::ShieldGenerator,
        };
        const BuildingPlan kScienceColonyPlan{
            BuildingType::TradingPost, BuildingType::Laboratory,     BuildingType::RocketTower,
            BuildingType::Laboratory,  BuildingType::ResearchCentre,
        };
        const BuildingPlan kWealthColonyPlan{
            BuildingType::TradingPost, BuildingType::RocketTower, BuildingType::DrillingTower,
            BuildingType::TradingPost, BuildingType::Refinery,    BuildingType::CannonTower,
        };

        constexpr double kFighterShare = 0.5; // Of a mixed fleet.
        constexpr double kHighestPrice = 3.0; // That it pays for a point of industry or research.

        // What is left of an offer for one buyer.
        struct TradeOffer
        {
            std::uint32_t mSellerId{ 0 }; // A planet for industry, a faction for research.
            double        mAmount{ 0.0 };
            double        mPrice{ 0.0 };
        };

        // The share of its fleet with which it answers the ships of its rivals. The rest
        // stays mixed, so that it can still be surprised.
        double reaction( AIProfile profile )
        {
            switch( profile )
            {
                case AIProfile::Settler: return 0.15;
                case AIProfile::Defender: return 0.3;
                case AIProfile::Conqueror: return 0.5;
                case AIProfile::Neutral: break;
            }
            return 0.0;
        }

        // What the difficulty changes.
        struct Tuning
        {
            double mReactionFactor;  // For the reaction of the profile.
            double mFleetFactor;     // For the fleet of a conqueror, or of a settler at war.
            double mFirstWarSeconds; // Into the match, before it starts a war.
            double mColonySeconds;   // For each colony that it may have by now; 0 for no limit.
        };

        Tuning tuning( Difficulty difficulty )
        {
            switch( difficulty )
            {
                case Difficulty::Easy: return { 0.0, 0.5, 1800.0, 480.0 };
                case Difficulty::Normal: break;
                case Difficulty::Hard: return { 1.5, 1.5, 0.0, 0.0 };
            }
            return { 1.0, 1.0, 0.0, 0.0 };
        }

        // Something to trade, and enough defence to deter a single raider.
        const BuildingPlan kNeutralPlan{
            BuildingType::TradingPost, BuildingType::DrillingTower, BuildingType::Laboratory,
            BuildingType::RocketTower, BuildingType::TradingPost,
        };

        // What it adds later, over and over: mostly things to trade.
        const BuildingPlan kNeutralDevelopment{
            BuildingType::Laboratory,  BuildingType::TradingPost, BuildingType::DrillingTower,
            BuildingType::TradingPost, BuildingType::Laboratory,  BuildingType::RocketTower,
        };

        // How many warships this ship is worth, judged by its upkeep; 0 if unarmed.
        std::size_t fleetStrength( ShipType type )
        {
            const ShipDefinition* definition = shipDefinition( type );
            return definition && definition->isArmed()
                   ? static_cast<std::size_t>( std::lround( definition->mUpkeep / shipDefinition( ShipType::Fighter )->mUpkeep ) )
                   : 0;
        }

        bool isResearchLeft( const Faction& faction )
        {
            return faction.mTechnologies.size() < technologyDefinitions().size();
        }

        // Colonies rich in research get laboratories, as long as there is something to
        // research.
        const BuildingPlan& buildingPlan( AIProfile profile, const Faction& faction, const Planet& planet, bool isHomeworld )
        {
            if( profile == AIProfile::Neutral )
                return kNeutralPlan;
            if( profile == AIProfile::Defender )
                return isHomeworld ? kFortressPlan : kFortressColonyPlan;
            if( isHomeworld )
                return kHomeworldPlan;
            return isResearchLeft( faction ) && planet.mResearchRichness > 1.0 ? kScienceColonyPlan : kWealthColonyPlan;
        }

        bool isArmed( const Ship& ship )
        {
            const ShipDefinition* definition = shipDefinition( ship.mType );
            return definition && definition->isArmed();
        }

        // A warship in this state gives up its fight for a repair.
        bool isBadlyDamaged( const Ship& ship )
        {
            const ShipDefinition* definition = shipDefinition( ship.mType );
            return definition && ship.mHitPoints < definition->mHitPoints * 0.5;
        }

        // Steady, because a higher price interrupts the routes until the buyers accept it.
        double askedPrice( AIProfile profile )
        {
            switch( profile )
            {
                case AIProfile::Settler:
                case AIProfile::Defender: return 2.0;
                case AIProfile::Conqueror: return 3.0;
                case AIProfile::Neutral: break;
            }
            return trade::kMinPrice;
        }

        // The cheapest offer that is worth a route and, among equals, the largest. At most
        // this amount is needed, and the budget is in credits per second.
        std::optional<TradeOffer> bestOffer( const std::vector<TradeOffer>& offers, double needed, double budget )
        {
            std::optional<TradeOffer> best;
            for( TradeOffer offer : offers )
            {
                offer.mAmount = std::floor( std::min( { offer.mAmount, needed, budget / offer.mPrice } ) );
                if( offer.mAmount < 1.0 )
                    continue;
                // Factions have no fixed order; equal offers go to the older seller.
                const auto rank = []( const TradeOffer& ranked ) { return std::tuple( ranked.mPrice, -ranked.mAmount, ranked.mSellerId ); };
                if( !best || rank( offer ) < rank( *best ) )
                    best = offer;
            }
            return best;
        }

        // Credits per second that the faction pays at most for its purchases.
        double industryCosts( const WorldState& world, std::uint32_t factionId )
        {
            double costs = 0.0;
            for( const TradeRoute& route : world.mTradeRoutes )
                costs += route.mBuyerFactionId == factionId ? route.mAmount * trade::askingPrice( world, route ) : 0.0;
            return costs;
        }

        // What the faction can buy from planets that do not supply it yet.
        std::vector<TradeOffer> industryOffers( const WorldState& world, std::uint32_t factionId )
        {
            std::vector<TradeOffer> offers;
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                if( planet.mIndustryPrice > kHighestPrice || !trade::canBuyFrom( world, factionId, planet.mId )
                    || trade::findRoute( world, factionId, planet.mId ) )
                    continue;
                const double   offered = trade::offeredIndustry( world, planet );
                const Faction* owner   = world.findFaction( planet.mOwnerFactionId );
                double         left    = offered;
                for( const TradeRoute& route : world.mTradeRoutes )
                    left -= route.mSellerPlanetId == planet.mId ? route.mAmount : 0.0;
                // Neutral planets sell to everyone, so some is left for others.
                if( owner && owner->mIsNeutral )
                    left = std::min( left, offered * 0.5 );
                offers.push_back( { planet.mId, left, planet.mIndustryPrice } );
            }
            return offers;
        }

        // Whether this amount is for sale elsewhere for less.
        bool isUndercut( const std::vector<TradeOffer>& offers, double price, double amount )
        {
            return std::any_of( offers.begin(), offers.end(), [ & ]( const TradeOffer& offer ) {
                return offer.mPrice < price && std::floor( offer.mAmount ) >= amount;
            } );
        }

        double researchCosts( const WorldState& world, std::uint32_t factionId )
        {
            double costs = 0.0;
            for( const ResearchRoute& route : world.mResearchRoutes )
                costs += route.mBuyerFactionId == factionId ? route.mAmount * trade::askingPrice( world, route ) : 0.0;
            return costs;
        }

        // What the faction can buy from others that do not supply it yet.
        std::vector<TradeOffer> researchOffers( const WorldState& world, std::uint32_t factionId )
        {
            std::vector<TradeOffer> offers;
            for( const auto& [ sellerId, seller ] : world.mFactions )
            {
                // Buying from its own customers would only send the research in a circle.
                if( seller.mResearchPrice > kHighestPrice || !trade::canBuyResearchFrom( world, factionId, sellerId )
                    || trade::findResearchRoute( world, factionId, sellerId ) || trade::findResearchRoute( world, sellerId, factionId ) )
                    continue;
                const double offered = trade::offeredResearch( world, seller );
                double       left    = offered;
                for( const ResearchRoute& route : world.mResearchRoutes )
                    left -= route.mSellerFactionId == sellerId ? route.mAmount : 0.0;
                // Neutral factions sell to everyone, so some is left for others.
                if( seller.mIsNeutral )
                    left = std::min( left, offered * 0.5 );
                offers.push_back( { sellerId, left, seller.mResearchPrice } );
            }
            return offers;
        }

    } // namespace

    bool NeutralAI::canAfford( const WorldState& world, double credits, double price, double upkeep ) const
    {
        const double left   = credits - price;
        const double income = economy::empireOutput( world, mFactionId ).mCredits - upkeep;
        return left > 0.0 && left + income * kReserveSeconds >= 0.0;
    }

    void NeutralAI::commandBuildings( const WorldState& world, const WorldRules& worldRules, const Faction& faction, double& credits,
                                      std::vector<GameCommand>& commands ) const
    {
        std::vector<const Planet*> planets;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == mFactionId && world.hasBuilding( planet.mId, BuildingType::CommandCenter )
                && !WorldRules::isBuildQueueFull( world, planet.mId ) )
                planets.push_back( &planet );
        }
        // The homeworld has the first choice of the credits.
        std::stable_partition( planets.begin(), planets.end(), [ this ]( const Planet* planet ) { return planet->mId == mHomeworldId; } );
        for( const Planet* candidate : planets )
        {
            const Planet& planet = *candidate;

            // Ordered buildings count as well.
            const economy::ColonyOutput output      = economy::colonyOutput( world, planet );
            int                         spareEnergy = output.mEnergySupply - output.mEnergyDemand;
            std::map<BuildingType, int> missing;
            for( const BuildingInstance& building : world.mBuildings.at( planet.mId ) )
                --missing[ building.mType ];
            if( const auto queueIt = world.mConstructionQueues.find( planet.mId ); queueIt != world.mConstructionQueues.end() )
            {
                for( const ConstructionOrder& queued : queueIt->second )
                {
                    --missing[ queued.mBuildingType ];
                    if( const BuildingDefinition* definition = buildingDefinition( queued.mBuildingType ) )
                        spareEnergy += definition->mEnergySupply - definition->mEnergyDemand;
                }
            }

            const auto order = [ & ]( BuildingType type ) {
                const std::optional<Vec2> site = worldRules.findBuildingSite( world, mFactionId, planet.mId, type );
                if( site )
                    commands.emplace_back( PlaceBuilding{ mFactionId, planet.mId, *site, type } );
                return site.has_value();
            };
            // Energy comes first, because a shortage slows everything down.
            if( spareEnergy < 0 && order( BuildingType::Windtrap ) )
                continue;
            BuildingPlan plan = buildingPlan( mProfile, faction, planet, planet.mId == mHomeworldId );
            for( std::size_t i = 0; i < developedBuildings( world ); ++i )
                plan.push_back( kNeutralDevelopment[ i % kNeutralDevelopment.size() ] );
            for( const BuildingType planned : plan )
            {
                if( ++missing[ planned ] <= 0 )
                    continue;
                const BuildingDefinition* definition = buildingDefinition( planned );
                if( !definition )
                    continue;
                // The plan waits for its technologies, but not for those of large buildings,
                // and skips what finds no room.
                if( !isUnlocked( faction, *definition ) )
                {
                    if( definition->mPrice > 0.0 )
                        continue;
                    break;
                }
                const double price = WorldRules::orderPrice( faction, definition->mPrice );
                if( definition->mPrice > 0.0 )
                {
                    // The large buildings wait until nothing else is to be built, so that they
                    // never hold up defences, and until there are credits to spare for them.
                    // Their upkeep must not turn the income into a loss.
                    const bool   isUseful = definition->mOutput.mResearch <= 0.0 || isResearchLeft( faction );
                    const double income   = economy::empireOutput( world, mFactionId ).mCredits - definition->mUpkeep;
                    if( !isUseful || world.mConstructionQueues.contains( planet.mId ) || income < 0.0 )
                        continue;
                    if( credits - price < kSpareCredits )
                    {
                        // Saves for the homeworld instead of spending it on the colonies.
                        if( planet.mId == mHomeworldId )
                            credits -= price;
                        break;
                    }
                    // They use so much energy that it has to be there first.
                    if( spareEnergy < definition->mEnergyDemand && order( BuildingType::Windtrap ) )
                        break;
                }
                if( !order( planned ) )
                    continue;
                credits -= price;
                break;
            }
        }
    }

    void NeutralAI::commandDiplomacy( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const
    {
        std::size_t         wars        = enemyCount( world ); // Including those it starts now.
        const bool          startsWars  = world.mElapsedSeconds >= tuning( mDifficulty ).mFirstWarSeconds;
        const bool          isPressed   = wars > 1;
        const double        price       = peacePrice( faction, wars );
        const std::uint32_t mainEnemyId = mainEnemy( world, faction );
        for( const Relation& relation : world.mRelations )
        {
            const auto& [ first, second ] = relation.mFactionIds;
            if( first != mFactionId && second != mFactionId )
                continue;
            const std::uint32_t otherId = first == mFactionId ? second : first;
            // Neutral factions are more useful as trading partners.
            const Faction*                other     = world.findFaction( otherId );
            const bool                    isHostile = mAggression >= kHostileAggression && other && !other->mIsNeutral;
            const std::optional<Attitude> own       = diplomacy::attitude( world, mFactionId, otherId );
            const diplomacy::Standing     standing  = diplomacy::standing( world, mFactionId, otherId );
            if( standing == diplomacy::Standing::War )
            {
                const std::optional<PeaceOffer>& offer = relation.mPeaceOffer;
                if( offer && offer->mFactionId == otherId )
                {
                    commands.emplace_back( AnswerPeace{ mFactionId, otherId, offer->mCredits >= price, price } );
                }
                else if( !offer && ( !isHostile || ( isPressed && otherId != mainEnemyId ) ) && relation.mSeconds >= kWearySeconds )
                {
                    // One enemy less is worth what the other side has asked for.
                    const std::optional<PeaceRefusal>& refusal = relation.mPeaceRefusal;
                    const double asked = refusal && refusal->mFactionId == otherId ? std::max( refusal->mPrice.value_or( 0.0 ), 0.0 ) : 0.0;
                    const bool   pays  = isPressed && faction.mResources.mCredits >= asked + kSpareCredits;
                    commands.emplace_back( OfferPeace{ mFactionId, otherId, pays ? asked : 0.0 } );
                }
            }
            else if( standing == diplomacy::Standing::WarDeclared )
            {
                continue;
            }
            else if( !own )
            {
                const Attitude choice = isHostile && startsWars && wars == 0 ? Attitude::Hostile
                                        : mAggression < kFriendlyAggression  ? Attitude::Friendly
                                                                             : Attitude::Neutral;
                commands.emplace_back( SetAttitude{ mFactionId, otherId, choice } );
                wars += choice == Attitude::Hostile ? 1 : 0;
            }
            else if( isHostile && startsWars && wars == 0 && relation.mSeconds >= kPeacefulSeconds )
            {
                commands.emplace_back( SetAttitude{ mFactionId, otherId, Attitude::Hostile } );
                ++wars;
            }
            else if( own == Attitude::Neutral && mAggression < kFriendlyAggression && relation.mSeconds >= kForgivingSeconds )
            {
                commands.emplace_back( SetAttitude{ mFactionId, otherId, Attitude::Friendly } );
            }
        }
    }

    void NeutralAI::commandRepairs( const WorldState& world, double& credits, std::vector<GameCommand>& commands ) const
    {
        struct Damaged
        {
            const Planet*           mPlanet;
            const BuildingInstance* mBuilding;
            bool                    mIsArmed;
        };
        std::vector<Damaged> damaged;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto buildingsIt = world.mBuildings.find( planet.mId );
            if( planet.mOwnerFactionId != mFactionId || buildingsIt == world.mBuildings.end() )
                continue;
            for( const BuildingInstance& building : buildingsIt->second )
            {
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                if( definition && building.mDamage > 0.0 )
                    damaged.push_back( { &planet, &building, definition->mWeaponRange > 0.0 } );
            }
        }
        std::stable_partition( damaged.begin(), damaged.end(), []( const Damaged& entry ) { return entry.mIsArmed; } );
        for( const auto& [ planet, building, isArmed ] : damaged )
        {
            const double hitPoints = std::min( building->mDamage, WorldRules::kOrderedRepairRate * kRepairReserveSeconds );
            const double price     = hitPoints * WorldRules::kRepairCreditsPerHitPoint;
            if( !building->mIsRepaired )
            {
                if( credits < price )
                    continue;
                const Vec2 position = planetMapTileCenter( *planet, world.mPlanetMaps.at( planet->mId ), building->mTileX,
                                                           building->mTileY );
                commands.emplace_back( RepairBuilding{ mFactionId, position, true } );
            }
            credits -= price;
        }
    }

    void NeutralAI::commandResearchTrade( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const
    {
        const std::vector<TechnologyDefinition>& technologies = technologyDefinitions();
        const bool                               researches   = faction.mCurrentResearch
                                || std::any_of( technologies.begin(), technologies.end(),
                                                [ &faction ]( const TechnologyDefinition& definition ) {
                                                    return canResearch( faction, definition.mTechnology );
                                                } );
        // Unused research would be lost.
        const double share = !researches ? 1.0 : mProfile == AIProfile::Neutral ? kNeutralOfferShare : kBusyOfferShare;
        const double offer = std::floor( economy::empireOutput( world, mFactionId ).mResearch * share );
        const double price = researches ? askedPrice( mProfile ) : trade::kMinPrice;
        if( offer != faction.mResearchOffer || price != faction.mResearchPrice )
            commands.emplace_back( SetResearchOffer{ mFactionId, offer, price } );

        const double budget = faction.mResources.mCredits / kReserveSeconds;
        double       costs  = industryCosts( world, mFactionId );
        bool         ends   = false;
        const auto   offers = researchOffers( world, mFactionId );
        for( const ResearchRoute& route : world.mResearchRoutes )
        {
            if( route.mBuyerFactionId != mFactionId || !trade::isValid( world, route ) )
                continue;
            const double price = trade::askingPrice( world, route );
            costs += route.mAmount * price;
            // Twice the budget, so that routes do not end as soon as they have begun.
            if( researches && costs <= 2.0 * budget && price <= route.mAcceptedPrice && !isUndercut( offers, price, route.mAmount ) )
                continue;
            commands.emplace_back( SetResearchRoute{ mFactionId, route.mSellerFactionId, 0.0 } );
            ends = true;
        }
        if( ends || !researches )
            return;
        // The next one follows with the next update.
        if( const std::optional<SetResearchRoute> purchase = findResearchPurchase( world, budget - costs ) )
            commands.emplace_back( *purchase );
    }

    void NeutralAI::commandShips( const WorldState& world, const WorldRules& worldRules, const Faction& faction, double& credits,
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

        std::size_t fleetSize = 0;
        for( const Ship* ship : ships )
            fleetSize += isBadlyDamaged( *ship ) ? 0 : fleetStrength( ship->mType );
        const std::uint32_t raidedPlanetId = fleetSize >= kRaidFleetSize && mProfile != AIProfile::Defender
                                             ? nearestRivalPlanet( world, faction )
                                             : 0;

        // Against several enemies a part of the fleet stays at home.
        std::size_t guards = enemyCount( world ) > 1 ? fleetSize / kGuardShare : 0;

        bool                            hasScout = false;
        std::size_t                     warships = 0; // Counted by their strength.
        std::map<ShipType, std::size_t> fleet;        // The same by type.
        for( const Ship* ship : ships )
        {
            hasScout = hasScout || ship->mType == ShipType::Scout;
            if( isArmed( *ship ) )
            {
                warships += fleetStrength( ship->mType );
                fleet[ ship->mType ] += fleetStrength( ship->mType );
                const std::size_t strength = fleetStrength( ship->mType );
                const bool        isGuard  = !isBadlyDamaged( *ship ) && guards >= strength;
                guards -= isGuard ? strength : 0;
                commandWarship( world, *ship, isGuard ? 0 : raidedPlanetId, commands );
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

        if( faction.mResources.isExhausted() )
        {
            const auto warship = std::find_if( ships.begin(), ships.end(), []( const Ship* ship ) { return isArmed( *ship ); } );
            if( warship != ships.end() && economy::empireOutput( world, mFactionId ).mCredits < 0.0 )
                commands.emplace_back( ScrapShip{ mFactionId, ( *warship )->mId } );
            return;
        }
        const auto buildingsIt = world.mBuildings.find( mHomeworldId );
        if( buildingsIt == world.mBuildings.end() )
            return;
        // Defenders found one colony at a time, and only behind finished defences.
        const bool isPreparing = mProfile == AIProfile::Defender
                                 && ( !isFortified( world, faction ) || std::any_of( ships.begin(), ships.end(), []( const Ship* ship ) {
                                        return ship->mType == ShipType::ColonyShip;
                                    } ) );
        if( isPreparing || !hasTimeForColony( world, targets.size() ) )
            freePlanets.clear();
        const auto order = [ & ]( std::uint32_t starportId, ShipType type ) {
            const ShipDefinition* definition = shipDefinition( type );
            const double          price      = definition ? WorldRules::orderPrice( faction, definition->mPrice ) : 0.0;
            if( !definition || !canAfford( world, credits, price, definition->mUpkeep ) )
                return false;
            commands.emplace_back( BuildShip{ mFactionId, mHomeworldId, starportId, type } );
            credits -= price;
            return true;
        };
        const std::size_t wanted = wantedWarships( world, warships, !freePlanets.empty() );
        // Once it can have larger ships, a fleet that has room for them is mixed.
        std::vector<ShipType>      largeShips = shipsBuiltAt( BuildingType::LargeStarport );
        std::map<ShipType, double> shares     = wantedFleet();
        // Fighters only make way for ships that it can build.
        if( !world.hasBuilding( mHomeworldId, BuildingType::LargeStarport ) )
            shares[ ShipType::Fighter ] = std::max( shares[ ShipType::Fighter ], kFighterShare );
        const bool        isMixed         = hasTechnology( faction, Technology::HeavyWeapons ) && wanted >= kMixedFleetSize;
        const std::size_t wantedLight     = isMixed ? static_cast<std::size_t>(
                                                  std::ceil( static_cast<double>( wanted ) * shares[ ShipType::Fighter ] - 1e-6 ) )
                                                    : wanted;
        std::uint32_t     largeStarportId = 0; // Without any orders.
        for( const BuildingInstance& building : buildingsIt->second )
        {
            // One order at a time, so that buildings are not held up for long.
            if( !buildsShips( building.mType ) || building.mFactionId != mFactionId || world.mShipQueues.contains( building.mId ) )
                continue;
            if( building.mType == BuildingType::LargeStarport )
            {
                largeStarportId = building.mId;
                continue;
            }
            if( !hasScout && nearestUnexplored( faction.mExplored, {} ) )
            {
                hasScout = order( building.mId, ShipType::Scout );
            }
            else if( hasTechnology( faction, Technology::Warships ) && warships < wanted && fleet[ ShipType::Fighter ] < wantedLight
                     && order( building.mId, ShipType::Fighter ) )
            {
                ++warships;
                ++fleet[ ShipType::Fighter ];
            }
            else if( !freePlanets.empty() && order( building.mId, ShipType::ColonyShip ) )
            {
                freePlanets.pop_back();
            }
        }
        // The type that lacks most of its share comes first, the stronger one if equal.
        // It saves for that ship before it buys more large buildings.
        std::erase_if( largeShips, [ & ]( ShipType type ) { return warships + fleetStrength( type ) > wanted; } );
        // Against many bombers most of the fleet is to be fighters.
        if( shares[ ShipType::Fighter ] > kFighterShare && warships - fleet[ ShipType::Fighter ] + wantedLight >= wanted )
            largeShips.clear();
        const auto rarest = std::min_element( largeShips.begin(), largeShips.end(), [ & ]( ShipType a, ShipType b ) {
            const double filledA = static_cast<double>( fleet[ a ] ) / shares[ a ];
            const double filledB = static_cast<double>( fleet[ b ] ) / shares[ b ];
            return filledA != filledB ? filledA < filledB : fleetStrength( a ) > fleetStrength( b );
        } );
        if( largeStarportId != 0 && rarest != largeShips.end() && !order( largeStarportId, *rarest ) )
            credits -= shipDefinition( *rarest )->mPrice;
    }

    void NeutralAI::commandTrade( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const
    {
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId != mFactionId )
                continue;
            // Unused industry would be lost.
            const double share = mProfile == AIProfile::Neutral               ? kNeutralOfferShare
                                 : trade::isConstructing( world, planet.mId ) ? kBusyOfferShare
                                                                              : 1.0;
            const double offer = std::floor( economy::colonyOutput( world, planet ).mIndustry * share );
            const double price = askedPrice( mProfile );
            if( offer != planet.mIndustryOffer || price != planet.mIndustryPrice )
                commands.emplace_back( SetTradeOffer{ mFactionId, planet.mId, offer, price } );
        }

        const double budget = faction.mResources.mCredits / kReserveSeconds;
        double       costs  = researchCosts( world, mFactionId );
        bool         ends   = false;
        const auto   offers = industryOffers( world, mFactionId );
        for( const TradeRoute& route : world.mTradeRoutes )
        {
            if( route.mBuyerFactionId != mFactionId || !trade::isValid( world, route ) )
                continue;
            const double price = trade::askingPrice( world, route );
            costs += route.mAmount * price;
            // Twice the budget, so that routes do not end as soon as they have begun.
            if( trade::isConstructing( world, route.mReceiverPlanetId ) && costs <= 2.0 * budget && price <= route.mAcceptedPrice
                && !isUndercut( offers, price, route.mAmount ) )
                continue;
            commands.emplace_back( SetTradeRoute{ mFactionId, route.mSellerPlanetId, route.mReceiverPlanetId, 0.0 } );
            ends = true;
        }
        if( ends )
            return;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId != mFactionId || !trade::isConstructing( world, planet.mId ) )
                continue;
            if( const std::optional<SetTradeRoute> purchase = findPurchase( world, planet, budget - costs ) )
            {
                // The next one follows with the next update.
                commands.emplace_back( *purchase );
                return;
            }
        }
    }

    void NeutralAI::commandWarship( const WorldState& world, const Ship& warship, std::uint32_t raidedPlanetId,
                                    std::vector<GameCommand>& commands ) const
    {
        const auto distance = [ &warship ]( const Vec2& position ) {
            return std::hypot( position.mX - warship.mPosition.mX, position.mY - warship.mPosition.mY );
        };
        const Planet* homeworld = world.findPlanet( mHomeworldId );
        const auto    returnTo  = [ & ]( double distanceFromCentre ) {
            const double gap      = distance( homeworld->mPosition );
            const Vec2   outwards = gap > 0.0 ? ( warship.mPosition - homeworld->mPosition ) * ( 1.0 / gap ) : Vec2{ 1.0, 0.0 };
            commands.emplace_back( MoveShips{ mFactionId, { warship.mId }, homeworld->mPosition + outwards * distanceFromCentre } );
        };
        const auto returnHome = [ & ]() { returnTo( homeworld->mRadius + kGuardDistance ); };
        // Ships are only repaired over the planet.
        const auto returnForRepairs = [ & ]() {
            const Vec2   offset   = galaxyToGrid( warship.mPosition - homeworld->mPosition );
            const double length   = std::hypot( offset.mX, offset.mY );
            const Vec2   outwards = length > 0.0 ? offset * ( 1.0 / length ) : Vec2{ 1.0, 0.0 };
            commands.emplace_back(
            MoveShips{ mFactionId, { warship.mId }, homeworld->mPosition + gridToGalaxy( outwards * ( homeworld->mRadius * 0.5 ) ) } );
        };

        const Faction* faction = world.findFaction( mFactionId );
        if( !faction )
            return;
        const bool canRepair = homeworld && faction->mResources.mCredits > 0.0 && homeworld->mOwnerFactionId == mFactionId
                               && world.hasBuilding( mHomeworldId, BuildingType::Repair );
        const bool isFighting = warship.mTargetShipId != 0 || warship.mAttackedPlanetId != 0;
        const bool isHome     = homeworld && WorldRules::isInRepairRange( *homeworld, warship.mPosition );
        if( canRepair && isBadlyDamaged( warship ) )
        {
            // At home it keeps firing at whatever comes close.
            if( isFighting || ( !isHome && !warship.mHasDestination ) )
                returnForRepairs();
            return;
        }
        const auto  isThreat = [ & ]( const Ship& ship ) { return isArmed( ship ) && isNearOwnPlanet( world, ship.mPosition ); };
        const Ship* pursued  = world.findShip( warship.mTargetShipId );
        if( pursued && !isWorthAttacking( world, *pursued ) )
        {
            if( homeworld )
                returnHome();
            return;
        }
        if( pursued && isThreat( *pursued ) )
            return;
        // First what threatens its planets, then what it is strong against, then the nearest.
        const std::optional<ShipType> prey   = shipDefinition( warship.mType )->mStrongAgainst;
        const Ship*                   target = nullptr;
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            if( !WorldRules::isInSight( world, mFactionId, ship.mPosition ) || !isWorthAttacking( world, ship ) )
                continue;
            // The smallest comes first.
            const auto rank = [ & ]( const Ship& candidate ) {
                return std::tuple{ !isThreat( candidate ), candidate.mType != prey, distance( candidate.mPosition ), candidate.mId };
            };
            if( !target || rank( ship ) < rank( *target ) )
                target = &ship;
        }
        // Only a threat is a reason to give up a pursuit.
        if( pursued && ( !target || !isThreat( *target ) ) )
            return;
        if( target )
        {
            commands.emplace_back( AttackShip{ mFactionId, { warship.mId }, target->mId } );
            return;
        }

        if( warship.mAttackedPlanetId != 0 )
            return;
        // Between two fights all damage is repaired.
        if( canRepair && warship.mHitPoints < shipDefinition( warship.mType )->mHitPoints )
        {
            if( !isHome && !warship.mHasDestination )
                returnForRepairs();
            return;
        }
        if( raidedPlanetId != 0 )
        {
            commands.emplace_back( AttackPlanet{ mFactionId, { warship.mId }, raidedPlanetId } );
            return;
        }

        // Without a target it returns to guard the homeworld.
        if( warship.mHasDestination || !homeworld || distance( homeworld->mPosition ) <= homeworld->mRadius + 4.0 * kGuardDistance )
            return;
        returnHome();
    }

    void NeutralAI::configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue, AIProfile profileValue, double aggressionValue,
                               double developmentSecondsValue, Difficulty difficultyValue )
    {
        mFactionId          = factionIdValue;
        mHomeworldId        = homeworldIdValue;
        mProfile            = profileValue;
        mAggression         = aggressionValue;
        mDevelopmentSeconds = developmentSecondsValue;
        mDifficulty         = difficultyValue;
        mSecondsSinceUpdate = 0.0;
        mSightings.clear();
    }

    std::size_t NeutralAI::developedBuildings( const WorldState& world ) const
    {
        const double seconds = world.mElapsedSeconds - kFoundingSeconds;
        if( mProfile != AIProfile::Neutral || mDevelopmentSeconds <= 0.0 || seconds <= 0.0 )
            return 0;
        return static_cast<std::size_t>( seconds / mDevelopmentSeconds );
    }

    std::size_t NeutralAI::enemyCount( const WorldState& world ) const
    {
        return static_cast<std::size_t>( std::count_if( world.mFactions.begin(), world.mFactions.end(), [ & ]( const auto& entry ) {
            const diplomacy::Standing standing = diplomacy::standing( world, mFactionId, entry.first );
            return !entry.second.mIsNeutral && ( standing == diplomacy::Standing::War || standing == diplomacy::Standing::WarDeclared );
        } ) );
    }

    std::optional<SetTradeRoute> NeutralAI::findPurchase( const WorldState& world, const Planet& receiver, double budget ) const
    {
        // Several sellers can supply a planet until it cannot receive any more.
        double space = economy::colonyOutput( world, receiver ).mIndustry * trade::kReceiverShare;
        for( const TradeRoute& route : world.mTradeRoutes )
        {
            if( route.mReceiverPlanetId == receiver.mId )
                space -= route.mAmount;
        }
        const std::optional<TradeOffer> best = bestOffer( industryOffers( world, mFactionId ), space, budget );
        return best ? std::optional( SetTradeRoute{ mFactionId, best->mSellerId, receiver.mId, best->mAmount, best->mPrice } )
                    : std::nullopt;
    }

    std::optional<SetResearchRoute> NeutralAI::findResearchPurchase( const WorldState& world, double budget ) const
    {
        const std::vector<TradeOffer>   offers = researchOffers( world, mFactionId );
        const std::optional<TradeOffer> best   = bestOffer( offers, std::numeric_limits<double>::infinity(), budget );
        return best ? std::optional( SetResearchRoute{ mFactionId, best->mSellerId, best->mAmount, best->mPrice } ) : std::nullopt;
    }

    bool NeutralAI::hasTimeForColony( const WorldState& world, std::size_t underway ) const
    {
        const std::vector<Planet>& planets  = world.mGalaxy.planets();
        const double               interval = tuning( mDifficulty ).mColonySeconds;
        const auto                 owned    = std::count_if( planets.begin(), planets.end(),
                                                             [ this ]( const Planet& planet ) { return planet.mOwnerFactionId == mFactionId; } );
        // The homeworld is not a colony.
        return interval <= 0.0 || ( static_cast<double>( owned ) + static_cast<double>( underway ) ) * interval <= world.mElapsedSeconds;
    }

    bool NeutralAI::isFortified( const WorldState& world, const Faction& faction ) const
    {
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::all_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
            const auto buildingsIt = world.mBuildings.find( planet.mId );
            if( planet.mOwnerFactionId != mFactionId || buildingsIt == world.mBuildings.end() )
                return true;
            const BuildingPlan& plan    = buildingPlan( mProfile, faction, planet, planet.mId == mHomeworldId );
            const auto          planned = std::count( plan.begin(), plan.end(), BuildingType::RocketTower );
            const auto          towers  = std::count_if( buildingsIt->second.begin(), buildingsIt->second.end(),
                                                         []( const auto& building ) { return building.mType == BuildingType::RocketTower; } );
            return towers >= planned;
        } );
    }

    bool NeutralAI::isNearOwnPlanet( const WorldState& world, const Vec2& position ) const
    {
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::any_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
            return planet.mOwnerFactionId == mFactionId
                   && std::hypot( position.mX - planet.mPosition.mX, position.mY - planet.mPosition.mY )
                      <= planet.mRadius + kDefendedDistance;
        } );
    }

    bool NeutralAI::isWorthAttacking( const WorldState& world, const Ship& ship ) const
    {
        if( !diplomacy::isAtWar( world, mFactionId, ship.mFactionId ) )
            return false;
        return mProfile != AIProfile::Defender || isNearOwnPlanet( world, ship.mPosition );
    }

    std::uint32_t NeutralAI::mainEnemy( const WorldState& world, const Faction& faction ) const
    {
        const Planet* raided = world.findPlanet( nearestRivalPlanet( world, faction ) );
        if( raided )
            return raided->mOwnerFactionId;
        for( const Relation& relation : world.mRelations )
        {
            const auto& [ first, second ] = relation.mFactionIds;
            if( ( first == mFactionId || second == mFactionId ) && diplomacy::isAtWar( world, first, second ) )
                return first == mFactionId ? second : first;
        }
        return 0;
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
            mHomeworldId = planet.mId;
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
            if( !base || planet.mOwnerFactionId == 0 || !diplomacy::isAtWar( world, mFactionId, planet.mOwnerFactionId )
                || !hasDiscovered( faction, planet.mId ) )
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

    double NeutralAI::peacePrice( const Faction& faction, std::size_t enemies ) const
    {
        // Rounded up to what can be offered; the tolerance is for rounding errors.
        constexpr double kStep   = diplomacy::kPeaceCreditStep;
        const double     others  = enemies > 1 ? static_cast<double>( enemies - 1 ) : 0.0;
        const double     value   = ( mAggression - kPeaceAggression ) * kPeacePrice - others * kPeaceDiscount;
        const double     price   = std::ceil( value / kStep - 1e-6 ) * kStep;
        const double     payable = std::max( std::ceil( faction.mResources.mCredits / kStep ) - 1.0, 0.0 ) * kStep;
        return std::max( price, -payable );
    }

    std::vector<GameCommand> NeutralAI::update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds )
    {
        std::vector<GameCommand> commands;
        mSecondsSinceUpdate += deltaSeconds;
        if( mSecondsSinceUpdate < kUpdateIntervalSeconds )
            return commands;
        mSecondsSinceUpdate -= kUpdateIntervalSeconds;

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

        // What this update can still spend.
        double credits = faction->mResources.mCredits;
        commandDiplomacy( world, *faction, commands );
        moveBase( world );
        watchRivals( world );
        commandRepairs( world, credits, commands );
        if( mProfile != AIProfile::Neutral )
            commandShips( world, worldRules, *faction, credits, commands );
        commandBuildings( world, worldRules, *faction, credits, commands );
        commandTrade( world, *faction, commands );
        commandResearchTrade( world, *faction, commands );
        return commands;
    }

    std::map<ShipType, double> NeutralAI::wantedFleet() const
    {
        std::map<ShipType, double>  shares{ { ShipType::Fighter, kFighterShare } };
        const std::vector<ShipType> largeShips = shipsBuiltAt( BuildingType::LargeStarport );
        for( const ShipType type : largeShips )
            shares[ type ] = ( 1.0 - kFighterShare ) / static_cast<double>( largeShips.size() );

        std::map<ShipType, double> rivals; // Counted by their strength.
        double                     total = 0.0;
        for( const auto& [ shipId, sighting ] : mSightings )
        {
            (void)shipId;
            const auto strength = static_cast<double>( fleetStrength( sighting.mType ) );
            rivals[ sighting.mType ] += strength;
            total += strength;
        }
        if( total <= 0.0 )
            return shares;
        for( auto& [ type, share ] : shares )
        {
            const std::optional<ShipType> prey = shipDefinition( type )->mStrongAgainst;
            share = std::lerp( share, prey ? rivals[ *prey ] / total : 0.0, reaction( mProfile ) * tuning( mDifficulty ).mReactionFactor );
        }
        return shares;
    }

    std::size_t NeutralAI::wantedWarships( const WorldState& world, std::size_t warships, bool expands ) const
    {
        const std::vector<Planet>& planets  = world.mGalaxy.planets();
        const auto                 colonies = static_cast<std::size_t>( std::count_if(
        planets.begin(), planets.end(), [ this ]( const Planet& planet ) { return planet.mOwnerFactionId == mFactionId; } ) );
        const std::size_t          guards   = std::min( 1 + colonies / kPlanetsPerWarship, kMaxGuards );
        const bool                 isInWar  = std::any_of( world.mFactions.begin(), world.mFactions.end(),
                                                           [ & ]( const auto& entry ) { return diplomacy::isAtWar( world, mFactionId, entry.first ); } );
        if( mProfile != AIProfile::Conqueror && ( mProfile != AIProfile::Settler || !isInWar ) )
            return guards;
        // What the income pays for, but no more than its colonies while it still expands.
        const double upkeep     = shipDefinition( ShipType::Fighter )->mUpkeep;
        const double income     = economy::empireOutput( world, mFactionId ).mCredits + static_cast<double>( warships ) * upkeep;
        const auto   affordable = static_cast<std::size_t>( std::max( income, 0.0 ) * kFleetIncomeShare / upkeep );
        const auto   planned    = static_cast<double>( expands ? std::min( affordable, colonies ) : affordable );
        return std::max( guards, static_cast<std::size_t>( planned * tuning( mDifficulty ).mFleetFactor ) );
    }

    void NeutralAI::watchRivals( const WorldState& world )
    {
        for( auto& [ shipId, sighting ] : mSightings )
        {
            (void)shipId;
            sighting.mSeconds += kUpdateIntervalSeconds;
        }
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            if( ship.mFactionId != mFactionId && isArmed( ship )
                && diplomacy::standing( world, mFactionId, ship.mFactionId ) != diplomacy::Standing::Friendly
                && WorldRules::isInSight( world, mFactionId, ship.mPosition ) )
                mSightings[ shipId ] = { ship.mType, 0.0 };
        }
        std::erase_if( mSightings, []( const auto& entry ) { return entry.second.mSeconds > kMemorySeconds; } );
    }

} // namespace gm
