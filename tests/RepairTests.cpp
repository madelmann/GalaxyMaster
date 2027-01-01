// library includes
#include <algorithm>
#include <cmath>
#include <utility>
#include <variant>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"

namespace gm::test
{
    namespace
    {

        const double kCentreRate = buildingDefinition( BuildingType::CommandCenter )->mShipRepairRate;
        const double kRate       = buildingDefinition( BuildingType::Repair )->mRepairRate;
        const double kHull       = shipDefinition( ShipType::Fighter )->mHitPoints;

        // The player's homeworld with a Repair Station.
        struct Yard
        {
            TestMatch     mMatch;
            std::uint32_t mPlanetId{ 0 };

            explicit Yard( bool hasStation = true )
            {
                mPlanetId = mMatch.homeworld( kPlayer ).mId;
                if( hasStation )
                    mMatch.addBuilding( mPlanetId, BuildingType::Repair );
            }

            std::uint32_t addDamagedShip( std::uint32_t factionId, double distanceFromRim )
            {
                const Planet&       planet                   = mMatch.homeworld( kPlayer );
                const std::uint32_t shipId                   = mMatch.addShip( factionId, ShipType::Fighter,
                                                                               planet.mPosition + Vec2{ planet.mRadius + distanceFromRim, 0.0 } );
                mMatch.mWorld.findShip( shipId )->mHitPoints = 1.0;
                return shipId;
            }
            double& credits()
            {
                return mMatch.faction( kPlayer ).mResources.mCredits;
            }
            double hitPoints( std::uint32_t shipId ) const
            {
                const Ship* ship = mMatch.mWorld.findShip( shipId );
                return ship ? ship->mHitPoints : 0.0;
            }
            void repair( double seconds )
            {
                for( double time = 0.0; time < seconds; time += 0.25 )
                    mMatch.mRules.updateRepairs( mMatch.mWorld, 0.25 );
            }
        };

        void testComputerPlayer( TestRunner& runner )
        {
            TestMatch     match;
            const Planet& home = match.homeworld( kOpponent );
            match.addBuilding( home.mId, BuildingType::RocketTower );
            match.addBuilding( home.mId, BuildingType::Laboratory );
            std::vector<BuildingInstance>& buildings = match.mWorld.mBuildings.at( home.mId );
            BuildingInstance&              tower     = buildings[ buildings.size() - 2 ];
            BuildingInstance&              centre    = buildings.front();
            double&                        credits   = match.faction( kOpponent ).mResources.mCredits;
            const auto                     think     = [ & ]() {
                NeutralAI ai;
                ai.configure( kOpponent, home.mId );
                std::size_t repairs = 0;
                for( const GameCommand& command : ai.update( match.mWorld, match.mRules, 2.0 ) )
                {
                    if( !std::holds_alternative<RepairBuilding>( command ) )
                        continue;
                    ++repairs;
                    runner.check( match.mRules.execute( match.mWorld, command ), "its repair orders are valid" );
                }
                return repairs;
            };
            credits = 5000.0;
            runner.check( think() == 0, "a computer player repairs nothing while all is intact" );
            tower.mDamage = 50.0;
            runner.check( think() == 1 && tower.mIsRepaired, "it has damaged buildings repaired" );
            runner.check( think() == 0, "and orders that only once" );

            // Enough for one of them.
            tower.mIsRepaired        = false;
            buildings.back().mDamage = 50.0;
            credits                  = 50.0 * WorldRules::kRepairCreditsPerHitPoint;
            std::swap( tower, buildings.back() );
            runner.check( think() == 1 && buildings.back().mIsRepaired && !tower.mIsRepaired, "short of credits, defences come first" );
            credits        = 0.0;
            centre.mDamage = 50.0;
            runner.check( think() == 0, "without credits it orders nothing" );
        }

