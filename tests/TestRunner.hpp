#pragma once

// library includes
#include <source_location>
#include <string_view>

namespace gm::test
{

    // Counts checks and reports failed ones with their file and line.
    class TestRunner
    {
     public:
        void check( bool passed, std::string_view expectation, std::source_location location = std::source_location::current() );
        void checkNear( double actual, double expected, std::string_view expectation,
                        std::source_location location = std::source_location::current() );
        int  checks() const
        {
            return mChecks;
        }
        int failures() const
        {
            return mFailures;
        }

     private:
        int mChecks{ 0 };
        int mFailures{ 0 };
    };

    void testAI( TestRunner& runner );
    void testAudio( TestRunner& runner );
    void testColonization( TestRunner& runner );
    void testConquest( TestRunner& runner );
    void testConstruction( TestRunner& runner );
    void testDiplomacy( TestRunner& runner );
    void testEconomy( TestRunner& runner );
    void testInput( TestRunner& runner );
    void testLandscape( TestRunner& runner );
    void testMatchSetup( TestRunner& runner );
    void testOptions( TestRunner& runner );
    void testOutcome( TestRunner& runner );
    void testRepairs( TestRunner& runner );
    void testResearch( TestRunner& runner );
    void testSaves( TestRunner& runner );
    void testShips( TestRunner& runner );
    void testTerrain( TestRunner& runner );
    void testTrade( TestRunner& runner );

} // namespace gm::test
