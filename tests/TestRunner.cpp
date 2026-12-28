// library includes
#include <cmath>
#include <iostream>

// project includes
#include "TestRunner.hpp"

namespace gm::test
{

    void TestRunner::check( bool passed, std::string_view expectation, std::source_location location )
    {
        ++mChecks;
        if( passed )
            return;
        ++mFailures;
        std::cout << location.file_name() << ':' << location.line() << ": failed: " << expectation << '\n';
    }

    void TestRunner::checkNear( double actual, double expected, std::string_view expectation, std::source_location location )
    {
        const bool passed = std::abs( actual - expected ) < 1e-6;
        check( passed, expectation, location );
        if( !passed )
            std::cout << "    expected " << expected << ", got " << actual << '\n';
    }

} // namespace gm::test
