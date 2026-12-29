// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"

namespace gm::test
{

    void testAI( TestRunner& runner )
    {
        TestMatch match;
        NeutralAI ai;
        ai.configure( kOpponent, match.faction( kOpponent ).mHomeworldId );

        constexpr double kStepSeconds = 0.25;
        constexpr double kLimit       = 20.0 * 60.0;
        double           seconds      = 0.0;
        bool             allAccepted  = true;
        const auto       play         = [ & ]() {
            for( const GameCommand& command : ai.update( match.mWorld, match.mRules, kStepSeconds ) )
            {
                allAccepted = match.mRules.execute( match.mWorld, command ) && allAccepted;
            }
            match.advance( kStepSeconds, kStepSeconds );
            seconds += kStepSeconds;
        };
        const auto playFor = [ & ]( double duration ) {
            const double end = seconds + duration;
            while( seconds < end )
                play();
        };
        while( seconds < kLimit && match.buildingCount( match.homeworld( kOpponent ).mId, BuildingType::Starport ) == 0 )
            play();
        runner.check( seconds < kLimit, "the AI builds a starport within 20 minutes" );
        runner.check( match.faction( kOpponent ).mDiscoveredPlanetIds.size() == 1, "the AI knows nothing before its first ship" );

        const auto colonies = [ & ]() {
            const std::vector<Planet>& planets = match.mWorld.mGalaxy.planets();
            return std::count_if( planets.begin(), planets.end(),
                                  []( const Planet& planet ) { return planet.mOwnerFactionId == kOpponent; } );
        };
        const auto warships = [ & ]() {
            return std::count_if( match.mWorld.mShips.begin(), match.mWorld.mShips.end(), []( const auto& entry ) {
                return entry.second.mFactionId == kOpponent && entry.second.mType == ShipType::Warship;
            } );
        };
        const double expansionStart = seconds;
        while( seconds < expansionStart + 10.0 * 60.0 && colonies() < 3 )
            play();
        runner.check( match.faction( kOpponent ).mDiscoveredPlanetIds.size() > 3, "the AI explores with its ships" );
        runner.check( colonies() >= 3, "the AI founds colonies within 10 minutes of its starport" );
        while( seconds < expansionStart + 20.0 * 60.0 && warships() == 0 )
            play();
        runner.check( warships() > 0, "the AI builds warships" );

        // Every colony is developed and defended. One of them has hardly any energy.
        std::vector<std::uint32_t> colonyIds;
        for( const Planet& planet : match.mWorld.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == kOpponent && planet.mId != ai.mHomeworldId )
                colonyIds.push_back( planet.mId );
        }
        if( colonyIds.empty() )
            return;
        const std::uint32_t colonyId                     = colonyIds.front();
        match.mWorld.findPlanet( colonyId )->mBaseEnergy = 1;
        playFor( 5.0 * 60.0 );
        bool developed = true;
        bool powered   = true;
        for( const std::uint32_t id : colonyIds )
        {
            developed = developed && match.buildingCount( id, BuildingType::RocketTower ) > 0
                        && match.buildingCount( id, BuildingType::TradingPost ) > 0;
            powered = powered && economy::colonyOutput( match.mWorld, *match.mWorld.findPlanet( id ) ).mEfficiency == 1.0;
        }
        runner.check( developed, "the AI builds on its colonies and defends them" );
        runner.check( powered, "its colonies do not run short of energy" );
        runner.check( !match.faction( kOpponent ).mResources.isExhausted(), "its colonies do not ruin it" );
        const economy::ColonyOutput colony = economy::colonyOutput( match.mWorld, *match.mWorld.findPlanet( colonyId ) );
        runner.check( match.buildingCount( ai.mHomeworldId, BuildingType::DrillingTower ) == 1
                      && match.buildingCount( ai.mHomeworldId, BuildingType::Starport ) == 1
                      && colony.mEnergySupply - colony.mEnergyDemand < buildingDefinition( BuildingType::Windtrap )->mEnergySupply,
                      "the AI builds no more than it needs" );

        std::erase_if( match.mWorld.mBuildings.at( colonyId ),
                       []( const BuildingInstance& building ) { return building.mType == BuildingType::RocketTower; } );
        playFor( 3.0 * 60.0 );
        runner.check( match.buildingCount( colonyId, BuildingType::RocketTower ) == 1, "the AI replaces destroyed defences" );

        // A rival ship in the open attracts the AI's warships.
        const Planet&       home   = match.homeworld( kOpponent );
        const std::uint32_t target = match.addShip(
        kPlayer, ShipType::ColonyShip,
        home.mPosition - home.mPosition * ( ( home.mRadius + 25.0 ) / std::hypot( home.mPosition.mX, home.mPosition.mY ) ) );
        for( const double end = seconds + 60.0; seconds < end && match.mWorld.findShip( target ); )
            play();
        runner.check( !match.mWorld.findShip( target ), "the AI destroys a rival ship near its homeworld" );
        // A strong fleet goes for the nearest rival planet it knows.
        Planet& prey = *match.mWorld.findPlanet( match.homeworld( kPlayer ).mId );
        match.revealGalaxy();
        for( int i = 0; i < 4; ++i )
            match.addShip( kOpponent, ShipType::Warship, prey.mPosition + Vec2{ 60.0, 20.0 * i } );
        for( const double end = seconds + 180.0; seconds < end && prey.mOwnerFactionId == kPlayer; )
            play();
        runner.check( prey.mOwnerFactionId != kPlayer, "the AI conquers with its warships" );
        runner.check( allAccepted, "the AI only gives orders the rules allow" );
        // It goes on from another planet when it loses its homeworld.
        const std::uint32_t lostId = match.homeworld( kOpponent ).mId;
        match.mRules.colonizePlanet( match.mWorld, lostId, kPlayer );
        const Planet& lost = *match.mWorld.findPlanet( lostId );
        ai.update( match.mWorld, match.mRules, 2.0 );
        runner.check( lost.mOwnerFactionId == kPlayer && ai.mHomeworldId != lostId
                      && match.mWorld.findPlanet( ai.mHomeworldId )->mOwnerFactionId == kOpponent,
                      "the AI moves its base when its homeworld is lost" );
    }

} // namespace gm::test
