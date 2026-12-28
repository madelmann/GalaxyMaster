// library includes
#include <cmath>
#include <set>
#include <string>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"

namespace gm::test
{
    namespace
    {

        double landShare( const Planet& planet, const PlanetMap& map )
        {
            int land  = 0;
            int total = 0;
            for( int y = 0; y < map.mSize; ++y )
            {
                for( int x = 0; x < map.mSize; ++x )
                {
                    if( !planetMapTileIsWithinPlanet( planet, map, x, y ) )
                        continue;
                    ++total;
                    land += map.at( x, y ).mPassable ? 1 : 0;
                }
            }
            return total > 0 ? static_cast<double>( land ) / total : 0.0;
        }

        void testFairStart( TestRunner& runner, const MatchOptions& options )
        {
            TestMatch                  match( options );
            const std::string          context = " (seed " + std::to_string( options.mGalaxySeed ) + ")";
            const std::vector<Planet>& planets = match.mWorld.mGalaxy.planets();
            runner.check( planets.size() == planetCount( options.mGalaxySize ), "the galaxy has the promised size" + context );
            runner.check( match.mWorld.mFactions.size() == static_cast<std::size_t>( options.mOpponents ) + 1,
                          "every player takes part" + context );

            std::set<std::uint32_t> homeworlds;
            std::set<PlanetType>    biomes;
            for( const auto& [ factionId, faction ] : match.mWorld.mFactions )
            {
                const Planet& home = match.homeworld( factionId );
                homeworlds.insert( home.mId );
                biomes.insert( home.mType );
                runner.check( home.mOwnerFactionId == factionId, "players own their homeworld" + context );
                runner.check( home.mType == faction.mSpecies.mHomeworldType, "the homeworld has the species' biome" + context );
                runner.check( home.mRadius == kHomeworldRadius && home.mBaseEnergy == kHomeworldBaseEnergy && home.mIndustryRichness == 1.0
                              && home.mResearchRichness == 1.0,
                              "homeworlds are equally good" + context );
                runner.check( landShare( home, match.mWorld.mPlanetMaps.at( home.mId ) ) >= 0.6, "homeworlds are mostly land" + context );
                runner.check( match.buildingCount( home.mId, BuildingType::CommandCenter ) == 1,
                              "homeworlds have a command centre" + context );
                runner.checkNear( faction.mResources.mCredits, creditAmount( options.mStartingCredits ),
                                  "players start with the chosen credits" + context );
            }
            runner.check( homeworlds.size() == match.mWorld.mFactions.size(), "no two players share a homeworld" + context );
            runner.check( biomes.size() == match.mWorld.mFactions.size(), "every player has a different biome" + context );

            bool overlap = false;
            for( const Planet& first : planets )
            {
                for( const Planet& second : planets )
                {
                    const Vec2 distance = first.mPosition - second.mPosition;
                    overlap             = overlap
                              || ( first.mId < second.mId && std::hypot( distance.mX, distance.mY ) < first.mRadius + second.mRadius );
                }
            }
            runner.check( !overlap, "planets do not overlap" + context );
        }

        void testReproducibility( TestRunner& runner )
        {
            MatchOptions options;
            options.mGalaxySeed = 4711;
            const TestMatch first( options );
            const TestMatch second( options );
            options.mGalaxySeed = 4712;
            const TestMatch other( options );

            const auto isSame = []( const TestMatch& a, const TestMatch& b ) {
                for( const Planet& planet : a.mWorld.mGalaxy.planets() )
                {
                    const Planet* twin = b.mWorld.findPlanet( planet.mId );
                    if( !twin || twin->mPosition.mX != planet.mPosition.mX || twin->mPosition.mY != planet.mPosition.mY
                        || twin->mType != planet.mType || twin->mOwnerFactionId != planet.mOwnerFactionId )
                        return false;
                    const PlanetMap& map     = a.mWorld.mPlanetMaps.at( planet.mId );
                    const PlanetMap& twinMap = b.mWorld.mPlanetMaps.at( planet.mId );
                    for( std::size_t i = 0; i < map.mTiles.size(); ++i )
                    {
                        if( map.mTiles[ i ].mSurfaceTileIndex != twinMap.mTiles[ i ].mSurfaceTileIndex )
                            return false;
                    }
                }
                return true;
            };
            runner.check( isSame( first, second ), "the same seed creates the same galaxy" );
            runner.check( !isSame( first, other ), "another seed creates another galaxy" );
        }

    } // namespace

    void testMatchSetup( TestRunner& runner )
    {
        testReproducibility( runner );
        // Spread over all sizes, biomes, opponents and credits.
        for( std::uint32_t seed = 1; seed <= 48; ++seed )
        {
            MatchOptions options;
            options.mGalaxySeed      = seed * 7919U;
            options.mGalaxySize      = static_cast<GalaxySize>( seed % 3 );
            options.mHomeworldType   = static_cast<PlanetType>( seed % 4 );
            options.mOpponents       = static_cast<int>( seed / 4 % 4 );
            options.mStartingCredits = static_cast<StartingCredits>( seed / 3 % 3 );
            testFairStart( runner, options );
        }
    }

} // namespace gm::test
