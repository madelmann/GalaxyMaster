// library includes
#include <algorithm>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"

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
                const bool accepted = match.mRules.execute( match.mWorld, command );
                allAccepted         = allAccepted && accepted;
                if( const auto* placement = std::get_if<PlaceBuilding>( &command ) )
                    ai.onPlacementResult( kOpponent, placement->mType, accepted );
            }
            match.advance( kStepSeconds, kStepSeconds );
            seconds += kStepSeconds;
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
        const double expansionStart = seconds;
        while( seconds < expansionStart + 10.0 * 60.0 && colonies() < 3 )
            play();
        runner.check( match.faction( kOpponent ).mDiscoveredPlanetIds.size() > 3, "the AI explores with its ships" );
        runner.check( colonies() >= 3, "the AI founds colonies within 10 minutes of its starport" );
        runner.check( allAccepted, "the AI only gives orders the rules allow" );
        runner.check( match.mWorld.mBuildings[ match.homeworld( kPlayer ).mId ].size() == 1, "the AI leaves the player's planet alone" );
    }

} // namespace gm::test
