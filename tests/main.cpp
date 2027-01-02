// library includes
#include <array>
#include <iostream>
#include <string_view>

// project includes
#include "TestRunner.hpp"

namespace
{

    struct TestArea
    {
        std::string_view mName;
        void ( *mFunction )( gm::test::TestRunner& );
    };

    constexpr std::array<TestArea, 18> kAreas{ {
    { "ai", gm::test::testAI },
    { "audio", gm::test::testAudio },
    { "colonization", gm::test::testColonization },
    { "conquest", gm::test::testConquest },
    { "construction", gm::test::testConstruction },
    { "diplomacy", gm::test::testDiplomacy },
    { "economy", gm::test::testEconomy },
    { "input", gm::test::testInput },
    { "landscape", gm::test::testLandscape },
    { "match", gm::test::testMatchSetup },
    { "options", gm::test::testOptions },
    { "outcome", gm::test::testOutcome },
    { "repairs", gm::test::testRepairs },
    { "research", gm::test::testResearch },
    { "saves", gm::test::testSaves },
    { "ships", gm::test::testShips },
    { "terrain", gm::test::testTerrain },
    { "trade", gm::test::testTrade },
    } };

} // namespace

// Runs the area named on the command line, or all of them.
int main( int argc, char** argv )
{
    const std::string_view wanted = argc > 1 ? argv[ 1 ] : "";
    bool                   found  = false;
    int                    failed = 0;
    for( const TestArea& area : kAreas )
    {
        if( !wanted.empty() && wanted != area.mName )
            continue;
        found = true;
        gm::test::TestRunner runner;
        area.mFunction( runner );
        failed += runner.failures();
        std::cout << area.mName << ": " << runner.checks() - runner.failures() << " of " << runner.checks() << " checks passed\n";
    }
    if( !found )
        std::cout << "Unknown test area: " << wanted << '\n';
    return found && failed == 0 ? 0 : 1;
}
