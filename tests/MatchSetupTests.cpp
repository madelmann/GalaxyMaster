// library includes
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ui/StartScreen.hpp"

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
            runner.check( match.mWorld.mFactions.size()
                          == static_cast<std::size_t>( options.mOpponents + 1 + neutralPlanetCount( options.mGalaxySize ) ),
                          "every player takes part" + context );

            std::set<std::uint32_t> homeworlds;
            std::set<PlanetType>    biomes;
            for( const auto& [ factionId, faction ] : match.mWorld.mFactions )
            {
                const Planet& home = match.homeworld( factionId );
                homeworlds.insert( home.mId );
                runner.check( home.mOwnerFactionId == factionId, "players own their homeworld" + context );
                runner.check( home.mType == faction.mSpecies.mHomeworldType, "the homeworld has the species' biome" + context );
                if( !faction.mIsNeutral )
                    biomes.insert( home.mType );
                runner.check( faction.mIsNeutral != home.mIsHomeworld, "neutral planets are not turned into homeworlds" + context );
                runner.check( faction.mIsNeutral
                              || ( home.mRadius == kHomeworldRadius && home.mBaseEnergy == kHomeworldBaseEnergy
                                   && home.mIndustryRichness == 1.0 && home.mResearchRichness == 1.0 ),
                              "homeworlds are equally good" + context );
                const std::size_t sites = match.mWorld.mPlanetMaps.at( home.mId ).mSites.size();
                runner.check( faction.mIsNeutral || ( sites >= 2 && sites <= 5 ), "homeworlds have two to five special sites" + context );
                runner.check( landShare( home, match.mWorld.mPlanetMaps.at( home.mId ) ) >= 0.6, "homeworlds are mostly land" + context );
                runner.check( match.buildingCount( home.mId, BuildingType::CommandCenter ) == 1,
                              "homeworlds have a command centre" + context );
                runner.checkNear( faction.mResources.mCredits, creditAmount( options.mStartingCredits ),
                                  "players start with the chosen credits" + context );
            }
            runner.check( homeworlds.size() == match.mWorld.mFactions.size(), "no two players share a homeworld" + context );
            runner.check( biomes.size() == static_cast<std::size_t>( options.mOpponents ) + 1,
                          "every player has a different biome" + context );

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

        void testNeutralPace( TestRunner& runner )
        {
            std::set<double> values;
            bool             inRange = true;
            bool             isSame  = true;
            bool             isOnly  = true;
            for( std::uint32_t seed = 1; seed <= 50; ++seed )
            {
                MatchOptions options;
                options.mGalaxySeed    = seed;
                const MatchSetup setup = createMatchSetup( options );
                const MatchSetup again = createMatchSetup( options );
                for( std::size_t i = 0; i < setup.mFactions.size(); ++i )
                {
                    const MatchFactionSetup& faction = setup.mFactions[ i ];
                    const double             pace    = faction.mDevelopmentSeconds;
                    isSame                           = isSame && pace == again.mFactions[ i ].mDevelopmentSeconds;
                    isOnly                           = isOnly && ( faction.mIsNeutral || pace == 0.0 );
                    if( !faction.mIsNeutral )
                        continue;
                    inRange = inRange && pace >= kFastestDevelopmentSeconds && pace <= kSlowestDevelopmentSeconds;
                    values.insert( pace );
                }
            }
            const double middle = ( kFastestDevelopmentSeconds + kSlowestDevelopmentSeconds ) * 0.5;
            runner.check( inRange && isOnly, "only neutral planets have a pace, within its range" );
            runner.check( isSame, "the seed decides it" );
            runner.check( values.size() > 50 && *values.begin() < middle && *values.rbegin() > middle, "and it differs widely" );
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

        void testProfiles( TestRunner& runner )
        {
            const auto profilesOf = []( const MatchOptions& options ) {
                std::vector<AIProfile> profiles;
                for( const MatchFactionSetup& faction : createMatchSetup( options ).mFactions )
                {
                    if( faction.mControlledByAI && !faction.mIsNeutral )
                        profiles.push_back( faction.mProfile );
                }
                return profiles;
            };
            std::set<AIProfile> first;
            for( std::uint32_t seed = 1; seed <= 12; ++seed )
            {
                MatchOptions options;
                options.mGalaxySeed                   = seed;
                options.mOpponents                    = kMaxOpponents;
                const std::vector<AIProfile> profiles = profilesOf( options );
                runner.check( std::set<AIProfile>( profiles.begin(), profiles.end() ).size()
                              == static_cast<std::size_t>( kOpponentProfileCount ),
                              "three opponents play in three ways" );
                runner.check( profilesOf( options ) == profiles, "the same seed deals the same profiles" );
                first.insert( profiles.front() );
            }
            runner.check( first.size() == static_cast<std::size_t>( kOpponentProfileCount ), "a single opponent can have any profile" );

            // Once around: every profile, then mixed again.
            MatchOptions options;
            options.mOpponents = kMaxOpponents;
            for( int i = 0; i < kOpponentProfileCount; ++i )
            {
                changeOption( options, StartOption::Behaviour, 1 );
                const std::vector<AIProfile> chosen( static_cast<std::size_t>( kMaxOpponents ), static_cast<AIProfile>( i ) );
                runner.check( profilesOf( options ) == chosen, "the chosen behaviour applies to all opponents" );
            }
            changeOption( options, StartOption::Behaviour, 1 );
            runner.check( !options.mOpponentProfile, "the choice returns to mixed" );
            changeOption( options, StartOption::Behaviour, -1 );
            runner.check( options.mOpponentProfile == static_cast<AIProfile>( kOpponentProfileCount - 1 ), "in both directions" );
        }

        void testDifficulty( TestRunner& runner )
        {
            MatchOptions options;
            options.mOpponents = kMaxOpponents;
            runner.check( options.mDifficulty == Difficulty::Normal, "opponents are of normal difficulty by default" );
            const auto applies = []( const MatchOptions& chosen ) {
                const std::vector<MatchFactionSetup> factions = createMatchSetup( chosen ).mFactions;
                return std::all_of( factions.begin(), factions.end(), [ &chosen ]( const MatchFactionSetup& faction ) {
                    return !faction.mControlledByAI || faction.mIsNeutral || faction.mDifficulty == chosen.mDifficulty;
                } );
            };
            std::set<std::string> names;
            for( int i = 0; i < kDifficultyCount; ++i )
            {
                changeOption( options, StartOption::Difficulty, 1 );
                runner.check( applies( options ), "the difficulty applies to all opponents" );
                names.insert( optionValue( options, StartOption::Difficulty ) );
            }
            runner.check( options.mDifficulty == Difficulty::Normal && names.size() == static_cast<std::size_t>( kDifficultyCount ),
                          "the choice goes once around" );
        }

        // Every homeworld rolls its special sites on its own.
        void testIndependentSites( TestRunner& runner )
        {
            int equal     = 0;
            int different = 0;
            for( std::uint32_t seed = 1; seed <= 30; ++seed )
            {
                MatchOptions options;
                options.mGalaxySeed = seed;
                options.mGalaxySize = GalaxySize::Small;
                TestMatch  match( options );
                const auto sites = [ &match ]( std::uint32_t factionId ) {
                    return match.mWorld.mPlanetMaps.at( match.homeworld( factionId ).mId ).mSites.size();
                };
                ++( sites( kPlayer ) == sites( kOpponent ) ? equal : different );
            }
            runner.check( equal > 0 && different > equal, "homeworlds do not depend on each other for their special sites" );
        }

        void testLayout( TestRunner& runner )
        {
            constexpr int kSmallestWidth  = 800;
            constexpr int kSmallestHeight = 600;
            StartScreen   screen;
            screen.layout( kSmallestWidth, kSmallestHeight, true );
            const UiRect& window = screen.windowRect();
            runner.check( window.mY >= 0.0F && window.mY + window.mHeight <= kSmallestHeight,
                          "the start screen fits into the smallest window" );
            constexpr float kGlyphWidth = 8.0F;
            for( std::size_t type = 0; type < kPlanetBiomeCount; ++type )
            {
                MatchOptions options;
                options.mHomeworldType = static_cast<PlanetType>( type );
                for( const StartOptionRow& row : screen.rows() )
                {
                    const std::string text = optionDescription( options, row.mOption );
                    runner.check( !text.empty() && static_cast<float>( text.size() ) * kGlyphWidth < window.mWidth,
                                  "descriptions fit into the window" );
                }
            }
            const UiRect& last = screen.rows().back().mRect;
            for( const StartButton& button : screen.buttons() )
            {
                if( button.mAction == StartAction::NewMatch )
                    runner.check( last.mY + last.mHeight < button.mRect.mY, "the settings do not cover the buttons" );
            }
        }

    } // namespace

    void testMatchSetup( TestRunner& runner )
    {
        testDifficulty( runner );
        testIndependentSites( runner );
        testLayout( runner );
        testProfiles( runner );
        testNeutralPace( runner );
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
