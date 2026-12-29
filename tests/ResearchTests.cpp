// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{

    void testResearch( TestRunner& runner )
    {
        TestMatch  match;
        Faction&   faction = match.faction( kPlayer );
        const auto choose  = [ & ]( Technology technology ) {
            return match.mRules.execute( match.mWorld, SelectResearch{ kPlayer, technology } );
        };
        const TechnologyDefinition& mining   = *technologyDefinition( Technology::Mining );
        const BuildingDefinition&   ironMine = *buildingDefinition( BuildingType::IronMine );

        runner.check( !choose( Technology::Rocketry ), "a technology needs its prerequisite" );
        runner.check( !isUnlocked( faction, ironMine ), "the iron mine starts locked" );
        match.advance( 600.0 );
        runner.check( choose( Technology::Mining ), "a technology without prerequisite can be chosen" );
        match.advance( 1.0 );
        runner.check( !hasTechnology( faction, Technology::Mining ), "waiting before choosing gives no head start" );
        faction.mResearchPoints = 0.0;

        const double seconds = mining.mResearchRequired / economy::empireOutput( match.mWorld, kPlayer ).mResearch;
        match.advance( seconds - 1.0 );
        runner.check( !hasTechnology( faction, Technology::Mining ), "research is not finished early" );
        faction.mResearchPoints += 50.0;
        match.advance( 1.0 );
        runner.check( hasTechnology( faction, Technology::Mining ), "enough research finishes the technology" );
        runner.checkNear( faction.mResearchPoints, 0.0, "surplus research is lost" );
        runner.check( !faction.mCurrentResearch, "the player chooses the next technology" );
        runner.check( isUnlocked( faction, ironMine ), "mining unlocks the iron mine" );
        runner.check( match.order( kPlayer, faction.mHomeworldId, BuildingType::IronMine ), "an unlocked building can be ordered" );
        runner.check( !choose( Technology::Mining ), "a technology is researched only once" );
        runner.check( choose( Technology::Rocketry ), "the prerequisite opens the next technology" );
        match.advance( 10.0 );
        runner.checkNear( faction.mResearchPoints, 10.0 * economy::empireOutput( match.mWorld, kPlayer ).mResearch,
                          "research flows into the chosen technology" );
        runner.check( !hasTechnology( match.faction( kOpponent ), Technology::Mining ), "opponents do not share technologies" );

        // Every technology can be reached, and the starport depends on one of them.
        for( std::size_t round = 0; round < technologyDefinitions().size(); ++round )
        {
            for( const TechnologyDefinition& definition : technologyDefinitions() )
            {
                if( canResearch( faction, definition.mTechnology ) )
                    faction.mTechnologies.push_back( definition.mTechnology );
            }
        }
        runner.check( technologyDefinition( Technology::DeepSpaceReconnaissance )->mPrerequisite == Technology::Spaceflight,
                      "the galaxy view can be researched from Spaceflight on" );
        runner.check( faction.mTechnologies.size() == technologyDefinitions().size(), "the whole technology tree can be reached" );
        runner.check( isUnlocked( faction, *buildingDefinition( BuildingType::Starport ) ), "the technology tree leads to the starport" );

        // The large buildings are worth their price: more on less ground.
        const auto beats = []( BuildingType large, BuildingType small, const auto& output ) {
            const BuildingDefinition& a = *buildingDefinition( large );
            const BuildingDefinition& b = *buildingDefinition( small );
            return a.mPrice > 0.0 && a.mRequiredTechnology
                   && output( a ) / static_cast<double>( a.mSurface.mFootprint.size() )
                      > output( b ) / static_cast<double>( b.mSurface.mFootprint.size() );
        };
        runner.check( beats( BuildingType::Refinery, BuildingType::IronMine, []( const auto& b ) { return b.mOutput.mIndustry; } )
                      && beats( BuildingType::ResearchCentre, BuildingType::Laboratory, []( const auto& b ) { return b.mOutput.mResearch; } )
                      && beats( BuildingType::FusionReactor, BuildingType::Windtrap,
                                []( const auto& b ) { return static_cast<double>( b.mEnergySupply ); } ),
                      "the large buildings use their ground better than the small ones" );
    }

} // namespace gm::test
