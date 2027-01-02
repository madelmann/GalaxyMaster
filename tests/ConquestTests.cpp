// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        // A colony of the opponent that the player has discovered.
        struct Siege
        {
            TestMatch     mMatch;
            std::uint32_t mPlanetId{ 0 };

            Siege()
            {
                mMatch.revealGalaxy();
                mPlanetId = mMatch.freePlanet();
                mMatch.mRules.colonizePlanet( mMatch.mWorld, mPlanetId, kOpponent );
            }

            Planet& planet()
            {
                return *mMatch.mWorld.findPlanet( mPlanetId );
            }
            // Starts beside the planet; the ships keep clear of each other.
            std::vector<std::uint32_t> addWarships( int count )
            {
                std::vector<std::uint32_t> ids;
                for( int i = 0; i < count; ++i )
                {
                    const Vec2 position = planet().mPosition + Vec2{ planet().mRadius + 60.0, 20.0 * i };
                    ids.push_back( mMatch.addShip( kPlayer, ShipType::Fighter, position ) );
                }
                return ids;
            }
            bool attack( std::uint32_t factionId, const std::vector<std::uint32_t>& ships )
            {
                return mMatch.mRules.execute( mMatch.mWorld, AttackPlanet{ factionId, ships, mPlanetId } );
            }
            void removeCommandCenter()
            {
                std::erase_if( mMatch.mWorld.mBuildings.at( mPlanetId ),
                               []( const BuildingInstance& building ) { return building.mType == BuildingType::CommandCenter; } );
            }
        };

        void testSingleBuilding( TestRunner& runner )
        {
            Siege                            siege;
            TestMatch&                       match      = siege.mMatch;
            const BuildingInstance           laboratory = match.addBuilding( siege.mPlanetId, BuildingType::Laboratory );
            const BuildingInstance           starport   = match.addBuilding( siege.mPlanetId, BuildingType::Starport );
            const std::vector<std::uint32_t> ships      = siege.addWarships( 2 );
            const auto                       attack     = [ & ]( std::uint32_t factionId, std::uint32_t buildingId ) {
                return match.mRules.execute( match.mWorld, AttackBuilding{ factionId, ships, siege.mPlanetId, buildingId } );
            };
            runner.check( !attack( kPlayer, 999999 ), "a building that does not exist cannot be attacked" );
            runner.check( !attack( kOpponent, laboratory.mId ), "nor can one's own" );
            const auto fight = [ & ]( BuildingType type ) {
                for( int step = 0; step < 4 * 120 && match.buildingCount( siege.mPlanetId, type ) > 0; ++step )
                {
                    match.mRules.updateShips( match.mWorld, 0.25 );
                    match.mRules.updateCombat( match.mWorld, 0.25 );
                }
                match.mRules.updateShips( match.mWorld, 0.25 );
                return match.buildingCount( siege.mPlanetId, type ) == 0;
            };
            runner.check( attack( kPlayer, laboratory.mId ) && fight( BuildingType::Laboratory ), "warships destroy the chosen building" );
            const std::vector<BuildingInstance>& left = match.mWorld.mBuildings.at( siege.mPlanetId );
            runner.check(
            left.size() == 2
            && std::all_of( left.begin(), left.end(), []( const BuildingInstance& building ) { return building.mDamage == 0.0; } ),
            "and spare all others, even the command centre" );
            runner.check( siege.planet().mOwnerFactionId == kOpponent, "the planet keeps its owner" );
            runner.check( match.mWorld.findShip( ships.front() )->mAttackedPlanetId == 0, "then they wait for new orders" );

            match.faction( kOpponent ).mTechnologies = { Technology::Spaceflight };
            match.mRules.execute( match.mWorld, BuildShip{ kOpponent, siege.mPlanetId, starport.mId, ShipType::Scout } );
            runner.check( !match.mWorld.mShipQueues.empty() && attack( kPlayer, starport.mId ) && fight( BuildingType::Starport )
                          && match.mWorld.mShipQueues.empty(),
                          "a Starport takes its unfinished ships with it" );

            // Above the command centre, but with a target that is out of reach.
            const BuildingInstance distant = match.addBuilding( siege.mPlanetId, BuildingType::Laboratory );
            BuildingInstance&      moved   = match.mWorld.mBuildings.at( siege.mPlanetId ).back();
            const Vec2             centre  = match.positionOf( siege.mPlanetId, match.mWorld.mBuildings.at( siege.mPlanetId ).front() );
            const auto             offset  = [ & ]() { return match.positionOf( siege.mPlanetId, moved ) - centre; };
            const double           range   = shipDefinition( ShipType::Fighter )->mWeaponRange;
            // Towards the farther rim, and also out of reach from the tower that is built next.
            const int size = match.mWorld.mPlanetMaps.at( siege.mPlanetId ).mSize;
            const int step = match.mWorld.mBuildings.at( siege.mPlanetId ).front().mTileX * 2 < size ? 1 : -1;
            while( moved.mTileX > 0 && moved.mTileX + 1 < size && std::hypot( offset().mX, offset().mY ) <= range + 6.0 )
                moved.mTileX += step;
            runner.check( std::hypot( offset().mX, offset().mY ) > range, "the test puts the target out of reach" );
            Ship& passing          = *match.mWorld.findShip( ships.front() );
            passing.mPosition      = centre;
            passing.mReloadSeconds = 0.0;
            match.mWorld.mShips.erase( ships.back() );
            attack( kPlayer, distant.mId );
            match.mRules.updateCombat( match.mWorld, 0.25 );
            runner.checkNear( match.mWorld.mBuildings.at( siege.mPlanetId ).front().mDamage, 0.0,
                              "on their way to a building they spare the command centre" );
            const BuildingInstance guard                           = match.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
            match.mWorld.findShip( ships.front() )->mPosition      = match.positionOf( siege.mPlanetId, guard );
            match.mWorld.findShip( ships.front() )->mReloadSeconds = 0.0;
            match.mRules.updateCombat( match.mWorld, 0.25 );
            runner.check( match.mWorld.findBuilding( siege.mPlanetId, guard.mId )->mDamage > 0.0, "but fire back at defences" );
            match.mRules.execute( match.mWorld, DemolishBuilding{ kOpponent, match.positionOf( siege.mPlanetId, guard ) } );

            // An order for the whole planet replaces one for a building.
            const BuildingInstance second = match.addBuilding( siege.mPlanetId, BuildingType::Laboratory );
            attack( kPlayer, second.mId );
            siege.attack( kPlayer, ships );
            runner.check( match.mWorld.findShip( ships.front() )->mTargetBuildingId == 0, "the latest order counts" );
            for( const BuildingType type :
                 { BuildingType::DrillingTower, BuildingType::IronMine, BuildingType::Repair, BuildingType::Windtrap,
                   BuildingType::TradingPost, BuildingType::CommandCenter, BuildingType::RocketTower } )
                runner.check( buildingDefinition( type )->mHitPoints > 0.0, "every building can be destroyed" );
        }

        void testNextTarget( TestRunner& runner )
        {
            Siege                            siege;
            TestMatch&                       match      = siege.mMatch;
            const BuildingInstance           tower      = match.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
            const BuildingInstance           laboratory = match.addBuilding( siege.mPlanetId, BuildingType::Laboratory );
            const std::vector<std::uint32_t> ships      = siege.addWarships( 8 );
            const std::uint32_t              centreId   = match.mWorld.mBuildings.at( siege.mPlanetId ).front().mId;
            const auto                       fightUntil = [ & ]( const auto& isDone ) {
                for( double time = 0.0; time < 120.0 && !isDone(); time += 0.25 )
                {
                    match.mRules.updateShips( match.mWorld, 0.25 );
                    match.mRules.updateCombat( match.mWorld, 0.25 );
                    // Only their fire matters here, not whether they survive.
                    for( const std::uint32_t shipId : ships )
                        match.mWorld.findShip( shipId )->mHitPoints = shipDefinition( ShipType::Fighter )->mHitPoints;
                }
                return isDone();
            };
            const auto isGone = [ & ]( std::uint32_t buildingId ) {
                return [ &, buildingId ]() { return !match.mWorld.findBuilding( siege.mPlanetId, buildingId ); };
            };

            match.mRules.execute( match.mWorld, AttackBuilding{ kPlayer, ships, siege.mPlanetId, centreId } );
            runner.check( fightUntil( isGone( centreId ) ) && !isGone( tower.mId )(),
                          "ships destroy the chosen command centre before the tower next to it" );
            runner.check( fightUntil( isGone( tower.mId ) ), "then they attack the next defence in range without an order" );

            const Vec2          position = match.mWorld.findShip( ships.front() )->mPosition;
            const std::uint32_t first    = match.addShip( kOpponent, ShipType::Scout, position );
            runner.check( fightUntil( [ & ]() { return !match.mWorld.findShip( first ); } ), "and the next rival ship in range" );

            const std::uint32_t chosen = match.addShip( kOpponent, ShipType::Scout, position );
            const std::uint32_t next   = match.addShip( kOpponent, ShipType::Scout, position );
            match.mRules.execute( match.mWorld, AttackShip{ kPlayer, ships, chosen } );
            runner.check( fightUntil( [ & ]() { return !match.mWorld.findShip( chosen ) && !match.mWorld.findShip( next ); } ),
                          "after a chosen ship they go on to the next one too" );
            runner.checkNear( match.mWorld.findBuilding( siege.mPlanetId, laboratory.mId )->mDamage, 0.0,
                              "harmless buildings are only attacked on order" );
        }

        void testCommandCentreDefence( TestRunner& runner )
        {
            const BuildingDefinition centre  = *buildingDefinition( BuildingType::CommandCenter );
            const BuildingDefinition tower   = *buildingDefinition( BuildingType::RocketTower );
            const ShipDefinition     warship = *shipDefinition( ShipType::Fighter );
            runner.check( centre.mWeaponRange > 0.0
                          && centre.mShotDamage / centre.mReloadSeconds < 0.5 * tower.mShotDamage / tower.mReloadSeconds,
                          "a command centre is armed, but far weaker than a tower" );

            Siege                            siege;
            const std::vector<std::uint32_t> ship = siege.addWarships( 1 );
            siege.attack( kPlayer, ship );
            siege.mMatch.advance( 180.0 );
            const Ship* attacker = siege.mMatch.mWorld.findShip( ship.front() );
            runner.check( siege.planet().mOwnerFactionId == 0 && attacker, "a single warship beats a lone command centre" );
            runner.check( attacker && attacker->mHitPoints < warship.mHitPoints * 0.5, "but pays with most of its hull" );
        }

        void testHeavyWeapons( TestRunner& runner )
        {
            // Whether one ship destroys one building of this type without falling itself.
            const auto wins = []( ShipType attacker, BuildingType defence ) {
                Siege               siege;
                TestMatch&          match = siege.mMatch;
                const std::uint32_t id    = match.addShip( kPlayer, attacker,
                                                           siege.planet().mPosition + Vec2{ siege.planet().mRadius + 30.0, 0.0 } );
                match.addBuilding( siege.mPlanetId, defence );
                siege.removeCommandCenter();
                siege.attack( kPlayer, { id } );
                for( int step = 0; step < 4 * 240; ++step )
                {
                    match.mRules.updateShips( match.mWorld, 0.25 );
                    match.mRules.updateCombat( match.mWorld, 0.25 );
                }
                return match.mWorld.findShip( id ) && match.buildingCount( siege.mPlanetId, defence ) == 0;
            };
            runner.check( wins( ShipType::Battleship, BuildingType::RocketTower ), "a battleship beats a rocket tower" );
            runner.check( wins( ShipType::Battleship, BuildingType::CannonTower ), "and a cannon tower" );
            runner.check( !wins( ShipType::Fighter, BuildingType::CannonTower ), "but a fighter does not" );
            runner.check( wins( ShipType::Bomber, BuildingType::RocketTower ), "a bomber beats a rocket tower" );
            runner.check( !wins( ShipType::Destroyer, BuildingType::CannonTower ), "a destroyer is weak against defences" );
            // The damage of the first shot at a lone command centre.
            const auto firstShot = []( ShipType attacker ) {
                Siege               siege;
                TestMatch&          match  = siege.mMatch;
                const Vec2          centre = match.settlementPosition( siege.mPlanetId );
                const std::uint32_t id     = match.addShip( kPlayer, attacker, centre );
                siege.attack( kPlayer, { id } );
                match.mWorld.findShip( id )->mPosition = centre;
                match.mRules.updateCombat( match.mWorld, 0.01 );
                double damage = 0.0;
                for( const BuildingInstance& building : match.mWorld.mBuildings.at( siege.mPlanetId ) )
                    damage += building.mDamage;
                return damage;
            };
            for( const ShipType type : { ShipType::Fighter, ShipType::Bomber, ShipType::Destroyer, ShipType::Battleship } )
            {
                const ShipDefinition& ship = *shipDefinition( type );
                runner.check( std::abs( firstShot( type ) - ship.mShotDamage * ship.mBuildingFactor ) < 1e-6,
                              "the shot of a " + ship.mName + " has its own strength against buildings" );
            }
            const BuildingDefinition& cannon = *buildingDefinition( BuildingType::CannonTower );
            const BuildingDefinition& rocket = *buildingDefinition( BuildingType::RocketTower );
            runner.check( cannon.mShotDamage / cannon.mReloadSeconds > rocket.mShotDamage / rocket.mReloadSeconds
                          && cannon.mWeaponRange < rocket.mWeaponRange,
                          "a cannon tower is stronger than a rocket tower, but reaches less far" );
        }

        void testRuins( TestRunner& runner )
        {
            Siege                  siege;
            TestMatch&             match  = siege.mMatch;
            const std::uint32_t    planet = siege.mPlanetId;
            const BuildingInstance tower  = match.addBuilding( planet, BuildingType::RocketTower );
            const auto             ruins  = [ & ]() {
                const auto it = match.mWorld.mRuins.find( planet );
                return it != match.mWorld.mRuins.end() ? it->second : std::vector<Ruin>{};
            };
            const auto destroy = [ & ]( const BuildingInstance& building ) {
                const std::uint32_t shipId = match.addShip( kPlayer, ShipType::Fighter, match.positionOf( planet, building ) );
                match.mWorld.findShip( shipId )->mReloadSeconds = 0.0;
                std::vector<BuildingInstance>& buildings        = match.mWorld.mBuildings.at( planet );
                std::find_if( buildings.begin(), buildings.end(),
                              [ & ]( const BuildingInstance& candidate ) { return candidate.mId == building.mId; } )
                ->mDamage = buildingDefinition( building.mType )->mHitPoints - 0.1;
                match.mRules.execute( match.mWorld, AttackBuilding{ kPlayer, { shipId }, planet, building.mId } );
                const std::vector<Destruction> destructions = match.mRules.updateCombat( match.mWorld, 0.25 ).mDestructions;
                match.mWorld.mShips.erase( shipId );
                return destructions;
            };

            const std::vector<Destruction> destructions = destroy( tower );
            runner.check( destructions.size() == 1 && destructions.front().mFactionId == kOpponent && destructions.front().mRadius > 0.0,
                          "a destroyed building is reported" );
            runner.check( ruins().size() == 1 && ruins().front().mType == tower.mType && ruins().front().mTileX == tower.mTileX
                          && ruins().front().mTileY == tower.mTileY
                          && ruins().front().mSpecies == match.faction( kOpponent ).mSpecies.mHomeworldType,
                          "and leaves a ruin that looks like its owner's building" );

            // Next to the ruin, and then over a corner of it.
            match.revealGalaxy();
            match.faction( kOpponent ).mResources.mCredits = 10000.0;
            const auto place                               = [ & ]( int offsetX, int offsetY ) {
                SurfaceBuilding site = tower;
                site.mTileX += offsetX;
                site.mTileY += offsetY;
                return match.mRules.execute( match.mWorld,
                                                                           PlaceBuilding{ kOpponent, planet, match.positionOf( planet, site ), BuildingType::Windtrap } );
            };
            const bool isBeside = place( 2, 0 ) || place( -2, 0 ) || place( 0, 2 ) || place( 0, -2 );
            runner.check( isBeside && ruins().size() == 1, "building beside a ruin leaves it" );
            match.mRules.execute( match.mWorld, CancelConstruction{ kOpponent, planet, match.queue( planet ).front().mId } );
            runner.check( place( 1, 0 ) || place( -1, 0 ) || place( 0, 1 ) || place( 0, -1 ), "a ruin does not keep anyone from building" );
            runner.check( ruins().empty(), "a new building that overlaps a ruin removes it" );

            const BuildingInstance laboratory = match.addBuilding( planet, BuildingType::Laboratory );
            match.mRules.execute( match.mWorld, DemolishBuilding{ kOpponent, match.positionOf( planet, laboratory ) } );
            runner.check( ruins().empty(), "a demolished building leaves no ruin" );

            destroy( match.mWorld.mBuildings.at( planet ).front() );
            runner.check( ruins().size() == 1 && siege.planet().mOwnerFactionId == 0, "a command centre leaves a ruin too" );
            match.mRules.colonizePlanet( match.mWorld, planet, kPlayer );
            runner.check( ruins().empty(), "which a new command centre replaces" );
        }

        void testShield( TestRunner& runner )
        {
            const ShipDefinition warship = *shipDefinition( ShipType::Fighter );
            const double         shield  = buildingDefinition( BuildingType::ShieldGenerator )->mShield;
            Siege                siege;
            TestMatch&           match       = siege.mMatch;
            siege.planet().mBaseEnergy       = 100;
            const std::uint32_t laboratoryId = match.addBuilding( siege.mPlanetId, BuildingType::Laboratory ).mId;
            const std::uint32_t shipId       = match.addShip( kPlayer, ShipType::Fighter, {} );
            // The damage of a single shot at the laboratory.
            const auto damage = [ & ]() {
                BuildingInstance& target                        = *std::find_if( match.mWorld.mBuildings.at( siege.mPlanetId ).begin(),
                                                                                 match.mWorld.mBuildings.at( siege.mPlanetId ).end(),
                                                                                 [ & ]( const auto& building ) { return building.mId == laboratoryId; } );
                target.mDamage                                  = 0.0;
                match.mWorld.findShip( shipId )->mPosition      = match.positionOf( siege.mPlanetId, target ) + Vec2{ 2.0, 0.0 };
                match.mWorld.findShip( shipId )->mReloadSeconds = 0.0;
                match.mRules.execute( match.mWorld, AttackBuilding{ kPlayer, { shipId }, siege.mPlanetId, laboratoryId } );
                match.mRules.updateCombat( match.mWorld, 0.01 );
                return match.mWorld.findBuilding( siege.mPlanetId, laboratoryId )->mDamage;
            };
            runner.checkNear( damage(), warship.mShotDamage, "without a shield a building takes the whole damage" );
            match.addBuilding( siege.mPlanetId, BuildingType::ShieldGenerator );
            runner.checkNear( damage(), warship.mShotDamage * ( 1.0 - shield ), "a shield keeps off its share" );
            match.addBuilding( siege.mPlanetId, BuildingType::ShieldGenerator );
            runner.checkNear( damage(), warship.mShotDamage * ( 1.0 - shield ), "a second shield adds nothing" );
            siege.planet().mBaseEnergy = 0;
            runner.checkNear( damage(), warship.mShotDamage, "without energy there is no shield" );
        }

        void testConqueredPlanet( TestRunner& runner )
        {
            Siege      siege;
            TestMatch& match = siege.mMatch;
            for( const BuildingType type : { BuildingType::RocketTower, BuildingType::Laboratory, BuildingType::Starport } )
                match.addBuilding( siege.mPlanetId, type );
            match.faction( kOpponent ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
            match.order( kOpponent, siege.mPlanetId, BuildingType::Windtrap );
            const std::uint32_t starportId = match.mWorld.mBuildings.at( siege.mPlanetId ).back().mId;
            runner.check( match.mRules.execute( match.mWorld, BuildShip{ kOpponent, siege.mPlanetId, starportId, ShipType::Scout } ),
                          "the planet builds a ship when the attack begins" );

            const std::vector<std::uint32_t> fleet = siege.addWarships( 4 );
            siege.attack( kPlayer, fleet );
            bool centreFirst = false;
            for( int step = 0; step < 4 * 120 && siege.planet().mOwnerFactionId != 0; ++step )
            {
                match.mRules.updateShips( match.mWorld, 0.25 );
                match.mRules.updateCombat( match.mWorld, 0.25 );
                centreFirst = centreFirst
                              || ( match.buildingCount( siege.mPlanetId, BuildingType::CommandCenter ) == 0
                                   && match.buildingCount( siege.mPlanetId, BuildingType::RocketTower ) > 0 );
            }
            runner.check( siege.planet().mOwnerFactionId == 0, "a planet without centre and defences belongs to nobody" );
            runner.check( siege.planet().mLastOwnerFactionId == kOpponent, "a fallen planet remembers its last owner" );
            runner.check( !centreFirst, "warships destroy the defences first" );
            runner.check( match.buildingCount( siege.mPlanetId, BuildingType::Laboratory ) == 1
                          && match.buildingCount( siege.mPlanetId, BuildingType::Starport ) == 1,
                          "the other buildings survive" );
            runner.check( match.queue( siege.mPlanetId ).empty() && match.mWorld.mShipQueues.empty(), "all construction there ends" );
            match.mRules.updateShips( match.mWorld, 0.25 );
            runner.check( std::all_of( match.mWorld.mShips.begin(), match.mWorld.mShips.end(),
                                       []( const auto& entry ) { return entry.second.mAttackedPlanetId == 0; } ),
                          "the attack ends with the planet's fall" );
            runner.check( !siege.attack( kPlayer, fleet ), "a planet without owner cannot be attacked" );

            const std::uint32_t settler = match.addShip( kPlayer, ShipType::ColonyShip, siege.planet().mPosition );
            runner.check( match.mRules.execute( match.mWorld, ColonizePlanet{ kPlayer, settler, siege.mPlanetId } ),
                          "a colony ship can be sent to a fallen planet" );
            match.mRules.updateShips( match.mWorld, 0.25 );
            const std::vector<BuildingInstance>& buildings = match.mWorld.mBuildings.at( siege.mPlanetId );
            runner.check( siege.planet().mOwnerFactionId == kPlayer && buildings.size() == 3, "it founds a new command centre" );
            runner.check( std::all_of( buildings.begin(), buildings.end(),
                                       []( const BuildingInstance& building ) { return building.mFactionId == kPlayer; } ),
                          "the remaining buildings belong to the conqueror" );
            runner.check( economy::colonyOutput( match.mWorld, siege.planet() ).mResearch
                          > buildingDefinition( BuildingType::CommandCenter )->mOutput.mResearch * siege.planet().mResearchRichness * 0.6,
                          "and work for them" );
        }

        void testDefence( TestRunner& runner )
        {
            const BuildingDefinition tower = *buildingDefinition( BuildingType::RocketTower );
            runner.check( tower.mRequiredTechnology == Technology::Rocketry, "Rocketry brings the first defence" );
            // Whoever stays at home can always be ready before the first warship is.
            const auto isNeededFor = []( Technology needed, Technology technology ) {
                const TechnologyDefinition* definition = technologyDefinition( technology );
                while( definition && definition->mPrerequisite && definition->mPrerequisite != needed )
                    definition = technologyDefinition( *definition->mPrerequisite );
                return definition && definition->mPrerequisite == needed;
            };
            runner.check( isNeededFor( Technology::Rocketry, Technology::Spaceflight )
                          && isNeededFor( Technology::Rocketry, Technology::Warships ),
                          "it comes before the Starport and the first warship" );
            for( const int attackers : { 1, 2 } )
            {
                Siege siege;
                siege.mMatch.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
                runner.check( siege.attack( kPlayer, siege.addWarships( attackers ) ), "warships can attack a rival planet" );
                siege.mMatch.advance( 180.0 );
                const bool stands = siege.planet().mOwnerFactionId == kOpponent;
                if( attackers == 1 )
                    runner.check( stands && siege.mMatch.mWorld.mShips.empty(), "a tower beats a single warship" );
                else
                    runner.check( !stands && !siege.mMatch.mWorld.mShips.empty(), "two warships beat a tower" );
            }

            Siege      siege;
            TestMatch& match = siege.mMatch;
            const Vec2 site  = match.positionOf( siege.mPlanetId, match.addBuilding( siege.mPlanetId, BuildingType::RocketTower ) );
            siege.removeCommandCenter(); // It would fire as well.
            const std::uint32_t own   = match.addShip( kOpponent, ShipType::Scout, site );
            const std::uint32_t rival = match.addShip( kPlayer, ShipType::Scout, site + Vec2{ 0.0, tower.mWeaponRange * 0.4 } );
            match.mRules.updateCombat( match.mWorld, 0.25 );
            runner.checkNear( match.mWorld.findShip( rival )->mHitPoints, shipDefinition( ShipType::Scout )->mHitPoints - tower.mShotDamage,
                              "a tower fires at rival ships" );
            runner.checkNear( match.mWorld.findShip( own )->mHitPoints, shipDefinition( ShipType::Scout )->mHitPoints,
                              "a tower spares its own side" );

            // Ranges lie on the tilted surface: full to the side, half upwards and downwards.
            const auto shoot = [ & ]( const Vec2& offset ) {
                Siege                  duel;
                TestMatch&             fight    = duel.mMatch;
                const BuildingInstance building = fight.addBuilding( duel.mPlanetId, BuildingType::RocketTower );
                duel.removeCommandCenter();
                const double        reach   = shipDefinition( ShipType::Fighter )->mWeaponRange;
                const Vec2          middle  = WorldRules::buildingPosition( fight.mWorld, duel.planet(), building );
                const std::uint32_t scout   = fight.addShip( kPlayer, ShipType::Scout, middle + offset * tower.mWeaponRange );
                const std::uint32_t fighter = fight.addShip( kPlayer, ShipType::Fighter, middle + offset * reach );
                fight.mRules.updateCombat( fight.mWorld, 0.25 );
                // The tower picks one of both.
                const Ship* const first    = fight.mWorld.findShip( scout );
                const Ship* const second   = fight.mWorld.findShip( fighter );
                const bool        hitsShip = first->mHitPoints < shipDefinition( ShipType::Scout )->mHitPoints
                                      || second->mHitPoints < shipDefinition( ShipType::Fighter )->mHitPoints;
                return std::pair{ hitsShip, fight.mWorld.findBuilding( duel.mPlanetId, building.mId )->mDamage > 0.0 };
            };
            runner.check( shoot( { 0.9, 0.0 } ) == std::pair{ true, true }, "towers and ships reach each other to the side" );
            runner.check( shoot( { 0.0, 0.45 } ) == std::pair{ true, true }, "and half as far upwards" );
            runner.check( shoot( { 0.0, 0.9 } ).second == false, "but a ship farther up does not reach the tower" );
        }

        void testNeutralPlanet( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t neutral = match.neutralFaction();
            const Planet&       planet  = match.homeworld( neutral );
            match.revealGalaxy();
            match.addBuilding( planet.mId, BuildingType::RocketTower );
            const Vec2 site     = match.positionOf( planet.mId, match.mWorld.mBuildings.at( planet.mId ).back() );
            const auto fireOnce = [ & ]() {
                for( auto& [ shipId, ship ] : match.mWorld.mShips )
                {
                    (void)shipId;
                    ship.mReloadSeconds = 0.0;
                }
                match.mRules.updateCombat( match.mWorld, buildingDefinition( BuildingType::CommandCenter )->mReloadSeconds );
            };
            const double        hull      = shipDefinition( ShipType::Fighter )->mHitPoints;
            const std::uint32_t visitor   = match.addShip( kPlayer, ShipType::Fighter, site );
            const std::uint32_t bystander = match.addShip( kOpponent, ShipType::Scout, site + Vec2{ 1000.0, 0.0 } );
            const auto          damage    = [ & ]() { return match.mWorld.mBuildings.at( planet.mId ).back().mDamage; };
            fireOnce();
            runner.check( match.mWorld.findShip( visitor )->mHitPoints == hull && damage() == 0.0,
                          "warships and neutral planets leave each other alone" );
            runner.check( !match.mRules.canColonize( match.mWorld, kPlayer, planet.mId ), "a neutral planet is not free" );

            runner.check( match.mRules.execute( match.mWorld, AttackPlanet{ kPlayer, { visitor }, planet.mId } ),
                          "a neutral planet can be attacked on orders" );
            fireOnce();
            runner.check( damage() > 0.0, "then warships fire at it" );
            fireOnce();
            runner.check( match.mWorld.findShip( visitor )->mHitPoints < hull, "and it defends itself" );
            match.mWorld.mShips.erase( visitor );
            match.mWorld.findShip( bystander )->mPosition = site;
            fireOnce();
            runner.checkNear( match.mWorld.findShip( bystander )->mHitPoints, shipDefinition( ShipType::Scout )->mHitPoints,
                              "but stays at peace with everyone else" );
        }

        void testOrders( TestRunner& runner )
        {
            Siege      siege;
            TestMatch& match  = siege.mMatch;
            const Vec2 centre = match.positionOf( siege.mPlanetId, match.mWorld.mBuildings.at( siege.mPlanetId ).front() );
            const std::vector<std::uint32_t> ship{ match.addShip( kPlayer, ShipType::Fighter, centre ) };
            const std::vector<std::uint32_t> scout{ match.addShip( kPlayer, ShipType::Scout, { 0.0, 0.0 } ) };
            match.mRules.updateCombat( match.mWorld, 0.25 );
            runner.checkNear( match.mWorld.mBuildings.at( siege.mPlanetId ).front().mDamage, 0.0,
                              "warships attack no planet without an order" );
            runner.check( !siege.attack( kPlayer, scout ), "unarmed ships cannot attack a planet" );
            runner.check( !siege.attack( kOpponent, ship ), "nobody can give orders to another player's warships" );
            const std::uint32_t home = match.homeworld( kPlayer ).mId;
            runner.check( !match.mRules.execute( match.mWorld, AttackPlanet{ kPlayer, ship, home } ), "own planets cannot be attacked" );
            match.faction( kPlayer ).mDiscoveredPlanetIds = { home };
            runner.check( !siege.attack( kPlayer, ship ), "an undiscovered planet cannot be attacked" );
            match.revealGalaxy();
            runner.check( siege.attack( kPlayer, ship ), "a warship can attack a discovered rival planet" );
            match.mRules.updateCombat( match.mWorld, 1.0 );
            runner.check( match.mWorld.mBuildings.at( siege.mPlanetId ).front().mDamage > 0.0, "then it fires at the command centre" );
            match.mRules.execute( match.mWorld, MoveShips{ kPlayer, ship, { 0.0, 0.0 } } );
            runner.check( match.mWorld.findShip( ship.front() )->mAttackedPlanetId == 0, "a new destination ends the attack" );
        }

        void testPlanetWithoutCentre( TestRunner& runner )
        {
            Siege                  siege;
            TestMatch&             match = siege.mMatch;
            const BuildingInstance tower = match.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
            siege.removeCommandCenter();
            runner.check( !match.order( kOpponent, siege.mPlanetId, BuildingType::Windtrap ), "nothing is built without a command centre" );
            runner.check( !match.mRules.canColonize( match.mWorld, kPlayer, siege.mPlanetId ), "its defences still hold the planet" );
            runner.check( match.mRules.canColonize( match.mWorld, kOpponent, siege.mPlanetId ), "its owner can send a colony ship" );
            runner.check( match.mRules.colonizePlanet( match.mWorld, siege.mPlanetId, kOpponent )
                          && match.buildingCount( siege.mPlanetId, BuildingType::CommandCenter ) == 1,
                          "which replaces the command centre" );

            const BuildingInstance second = match.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
            siege.removeCommandCenter();
            match.mRules.execute( match.mWorld, DemolishBuilding{ kOpponent, match.positionOf( siege.mPlanetId, second ) } );
            runner.check( match.buildingCount( siege.mPlanetId, BuildingType::RocketTower ) == 1
                          && siege.planet().mOwnerFactionId == kOpponent,
                          "a single defence still holds the planet" );
            match.mRules.execute( match.mWorld, DemolishBuilding{ kOpponent, match.positionOf( siege.mPlanetId, tower ) } );
            runner.check( siege.planet().mOwnerFactionId == 0, "demolishing the last defence gives the planet up" );
        }

    } // namespace

    void testConquest( TestRunner& runner )
    {
        testCommandCentreDefence( runner );
        testConqueredPlanet( runner );
        testHeavyWeapons( runner );
        testNextTarget( runner );
        testRuins( runner );
        testShield( runner );
        testDefence( runner );
        testNeutralPlanet( runner );
        testOrders( runner );
        testPlanetWithoutCentre( runner );
        testSingleBuilding( runner );
    }

} // namespace gm::test