        void testCommandCentre( TestRunner& runner )
        {
            Yard                yard( false );
            const double        before = yard.credits();
            const std::uint32_t shipId = yard.addDamagedShip( kPlayer, -10.0 );
            runner.check( WorldRules::isUnderRepair( yard.mMatch.mWorld, *yard.mMatch.mWorld.findShip( shipId ) ),
                          "a command centre repairs ships without a station" );
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( shipId ), 1.0 + 5.0 * kCentreRate, "at its own rate" );
            runner.checkNear( before - yard.credits(), 5.0 * kCentreRate * WorldRules::kRepairCreditsPerHitPoint,
                              "for the same price per hit point" );
            runner.check( kCentreRate > 0.0 && kCentreRate <= kRate / 4.0, "which is far slower than a station" );

            for( int i = 0; i < 4; ++i )
                yard.mMatch.addBuilding( yard.mPlanetId, BuildingType::DrillingTower );
            yard.mMatch.homeworld( kPlayer ).mBaseEnergy = 0;
            BuildingInstance& centre                     = yard.mMatch.mWorld.mBuildings.at( yard.mPlanetId ).front();
            centre.mDamage                               = 100.0;
            const std::uint32_t second                   = yard.addDamagedShip( kPlayer, -10.0 );
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( second ), 1.0 + 2.5 * kCentreRate,
                              "ships share its rate, which does not depend on industry or energy" );
            runner.checkNear( centre.mDamage, 100.0, "it does not repair buildings" );

