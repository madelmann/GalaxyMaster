// library includes
#include <array>
#include <cmath>
#include <optional>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/SpecialSites.hpp"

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
            runner.checkNear( match.faction( kPlayer ).mResearchPoints, 0.0, "research is lost while none is chosen" );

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

        void testShipUpkeep( TestRunner& runner )
        {
            TestMatch           match;
            double&             credits = match.faction( kPlayer ).mResources.mCredits;
            const Planet&       home    = match.homeworld( kPlayer );
            const double        upkeep  = shipDefinition( ShipType::Fighter )->mUpkeep;
            const double        income  = economy::empireOutput( match.mWorld, kPlayer ).mCredits;
            const std::uint32_t shipId  = match.addShip( kPlayer, ShipType::Fighter, home.mPosition );
            runner.checkNear( economy::empireOutput( match.mWorld, kPlayer ).mCredits, income - upkeep, "ships cost upkeep" );
            runner.checkNear( economy::empireOutput( match.mWorld, kOpponent ).mCredits, income, "rival ships do not" );

            // More ships than the income can pay for.
            while( economy::empireOutput( match.mWorld, kPlayer ).mCredits >= -income )
                match.addShip( kPlayer, ShipType::Fighter, home.mPosition );
            const double                costs    = income - economy::empireOutput( match.mWorld, kPlayer ).mCredits;
            const economy::ColonyOutput full     = economy::colonyOutput( match.mWorld, home );
            const double                research = economy::empireOutput( match.mWorld, kPlayer ).mResearch;
            credits                              = 1.0;
            runner.checkNear( economy::colonyOutput( match.mWorld, home ).mIndustry, full.mIndustry,
                              "output is not reduced while there are credits" );
            match.advance( 5.0 );
            runner.checkNear( credits, 0.0, "credits never become negative" );
            const economy::ColonyOutput reduced = economy::colonyOutput( match.mWorld, home );
            runner.checkNear( reduced.mIndustry, full.mIndustry * income / costs, "without credits industry drops in proportion" );
            runner.checkNear( economy::empireOutput( match.mWorld, kPlayer ).mResearch, research * income / costs, "and research too" );
            runner.checkNear( reduced.mCredits, full.mCredits, "but not the income" );
            runner.check( !match.order( kPlayer, home.mId, BuildingType::TradingPost ), "nothing new can be ordered" );

            runner.check( !match.mRules.execute( match.mWorld, ScrapShip{ kOpponent, shipId } ), "nobody can scrap a rival's ship" );
            while( !match.mWorld.mShips.empty() )
                match.mRules.execute( match.mWorld, ScrapShip{ kPlayer, match.mWorld.mShips.begin()->first } );
            runner.checkNear( economy::colonyOutput( match.mWorld, home ).mIndustry, full.mIndustry, "scrapping ships restores the output" );
            match.advance( 5.0 );
            runner.check( credits > 0.0 && match.order( kPlayer, home.mId, BuildingType::TradingPost ), "and lets the empire recover" );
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

        void testLargeConsumers( TestRunner& runner )
        {
            const int windtrap = buildingDefinition( BuildingType::Windtrap )->mEnergySupply;
            const int reactor  = buildingDefinition( BuildingType::FusionReactor )->mEnergySupply;
            int       demand   = 0;
            for( const BuildingType type : { BuildingType::Starport, BuildingType::LargeStarport, BuildingType::Refinery,
                                             BuildingType::ResearchCentre, BuildingType::CannonTower, BuildingType::ShieldGenerator } )
            {
                runner.check( buildingDefinition( type )->mEnergyDemand > windtrap, "a large building needs more than one Windtrap" );
                demand += buildingDefinition( type )->mEnergyDemand;
            }
            runner.check( demand > kHomeworldBaseEnergy + 2 * reactor, "all of them together need more than two Fusion Reactors" );
        }

        void testSpecialSites( TestRunner& runner )
        {
            const auto gain = []( BuildingType type, bool isOnSite ) {
                TestMatch                     match;
                const Planet&                 home     = match.homeworld( kPlayer );
                const PlanetMap&              map      = match.mWorld.mPlanetMaps.at( home.mId );
                const economy::ColonyOutput   before   = economy::colonyOutput( match.mWorld, home );
                BuildingInstance              building = match.addBuilding( home.mId, type );
                const std::optional<SiteKind> kind     = buildingDefinition( type )->mSurface.mMatchingSite;
                for( const SpecialSite& site : map.mSites )
                {
                    if( !isOnSite || site.mKind != kind )
                        continue;
                    building.mTileX = site.mTileX;
                    building.mTileY = site.mTileY;
                }
                match.mWorld.mBuildings.at( home.mId ).back() = building;
                const economy::ColonyOutput after             = economy::colonyOutput( match.mWorld, home );
                const BuildingOutput        shown             = economy::buildingOutput( match.mWorld, home, building );
                return std::array{ after.mIndustry - before.mIndustry, after.mResearch - before.mResearch,
                                   static_cast<double>( after.mEnergySupply - before.mEnergySupply ), shown.mIndustry + shown.mResearch };
            };
            for( const BuildingType type : { BuildingType::DrillingTower, BuildingType::Laboratory, BuildingType::Windtrap } )
            {
                const BuildingDefinition& definition = *buildingDefinition( type );
                const auto                elsewhere  = gain( type, false );
                const auto                onSite     = gain( type, true );
                runner.checkNear( elsewhere[ 0 ], definition.mOutput.mIndustry, definition.mName + " has its usual industry elsewhere" );
                runner.checkNear( onSite[ 0 ], ( 1.0 + kSiteBonus ) * definition.mOutput.mIndustry, "and more on an ore vein" );
                runner.checkNear( onSite[ 1 ], ( 1.0 + kSiteBonus ) * definition.mOutput.mResearch, "or research on a crystal field" );
                runner.checkNear( onSite[ 2 ], std::round( ( 1.0 + kSiteBonus ) * definition.mEnergySupply ),
                                  "or energy on a power source" );
                runner.checkNear( onSite[ 3 ], onSite[ 0 ] + onSite[ 1 ], "the building shows what it yields" );
            }
        }

    } // namespace

    void testEconomy( TestRunner& runner )
    {
        testIncome( runner );
        testEnergy( runner );
        testLargeConsumers( runner );
        testShipUpkeep( runner );
        testYield( runner );
        testSpecialSites( runner );
    }

} // namespace gm::test
