// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"

namespace gm::test
{
    namespace
    {

        void testEnergy( TestRunner& runner )
        {
            TestMatch     match;
            const Planet& planet = match.homeworld( kPlayer );
            // Laboratories until the planet's energy no longer suffices.
            while( economy::colonyOutput( match.mWorld, planet ).mEnergyDemand <= planet.mBaseEnergy )
            {
                runner.checkNear( economy::colonyOutput( match.mWorld, planet ).mEfficiency, 1.0, "enough energy means full output" );
                match.addBuilding( planet.mId, BuildingType::Laboratory );
            }
            const economy::ColonyOutput shortage   = economy::colonyOutput( match.mWorld, planet );
            const BuildingDefinition&   center     = *buildingDefinition( BuildingType::CommandCenter );
            const BuildingDefinition&   laboratory = *buildingDefinition( BuildingType::Laboratory );
            const double                count      = static_cast<double>( match.buildingCount( planet.mId, BuildingType::Laboratory ) );
            const double                efficiency = static_cast<double>( shortage.mEnergySupply ) / shortage.mEnergyDemand;
            runner.check( efficiency < 1.0, "the test creates a shortage" );
            runner.checkNear( shortage.mResearch, ( center.mOutput.mResearch + count * laboratory.mOutput.mResearch ) * efficiency,
                              "a shortage lowers output in proportion" );
            runner.checkNear( shortage.mUpkeep, count * laboratory.mUpkeep, "a shortage does not lower upkeep" );

            match.addBuilding( planet.mId, BuildingType::Windtrap );
            runner.checkNear( economy::colonyOutput( match.mWorld, planet ).mEfficiency, 1.0, "a windtrap ends the shortage" );
        }

        void testIncome( TestRunner& runner )
        {
            TestMatch             match;
            const BuildingOutput& center  = buildingDefinition( BuildingType::CommandCenter )->mOutput;
            const double          credits = match.faction( kPlayer ).mResources.mCredits;
            match.advance( 10.0 );
            runner.checkNear( match.faction( kPlayer ).mResources.mCredits, credits + 10.0 * center.mCredits,
                              "income arrives every second" );
            runner.checkNear( match.faction( kPlayer ).mResearchPoints, 10.0 * center.mResearch, "research is saved while none is chosen" );

            match.addBuilding( match.homeworld( kPlayer ).mId, BuildingType::Laboratory );
            runner.checkNear( economy::empireOutput( match.mWorld, kPlayer ).mCredits,
                              center.mCredits - buildingDefinition( BuildingType::Laboratory )->mUpkeep, "upkeep lowers the income" );
            runner.checkNear( economy::empireOutput( match.mWorld, kOpponent ).mCredits, center.mCredits,
                              "each player only pays for their own buildings" );

            TestMatch fine;
            TestMatch coarse;
            fine.advance( 30.0, 1.0 / 64.0 );
            coarse.advance( 30.0, 0.5 );
            runner.checkNear( fine.faction( kPlayer ).mResources.mCredits, coarse.faction( kPlayer ).mResources.mCredits,
                              "income does not depend on the step length" );
        }

        void testYield( TestRunner& runner )
        {
            const Species thea{ "Thea", PlanetType::Thea };
            Planet        planet;
            planet.mIndustryRichness = 1.4;
            planet.mResearchRichness = 0.8;
            const auto ideal         = economy::planetYield( thea, planet );
            runner.checkNear( ideal.mIndustry, 1.4, "richness raises industry" );
            runner.checkNear( ideal.mResearch, 0.8, "poor planets yield less research" );
            runner.checkNear( ideal.mCredits, 1.0, "richness does not affect credits" );

            planet.mType        = PlanetType::Desert;
            const auto suitable = economy::planetYield( thea, planet );
            planet.mType        = PlanetType::Vulcanic;
            const auto harsh    = economy::planetYield( thea, planet );
            runner.check( ideal.mIndustry > suitable.mIndustry && suitable.mIndustry > harsh.mIndustry,
                          "the home biome is best, a harsh one worst" );
            for( std::size_t a = 0; a < kPlanetBiomeCount; ++a )
            {
                for( std::size_t b = 0; b < kPlanetBiomeCount; ++b )
                {
                    const auto first  = static_cast<PlanetType>( a );
                    const auto second = static_cast<PlanetType>( b );
                    runner.check( economy::suitability( { "", first }, second ) == economy::suitability( { "", second }, first ),
                                  "suitability is mutual" );
                }
            }
        }

    } // namespace

    void testEconomy( TestRunner& runner )
    {
        testIncome( runner );
        testEnergy( runner );
        testYield( runner );
    }

} // namespace gm::test
