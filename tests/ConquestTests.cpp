// library includes
#include <algorithm>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"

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
                    ids.push_back( mMatch.addShip( kPlayer, ShipType::Warship, position ) );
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
            match.addBuilding( siege.mPlanetId, BuildingType::RocketTower );
            const std::uint32_t own   = match.addShip( kOpponent, ShipType::Scout, siege.planet().mPosition );
            const std::uint32_t rival = match.addShip( kPlayer, ShipType::Scout, siege.planet().mPosition + Vec2{ 0.0, 16.0 } );
            match.mRules.updateCombat( match.mWorld, 0.25 );
            runner.checkNear( match.mWorld.findShip( rival )->mHitPoints, shipDefinition( ShipType::Scout )->mHitPoints - tower.mShotDamage,
                              "a tower fires at rival ships" );
            runner.checkNear( match.mWorld.findShip( own )->mHitPoints, shipDefinition( ShipType::Scout )->mHitPoints,
                              "a tower spares its own side" );
        }

        void testOrders( TestRunner& runner )
        {
            Siege                            siege;
            TestMatch&                       match = siege.mMatch;
            const std::vector<std::uint32_t> ship{ match.addShip( kPlayer, ShipType::Warship, siege.planet().mPosition ) };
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
        testConqueredPlanet( runner );
        testDefence( runner );
        testOrders( runner );
        testPlanetWithoutCentre( runner );
    }

} // namespace gm::test