            yard.credits() = WorldRules::kRepairCreditsPerHitPoint * 0.1;
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( second ), 1.05 + 2.5 * kCentreRate, "and stops when the credits run out" );
        }

        void testCosts( TestRunner& runner )
        {
            Yard                yard;
            const double        before = yard.credits();
            const std::uint32_t shipId = yard.addDamagedShip( kPlayer, -10.0 );
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( shipId ), 1.0 + 5.0 * ( kRate + kCentreRate ),
                              "a station and the command centre repair a ship at their rates" );
            runner.checkNear( before - yard.credits(), 5.0 * ( kRate + kCentreRate ) * WorldRules::kRepairCreditsPerHitPoint,
                              "every hit point costs credits" );
            runner.check( WorldRules::isUnderRepair( yard.mMatch.mWorld, *yard.mMatch.mWorld.findShip( shipId ) ),
                          "the ship is under repair" );

            yard.mMatch.mWorld.findShip( shipId )->mHitPoints = kHull - 0.1;
            yard.repair( 5.0 );
            const double paid = yard.credits();
            runner.checkNear( yard.hitPoints( shipId ), kHull, "a ship is never more than intact" );
            yard.repair( 5.0 );
            runner.checkNear( yard.credits(), paid, "nothing is paid once everything is repaired" );
            runner.check( !WorldRules::isUnderRepair( yard.mMatch.mWorld, *yard.mMatch.mWorld.findShip( shipId ) ),
                          "an intact ship is not under repair" );

            yard.mMatch.mWorld.findShip( shipId )->mHitPoints = 1.0;
            yard.credits()                                    = WorldRules::kRepairCreditsPerHitPoint * 0.1;
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( shipId ), 1.1, "repairs stop when the credits run out" );
            runner.checkNear( yard.credits(), 0.0, "and never cause debt" );
        }

        void testOrders( TestRunner& runner )
        {
            Yard              yard( false );
            TestMatch&        match    = yard.mMatch;
            BuildingInstance& centre   = match.mWorld.mBuildings.at( yard.mPlanetId ).front();
            const Planet&     home     = match.homeworld( kPlayer );
            const Vec2        position = planetMapTileCenter( home, match.mWorld.mPlanetMaps.at( home.mId ), centre.mTileX, centre.mTileY );
            const auto        order    = [ & ]( std::uint32_t factionId, bool starts ) {
                return match.mRules.execute( match.mWorld, RepairBuilding{ factionId, position, starts } );
            };
            const double rate  = WorldRules::kOrderedRepairRate;
            const double price = WorldRules::kRepairCreditsPerHitPoint;

            runner.check( !order( kPlayer, true ), "an intact building cannot be repaired" );
            centre.mDamage = 100.0;
            runner.check( !order( kOpponent, true ), "nor can a rival's" );
            runner.check( order( kPlayer, true ) && centre.mIsRepaired, "a damaged building of one's own can" );
            const double before = yard.credits();
            yard.repair( 5.0 );
            runner.checkNear( centre.mDamage, 100.0 - 5.0 * rate, "it is repaired over time, without a station" );
            runner.checkNear( before - yard.credits(), 5.0 * rate * price, "for credits" );

            runner.check( order( kPlayer, false ), "the repair can be stopped" );
            yard.repair( 5.0 );
            runner.checkNear( centre.mDamage, 100.0 - 5.0 * rate, "and then does not go on" );

            order( kPlayer, true );
            yard.credits() = price * 0.1;
            yard.repair( 5.0 );
            runner.checkNear( centre.mDamage, 99.9 - 5.0 * rate, "it pauses when the credits run out" );
            runner.checkNear( yard.credits(), 0.0, "without causing debt" );
            yard.credits() = 1000.0;
            centre.mDamage = rate * 0.5;
            yard.repair( 5.0 );
            runner.checkNear( centre.mDamage, 0.0, "it goes on with new credits until the building is intact" );
            runner.checkNear( yard.credits(), 1000.0 - rate * 0.5 * price, "and costs nothing after that" );
            runner.check( !centre.mIsRepaired, "which ends the order" );

            match.revealGalaxy();
            // Without a command centre the planet is lost, and orders of its owner with it.
            match.addBuilding( home.mId, BuildingType::Laboratory );
            std::vector<BuildingInstance>& buildings = match.mWorld.mBuildings.at( home.mId );
            buildings.back().mIsRepaired             = true;
            buildings.front().mDamage                = buildingDefinition( BuildingType::CommandCenter )->mHitPoints - 0.01;
            match.addShip( kOpponent, ShipType::Fighter, home.mPosition + Vec2{ home.mRadius, 0.0 } );
            match.mRules.attackPlanet( match.mWorld, kOpponent, { match.mWorld.mShips.begin()->first }, home.mId );
            for( int i = 0; i < 40 && home.mOwnerFactionId == kPlayer; ++i )
            {
                match.mRules.updateShips( match.mWorld, 0.25 );
                match.mRules.updateCombat( match.mWorld, 0.25 );
            }
            runner.check( home.mOwnerFactionId == 0 && !buildings.empty() && !buildings.back().mIsRepaired,
                          "losing the planet ends the repairs on it" );
        }

        void testRetreat( TestRunner& runner )
        {
            TestMatch match;
            NeutralAI ai;
            ai.configure( kOpponent, match.faction( kOpponent ).mHomeworldId );
            match.revealGalaxy();
            const Planet& home = match.homeworld( kOpponent );
            const Planet& prey = match.homeworld( kPlayer );
            // Out of reach of the command centre, which would destroy it.
            const std::uint32_t shipId = match.addShip( kOpponent, ShipType::Fighter, prey.mPosition + Vec2{ prey.mRadius, 0.0 } );
            const Ship&         ship   = *match.mWorld.findShip( shipId );
            const auto          think  = [ & ]() {
                for( const GameCommand& command : ai.update( match.mWorld, match.mRules, 2.0 ) )
                    match.mRules.execute( match.mWorld, command );
            };
            const auto isRetreating = [ & ]() {
                return ship.mHasDestination && ship.mAttackedPlanetId == 0 && WorldRules::isInRepairRange( home, ship.mDestination );
            };
            const auto attack = [ & ]( double hitPoints ) {
                match.mWorld.findShip( shipId )->mHitPoints = hitPoints;
                match.mRules.execute( match.mWorld, AttackPlanet{ kOpponent, { shipId }, prey.mId } );
                think();
            };

            attack( 1.0 );
            runner.check( ship.mAttackedPlanetId == prey.mId, "without a Repair Station the AI fights to the end" );
            match.addBuilding( home.mId, BuildingType::Repair );
            // The surface is only half as high as it is wide.
            const Vec2 start                           = ship.mPosition;
            match.mWorld.findShip( shipId )->mPosition = home.mPosition + Vec2{ 0.0, home.mRadius + 40.0 };
            attack( 1.0 );
            runner.check( isRetreating(), "a retreat from below ends above the surface too" );
            match.mWorld.findShip( shipId )->mPosition       = start;
            match.mWorld.findShip( shipId )->mHasDestination = false;
            attack( kHull * 0.9 );
            runner.check( ship.mAttackedPlanetId == prey.mId, "slightly damaged warships of the AI fight on" );
            attack( 1.0 );
            runner.check( isRetreating(), "badly damaged ones return for repairs" );

            for( double seconds = 0.0; seconds < 300.0 && ship.mHitPoints < kHull; seconds += 2.0 )
            {
                think();
                match.advance( 2.0 );
            }
            runner.checkNear( ship.mHitPoints, kHull, "and stay until they are repaired" );

            // Out of sight of any rival, and without an order.
            const Vec2 away = home.mPosition
                              - home.mPosition * ( ( home.mRadius + 50.0 ) / std::hypot( home.mPosition.mX, home.mPosition.mY ) );
            match.mWorld.findShip( shipId )->mPosition       = away;
            match.mWorld.findShip( shipId )->mHasDestination = false;
            think();
            runner.check( !ship.mHasDestination, "an intact warship on guard stays where it is" );
            match.mWorld.findShip( shipId )->mHitPoints = kHull * 0.9;
            think();
            runner.check( isRetreating(), "even slight damage is repaired between fights" );
        }

        void testSharing( TestRunner& runner )
        {
            Yard                yard;
            const std::uint32_t first = yard.addDamagedShip( kPlayer, -10.0 );
            BuildingInstance&   tower = [ & ]() -> BuildingInstance& {
                yard.mMatch.addBuilding( yard.mPlanetId, BuildingType::RocketTower );
                return yard.mMatch.mWorld.mBuildings.at( yard.mPlanetId ).back();
            }();
            tower.mDamage             = 100.0;
            const std::uint32_t far   = yard.addDamagedShip( kPlayer, 1.0 );
            const std::uint32_t rival = yard.addDamagedShip( kOpponent, -5.0 );
            yard.repair( 5.0 );
            runner.checkNear( yard.hitPoints( first ), 1.0 + 2.5 * kRate + 5.0 * kCentreRate, "a station shares its rate" );
            runner.checkNear( tower.mDamage, 100.0 - 2.5 * kRate, "it repairs the buildings of its planet too" );
            runner.checkNear( yard.hitPoints( far ), 1.0, "ships beside the planet are not repaired" );
            runner.checkNear( yard.hitPoints( rival ), 1.0, "nor are rival ships" );

            Yard                weak;
            const std::uint32_t slow                     = weak.addDamagedShip( kPlayer, -10.0 );
            weak.mMatch.homeworld( kPlayer ).mBaseEnergy = buildingDefinition( BuildingType::Repair )->mEnergyDemand / 2;
            weak.repair( 5.0 );
            runner.checkNear( weak.hitPoints( slow ), 1.0 + 2.5 * kRate + 5.0 * kCentreRate, "a lack of energy slows a station down" );

            runner.check( buildingDefinition( BuildingType::Repair )->mRequiredTechnology == Technology::Warships,
                          "repairs come with the Warships technology" );
        }

    } // namespace

    void testRepairs( TestRunner& runner )
    {
        testCommandCentre( runner );
        testComputerPlayer( runner );
        testCosts( runner );
        testOrders( runner );
        testRetreat( runner );
        testSharing( runner );
    }

} // namespace gm::test
