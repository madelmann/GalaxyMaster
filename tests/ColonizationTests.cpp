// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"

namespace gm::test
{

    void testColonization( TestRunner& runner )
    {
        TestMatch           match;
        const std::uint32_t planetId = match.freePlanet();
        const Vec2          position = match.mWorld.findPlanet( planetId )->mPosition;
        ResourceStock&      stock    = match.faction( kPlayer ).mResources;
        const auto          colonize = [ & ]( std::uint32_t factionId, const Vec2& target ) {
            return match.mRules.execute( match.mWorld, ColonizePlanet{ factionId, target } );
        };

        stock.mCredits = economy::kColonyCost - 1.0;
        runner.check( !colonize( kPlayer, position ), "a colony needs enough credits" );
        runner.check( match.mWorld.findPlanet( planetId )->mOwnerFactionId == 0, "a refused colony leaves the planet free" );
        runner.checkNear( stock.mCredits, economy::kColonyCost - 1.0, "a refused colony costs nothing" );

        const double income = economy::empireOutput( match.mWorld, kPlayer ).mCredits;
        stock.mCredits      = economy::kColonyCost + 5.0;
        runner.check( colonize( kPlayer, position ), "a free planet can be colonized" );
        runner.checkNear( stock.mCredits, 5.0, "a colony costs its price once" );
        runner.check( match.mWorld.findPlanet( planetId )->mOwnerFactionId == kPlayer, "the planet belongs to the player" );
        runner.check( match.buildingCount( planetId, BuildingType::CommandCenter ) == 1, "a colony starts with a command centre" );
        runner.check( economy::empireOutput( match.mWorld, kPlayer ).mCredits > income, "a colony raises the income" );
        runner.check( match.order( kPlayer, planetId, BuildingType::Windtrap ), "the player can build on the colony" );

        stock.mCredits                                 = 10000.0;
        match.faction( kOpponent ).mResources.mCredits = 10000.0;
        runner.check( !colonize( kPlayer, position ), "an own planet cannot be colonized again" );
        runner.check( !colonize( kOpponent, position ), "an opponent cannot colonize an owned planet" );
        runner.check( !colonize( kPlayer, match.homeworld( kOpponent ).mPosition ), "a homeworld cannot be colonized" );
        runner.check( !colonize( kPlayer, { 1.0e6, 1.0e6 } ), "empty space cannot be colonized" );
        runner.checkNear( stock.mCredits, 10000.0, "refused attempts cost nothing" );
    }

} // namespace gm::test
