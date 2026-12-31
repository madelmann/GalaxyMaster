// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "ai/NeutralAI.hpp"
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        double distanceTo( const Ship& ship, const Vec2& position )
        {
            return std::hypot( ship.mPosition.mX - position.mX, ship.mPosition.mY - position.mY );
        }

        // An opponent with this profile and a fleet, in a galaxy that it knows. A settler
        // starts without any contact, the others at war.
        struct Rival
        {
            TestMatch mMatch;
            NeutralAI mAI;

            explicit Rival( AIProfile profile )
            {
                const double aggression = profile == AIProfile::Conqueror ? 1.0 : 0.0;
                mAI.configure( kOpponent, mMatch.faction( kOpponent ).mHomeworldId, profile, aggression );
                if( profile == AIProfile::Settler )
                    mMatch.mWorld.mRelations.clear();
                mMatch.revealGalaxy();
            }

            void addFleet( const Vec2& position )
            {
                for( int i = 0; i < 4; ++i )
                    mMatch.addShip( kOpponent, ShipType::Fighter, position + Vec2{ 0.0, 20.0 * i } );
            }
            std::size_t count( ShipType type ) const
            {
                return static_cast<std::size_t>(
                std::count_if( mMatch.mWorld.mShips.begin(), mMatch.mWorld.mShips.end(), [ type ]( const auto& entry ) {
                    return entry.second.mFactionId == kOpponent && entry.second.mType == type;
                } ) );
            }
            bool isAttacking() const
            {
                return std::any_of( mMatch.mWorld.mShips.begin(), mMatch.mWorld.mShips.end(), []( const auto& entry ) {
                    const Ship& ship = entry.second;
                    return ship.mFactionId == kOpponent && ( ship.mAttackedPlanetId != 0 || ship.mTargetShipId != 0 );
                } );
            }
            void think( double seconds = 2.0 )
            {
                for( const GameCommand& command : mAI.update( mMatch.mWorld, mMatch.mRules, seconds ) )
                    mMatch.mRules.execute( mMatch.mWorld, command );
            }
        };

        void testConqueror( TestRunner& runner )
        {
            Rival rival( AIProfile::Conqueror );
            rival.addFleet( { 150.0, 150.0 } );
            rival.think();
            runner.check( rival.isAttacking(), "a conqueror attacks without a reason" );

            // The same empire and income, with and without the will to fight.
            const auto fleetOf = []( AIProfile profile ) {
                Rival rich( profile );
                rich.mMatch.faction( kOpponent ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight,
                                                                   Technology::Warships };
                const std::uint32_t home                       = rich.mMatch.homeworld( kOpponent ).mId;
                rich.mMatch.addBuilding( home, BuildingType::Starport );
                for( int i = 0; i < 20; ++i )
                    rich.mMatch.addBuilding( home, i % 4 == 0 ? BuildingType::Windtrap : BuildingType::TradingPost );
                rich.mMatch.faction( kOpponent ).mResources.mCredits = 100000.0;
                for( const Planet& planet : rich.mMatch.mWorld.mGalaxy.planets() )
                {
                    if( planet.mOwnerFactionId == 0 )
                        rich.mMatch.mWorld.findPlanet( planet.mId )->mOwnerFactionId = kPlayer;
                }
                // Completes every order at once, but leaves the ships at home.
                rich.mMatch.faction( kOpponent ).mShortcuts = { true, true, true, true };
                for( int i = 0; i < 100; ++i )
                {
                    rich.think();
                    rich.mMatch.mRules.updateConstruction( rich.mMatch.mWorld, 0.25 );
                }
                return rich.count( ShipType::Fighter );
            };
            const std::size_t guards = fleetOf( AIProfile::Settler );
            runner.check( guards > 0 && fleetOf( AIProfile::Conqueror ) > 2 * guards, "a conqueror's fleet grows with its income" );
        }

        // A rich conqueror with both Starports, every technology and no room to expand, so
        // that the whole income goes into the fleet.
        struct Shipyard : Rival
        {
            bool mAccepted{ true };

            explicit Shipyard( Difficulty difficulty = Difficulty::Normal )
            : Rival( AIProfile::Conqueror )
            {
                mAI.mDifficulty                           = difficulty;
                const std::uint32_t home                  = mMatch.homeworld( kOpponent ).mId;
                mMatch.faction( kOpponent ).mTechnologies = { Technology::Mining,   Technology::Rocketry,      Technology::Spaceflight,
                                                              Technology::Warships, Technology::HeavyIndustry, Technology::HeavyWeapons };
                mMatch.faction( kOpponent ).mResources.mCredits = 100000.0;
                mMatch.faction( kOpponent ).mShortcuts          = { true, true, true, true };
                for( const BuildingType type : { BuildingType::Starport, BuildingType::LargeStarport } )
                    mMatch.addBuilding( home, type );
                for( int i = 0; i < 60; ++i )
                    mMatch.addBuilding( home, i % 4 == 0 ? BuildingType::Windtrap : BuildingType::TradingPost );
                for( const Planet& planet : mMatch.mWorld.mGalaxy.planets() )
                {
                    if( planet.mOwnerFactionId == 0 )
                        mMatch.mWorld.findPlanet( planet.mId )->mOwnerFactionId = kPlayer;
                }
            }

            // Ships of the player at this distance from the homeworld.
            void addRivals( ShipType type, double distance )
            {
                for( int i = 0; i < 5; ++i )
                    mMatch.addShip( kPlayer, type, mMatch.homeworld( kOpponent ).mPosition + Vec2{ 0.0, distance } );
            }
            // Orders and completes ships, without any fights.
            void build()
            {
                for( int i = 0; i < 40; ++i )
                {
                    for( const GameCommand& command : mAI.update( mMatch.mWorld, mMatch.mRules, 2.0 ) )
                        mAccepted = mMatch.mRules.execute( mMatch.mWorld, command ) && mAccepted;
                    mMatch.mRules.updateConstruction( mMatch.mWorld, 0.25 );
                }
            }
            std::array<std::size_t, 4> fleet() const
            {
                return { count( ShipType::Fighter ), count( ShipType::Bomber ), count( ShipType::Destroyer ),
                         count( ShipType::Battleship ) };
            }
        };

        void testBattleships( TestRunner& runner )
        {
            Shipyard rival;
            rival.build();
            const std::array<std::size_t, 4> fleet = rival.fleet();
            runner.check( std::find( fleet.begin(), fleet.end(), 0U ) == fleet.end(), "an AI with a Large Starport builds a mixed fleet" );
            runner.check( rival.mAccepted, "and only orders what its Starports can build" );
        }

        void testReaction( TestRunner& runner )
        {
            constexpr double kUnseen      = 400.0;
            const auto       fleetAgainst = []( ShipType type, double distance ) {
                Shipyard rival;
                rival.addRivals( type, distance );
                rival.build();
                return rival.fleet();
            };
            Shipyard calm;
            calm.build();
            const std::array<std::size_t, 4> usual = calm.fleet();
            // In the order of the fleet, with the type that beats it.
            const std::array<std::pair<ShipType, std::size_t>, 4> counters{
                { { ShipType::Fighter, 2 }, { ShipType::Bomber, 0 }, { ShipType::Destroyer, 3 }, { ShipType::Battleship, 1 } }
            };
            for( const auto& [ type, counter ] : counters )
            {
                runner.check( shipDefinition( counters[ counter ].first )->mStrongAgainst == type, "the counter beats it" );
                const std::array<std::size_t, 4> fleet = fleetAgainst( type, 20.0 );
                runner.check( fleet[ counter ] > usual[ counter ], "the AI builds more of what beats the ships it sees" );
                double total = 0.0;
                for( std::size_t i = 0; i < fleet.size(); ++i )
                    total += static_cast<double>( fleet[ i ] ) * shipDefinition( counters[ i ].first )->mUpkeep;
                runner.check( static_cast<double>( fleet[ counter ] ) * shipDefinition( counters[ counter ].first )->mUpkeep <= 0.8 * total,
                              "but its fleet stays mixed" );
                runner.check( fleetAgainst( type, kUnseen ) == usual, "it does not react to ships it has not seen" );
            }

            const auto fightersWithoutLargeStarport = []( bool seesFighters ) {
                Shipyard rival;
                if( seesFighters )
                    rival.addRivals( ShipType::Fighter, 20.0 );
                for( int i = 0; i < 40; ++i )
                {
                    // It would build a new one.
                    std::erase_if( rival.mMatch.mWorld.mBuildings.at( rival.mAI.mHomeworldId ),
                                   []( const BuildingInstance& building ) { return building.mType == BuildingType::LargeStarport; } );
                    for( const GameCommand& command : rival.mAI.update( rival.mMatch.mWorld, rival.mMatch.mRules, 2.0 ) )
                        rival.mMatch.mRules.execute( rival.mMatch.mWorld, command );
                    rival.mMatch.mRules.updateConstruction( rival.mMatch.mWorld, 0.25 );
                }
                return rival.count( ShipType::Fighter );
            };
            runner.check( fightersWithoutLargeStarport( true ) == fightersWithoutLargeStarport( false ),
                          "fighters do not make way for ships that it cannot build" );

            Shipyard rival;
            rival.addRivals( ShipType::Bomber, 20.0 );
            rival.think();
            runner.check( rival.mAI.mSightings.size() == 5, "the AI remembers the warships it has seen" );
            for( auto& [ shipId, ship ] : rival.mMatch.mWorld.mShips )
                ship.mPosition.mY += ship.mFactionId == kPlayer ? kUnseen : 0.0;
            for( double seconds = 0.0; seconds < 60.0; seconds += 2.0 )
                rival.think();
            runner.check( rival.mAI.mSightings.size() == 5, "for a while after they are gone" );
            for( double seconds = 0.0; seconds < 300.0; seconds += 2.0 )
                rival.think();
            runner.check( rival.mAI.mSightings.empty(), "and then forgets them" );

            Shipyard friendly;
            friendly.mAI.mAggression = 0.0;
            friendly.mMatch.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            friendly.addRivals( ShipType::Bomber, 20.0 );
            friendly.think();
            runner.check( friendly.mAI.mSightings.empty(), "it does not arm against friends" );
        }

        // A conqueror (faction 2) among three others, without contact to any of them.
        struct Crowd
        {
            static constexpr std::uint32_t kThird  = 3;
            static constexpr std::uint32_t kFourth = 4;

            TestMatch mMatch{ MatchOptions{ .mOpponents = 3 } };
            NeutralAI mAI;

            Crowd()
            {
                mAI.configure( kOpponent, mMatch.faction( kOpponent ).mHomeworldId, AIProfile::Conqueror, 1.0 );
                mMatch.mWorld.mRelations.clear();
                mMatch.revealGalaxy();
            }

            void meet( std::uint32_t otherId )
            {
                mMatch.mWorld.mRelations.push_back( { .mFactionIds = { std::min( kOpponent, otherId ), std::max( kOpponent, otherId ) } } );
            }
            // All relations stay as they are for a long time.
            void wait()
            {
                for( Relation& relation : mMatch.mWorld.mRelations )
                    relation.mSeconds = 10000.0;
            }
            diplomacy::Standing standing( std::uint32_t otherId ) const
            {
                return diplomacy::standing( mMatch.mWorld, kOpponent, otherId );
            }
            void think()
            {
                for( const GameCommand& command : mAI.update( mMatch.mWorld, mMatch.mRules, 2.0 ) )
                    mMatch.mRules.execute( mMatch.mWorld, command );
            }
        };

        void testSeveralWars( TestRunner& runner )
        {
            using diplomacy::Standing;

            Crowd one;
            one.meet( kPlayer );
            one.meet( Crowd::kThird );
            one.think();
            runner.check( one.standing( kPlayer ) == Standing::War, "a conqueror starts a war" );
            runner.check( diplomacy::attitude( one.mMatch.mWorld, kOpponent, Crowd::kThird ) == Attitude::Neutral,
                          "but only one at a time" );
            diplomacy::setAttitude( one.mMatch.mWorld, Crowd::kThird, kOpponent, Attitude::Neutral );
            one.wait();
            one.think();
            runner.check( one.standing( Crowd::kThird ) == Standing::Neutral, "it keeps a peace as long as it has an enemy" );
            runner.check( !diplomacy::findRelation( one.mMatch.mWorld, kOpponent, kPlayer )->mPeaceOffer,
                          "it does not ask its only enemy for peace" );
            one.mMatch.mWorld.mRelations.erase( one.mMatch.mWorld.mRelations.begin() );
            one.think();
            runner.check( one.standing( Crowd::kThird ) == Standing::WarDeclared, "and breaks it afterwards" );

            // Attacked by everyone.
            Crowd                         many;
            WorldState&                   world = many.mMatch.mWorld;
            const std::array<unsigned, 3> others{ kPlayer, Crowd::kThird, Crowd::kFourth };
            const auto                    price = [ & ]() {
                diplomacy::offerPeace( world, kPlayer, kOpponent, -100000.0 );
                many.think();
                const std::optional<PeaceRefusal>& refusal = diplomacy::findRelation( world, kOpponent, kPlayer )->mPeaceRefusal;
                return refusal ? refusal->mPrice.value_or( 0.0 ) : 0.0;
            };
            many.mMatch.faction( kOpponent ).mResources.mCredits = 5000.0;
            double before                                        = 0.0;
            for( const std::uint32_t otherId : others )
            {
                diplomacy::startWar( world, kOpponent, otherId );
                const double now = price();
                runner.check( otherId == kPlayer || now < before, "with every enemy it wants less for peace" );
                before = now;
            }
            const std::uint32_t neutralId = std::find_if( world.mFactions.begin(), world.mFactions.end(),
                                                          []( const auto& entry ) { return entry.second.mIsNeutral; } )
                                            ->first;
            diplomacy::startWar( world, kOpponent, neutralId );
            runner.check( price() == before, "neutral planets do not count" );

            const auto offers = [ & ]() {
                std::vector<double> credits;
                for( const std::uint32_t otherId : others )
                {
                    const std::optional<PeaceOffer>& offer = diplomacy::findRelation( world, kOpponent, otherId )->mPeaceOffer;
                    if( offer && offer->mFactionId == kOpponent )
                        credits.push_back( offer->mCredits );
                }
                return credits;
            };
            many.wait();
            many.think();
            runner.check( offers() == std::vector<double>{ 0.0, 0.0 }, "it offers peace to all but its main enemy" );
            for( const std::uint32_t otherId : others )
                diplomacy::answerPeace( world, otherId, kOpponent, false, 300.0 );
            many.wait();
            many.mMatch.faction( kOpponent ).mResources.mCredits = 5000.0;
            many.think();
            runner.check( offers().size() == 2 && offers()[ 0 ] == 300.0, "and pays what they ask for" );
            for( const std::uint32_t otherId : others )
                diplomacy::answerPeace( world, otherId, kOpponent, false, 300.0 );
            many.wait();
            many.mMatch.faction( kOpponent ).mResources.mCredits = 350.0;
            many.think();
            runner.check( offers() == std::vector<double>{ 0.0, 0.0 }, "if it can spare the credits" );
        }

        void testThreats( TestRunner& runner )
        {
            const auto fleetOf = []( int enemies ) {
                Crowd crowd;
                for( const std::uint32_t otherId : { kPlayer, Crowd::kThird } )
                {
                    if( enemies-- > 0 )
                        diplomacy::startWar( crowd.mMatch.mWorld, kOpponent, otherId );
                }
                const Planet& home = crowd.mMatch.homeworld( kOpponent );
                for( int i = 0; i < 6; ++i )
                    crowd.mMatch.addShip( kOpponent, ShipType::Fighter, home.mPosition + Vec2{ home.mRadius + 10.0, 10.0 * i } );
                crowd.think();
                return std::count_if( crowd.mMatch.mWorld.mShips.begin(), crowd.mMatch.mWorld.mShips.end(),
                                      []( const auto& entry ) { return entry.second.mAttackedPlanetId != 0; } );
            };
            runner.check( fleetOf( 1 ) == 6, "against one enemy the whole fleet raids" );
            runner.check( fleetOf( 2 ) == 4, "against several a third of it stays at home" );

            Crowd crowd;
            diplomacy::startWar( crowd.mMatch.mWorld, kOpponent, kPlayer );
            const Planet&       home   = crowd.mMatch.homeworld( kOpponent );
            const Vec2          far    = home.mPosition * 0.3;
            const std::uint32_t hunter = crowd.mMatch.addShip( kOpponent, ShipType::Fighter, far );
            const std::uint32_t prey   = crowd.mMatch.addShip( kPlayer, ShipType::Bomber, far + Vec2{ 15.0, 0.0 } );
            const auto          target = [ & ]() { return crowd.mMatch.mWorld.findShip( hunter )->mTargetShipId; };
            crowd.think();
            runner.check( target() == prey, "a fighter goes for a ship in sight" );
            const std::uint32_t scout = crowd.mMatch.addShip( kPlayer, ShipType::Scout, home.mPosition + Vec2{ home.mRadius + 20.0, 0.0 } );
            crowd.think();
            runner.check( target() == prey, "a scout near its planets is no reason to turn round" );
            crowd.mMatch.mWorld.mShips.erase( scout );
            const std::uint32_t threat = crowd.mMatch.addShip( kPlayer, ShipType::Destroyer,
                                                               home.mPosition + Vec2{ home.mRadius + 20.0, 0.0 } );
            crowd.think();
            runner.check( target() == threat, "but a warship there comes first" );
            crowd.think();
            runner.check( target() == threat, "until it is gone" );
        }

        void testDifficulty( TestRunner& runner )
        {
            using diplomacy::Standing;

            // When it starts wars.
            const auto startsWar = []( Difficulty difficulty, double seconds, bool isAttacked ) {
                Crowd crowd;
                crowd.mAI.mDifficulty               = difficulty;
                crowd.mMatch.mWorld.mElapsedSeconds = seconds;
                crowd.meet( kPlayer );
                if( isAttacked )
                    diplomacy::startWar( crowd.mMatch.mWorld, kPlayer, kOpponent );
                for( int i = 0; i < 4; ++i )
                    crowd.mMatch.addShip( kOpponent, ShipType::Fighter, crowd.mMatch.homeworld( kOpponent ).mPosition );
                crowd.think();
                crowd.think();
                return isAttacked ? crowd.mMatch.mWorld.mShips.begin()->second.mAttackedPlanetId != 0
                                  : crowd.standing( kPlayer ) == Standing::War;
            };
            runner.check( startsWar( Difficulty::Normal, 0.0, false ) && startsWar( Difficulty::Hard, 0.0, false ),
                          "a conqueror starts a war at once" );
            runner.check( !startsWar( Difficulty::Easy, 600.0, false ), "an easy one waits" );
            runner.check( startsWar( Difficulty::Easy, 7200.0, false ), "but not for ever" );
            runner.check( startsWar( Difficulty::Easy, 600.0, true ), "and fights back when attacked" );

            // How large its fleet is and how it reacts.
            const auto fleetOf = []( Difficulty difficulty, bool seesBombers ) {
                Shipyard rival( difficulty );
                if( seesBombers )
                    rival.addRivals( ShipType::Bomber, 20.0 );
                rival.build();
                return rival.fleet();
            };
            const auto upkeep = []( const std::array<std::size_t, 4>& fleet ) {
                double total = 0.0;
                for( std::size_t i = 0; i < fleet.size(); ++i )
                    total += static_cast<double>( fleet[ i ] )
                             * shipDefinition(
                               std::array{ ShipType::Fighter, ShipType::Bomber, ShipType::Destroyer, ShipType::Battleship }[ i ] )
                               ->mUpkeep;
                return total;
            };
            const auto easy   = fleetOf( Difficulty::Easy, false );
            const auto normal = fleetOf( Difficulty::Normal, false );
            const auto hard   = fleetOf( Difficulty::Hard, false );
            runner.check( upkeep( easy ) < upkeep( normal ) && upkeep( normal ) < upkeep( hard ), "fleets grow with the difficulty" );
            const auto fighterShare = [ & ]( const std::array<std::size_t, 4>& fleet ) {
                return static_cast<double>( fleet[ 0 ] ) / upkeep( fleet );
            };
            const double calm = fighterShare( fleetOf( Difficulty::Normal, true ) );
            runner.check( fleetOf( Difficulty::Easy, true ) == easy, "an easy opponent does not react to its rivals" );
            runner.check( fighterShare( fleetOf( Difficulty::Hard, true ) ) > calm && calm > fighterShare( normal ),
                          "a hard one reacts most" );

            // How fast it expands.
            const auto expands = []( Difficulty difficulty, double seconds ) {
                Rival rival( AIProfile::Settler );
                rival.mAI.mDifficulty                           = difficulty;
                rival.mMatch.mWorld.mElapsedSeconds             = seconds;
                rival.mMatch.faction( kOpponent ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
                rival.mMatch.faction( kOpponent ).mResources.mCredits = 10000.0;
                rival.mMatch.addBuilding( rival.mAI.mHomeworldId, BuildingType::Starport );
                rival.mMatch.addShip( kOpponent, ShipType::Scout, rival.mMatch.homeworld( kOpponent ).mPosition );
                rival.think();
                return std::any_of( rival.mMatch.mWorld.mShipQueues.begin(), rival.mMatch.mWorld.mShipQueues.end(),
                                    []( const auto& entry ) { return entry.second.front().mType == ShipType::ColonyShip; } );
            };
            runner.check( expands( Difficulty::Normal, 60.0 ) && expands( Difficulty::Hard, 60.0 ),
                          "opponents expand as soon as they can" );
            runner.check( !expands( Difficulty::Easy, 60.0 ) && expands( Difficulty::Easy, 3600.0 ), "easy ones take their time" );
        }

        void testDefender( TestRunner& runner )
        {
            Rival         rival( AIProfile::Defender );
            TestMatch&    match = rival.mMatch;
            const Planet& home  = match.homeworld( kOpponent );
            rival.addFleet( home.mPosition );
            const std::uint32_t distant = match.addShip( kPlayer, ShipType::Scout, {} );
            match.addShip( kOpponent, ShipType::Scout, { 0.0, 10.0 } );
            rival.think();
            runner.check( WorldRules::isInSight( match.mWorld, kOpponent, {} ) && !rival.isAttacking(),
                          "a defender neither raids nor hunts far from its planets" );
            match.mWorld.findShip( distant )->mPosition = home.mPosition + Vec2{ home.mRadius + 30.0, 0.0 };
            rival.think();
            runner.check( rival.isAttacking(), "but attacks what comes close to them" );
            match.mWorld.findShip( distant )->mPosition = {};
            rival.think();
            runner.check( !rival.isAttacking(), "and does not follow it far" );

            // Free planets are known, but the homeworld is not safe yet.
            match.mWorld.mShips.clear();
            match.faction( kOpponent ).mTechnologies       = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight };
            match.faction( kOpponent ).mShortcuts          = { true, true, true, true };
            match.faction( kOpponent ).mResources.mCredits = 10000.0;
            match.addBuilding( home.mId, BuildingType::Starport );
            const auto expands = [ & ]() {
                rival.think();
                const bool ordered = std::any_of( match.mWorld.mShipQueues.begin(), match.mWorld.mShipQueues.end(),
                                                  []( const auto& entry ) { return entry.second.front().mType == ShipType::ColonyShip; } );
                match.mWorld.mShipQueues.clear();
                return ordered;
            };
            match.addShip( kOpponent, ShipType::Scout, home.mPosition );
            runner.check( !expands(), "a defender does not expand before its planets are fortified" );
            for( int i = 0; i < 10; ++i )
                match.addBuilding( home.mId, BuildingType::RocketTower );
            runner.check( expands(), "a fortified defender does" );
        }

        void testLargeBuildings( TestRunner& runner )
        {
            const std::array<BuildingType, 3> large{ BuildingType::ResearchCentre, BuildingType::FusionReactor, BuildingType::Refinery };
            // How many of them a homeworld gets with this many credits.
            const auto built = [ & ]( double credits, bool researched ) {
                Rival rival( AIProfile::Settler );
                rival.mMatch.faction( kOpponent ).mTechnologies = { Technology::Mining, Technology::Rocketry, Technology::Spaceflight,
                                                                    Technology::AdvancedScience, Technology::HeavyIndustry };
                if( researched )
                {
                    rival.mMatch.faction( kOpponent ).mTechnologies.clear();
                    for( const TechnologyDefinition& technology : technologyDefinitions() )
                        rival.mMatch.faction( kOpponent ).mTechnologies.push_back( technology.mTechnology );
                }
                rival.mMatch.faction( kOpponent ).mResources.mCredits = credits;
                const std::uint32_t home                              = rival.mMatch.homeworld( kOpponent ).mId;
                for( int i = 0; i < 9; ++i )
                    rival.mMatch.addBuilding( home, i % 5 == 0 ? BuildingType::Windtrap : BuildingType::TradingPost );
                bool powered = true;
                for( int i = 0; i < 600; ++i )
                {
                    rival.think();
                    rival.mMatch.mRules.updateConstruction( rival.mMatch.mWorld, 2.0 );
                    powered = powered
                              && economy::colonyOutput( rival.mMatch.mWorld, rival.mMatch.homeworld( kOpponent ) ).mEfficiency == 1.0;
                }
                std::array<std::size_t, 3> counts{};
                for( std::size_t i = 0; i < large.size(); ++i )
                    counts[ i ] = rival.mMatch.buildingCount( home, large[ i ] );
                return std::pair{ counts, powered };
            };
            using Counts                 = std::array<std::size_t, 3>;
            const auto [ rich, powered ] = built( 100000.0, false );
            runner.check( rich[ 0 ] == 1, "the AI builds a Research Centre while there is something to research" );
            runner.check( powered, "large buildings do not cause a shortage of energy" );
            runner.check( built( 100000.0, true ).first[ 0 ] == 0 && built( 100000.0, true ).first[ 1 ] == 1,
                          "without research left it only builds what is of use" );
            runner.check( built( 500.0, true ).first == Counts{}, "without the credits the AI leaves large buildings out" );
        }

        void testNeutralDevelopment( TestRunner& runner )
        {
            constexpr double kInterval = 300.0;
            constexpr double kMinutes  = 60.0;
            const auto       built     = [ & ]( double developmentSeconds, double minutes, bool isRaided = false ) {
                TestMatch           match;
                const std::uint32_t factionId = match.neutralFaction();
                const std::uint32_t home      = match.homeworld( factionId ).mId;
                NeutralAI           ai;
                ai.configure( factionId, home, AIProfile::Neutral, 0.0, developmentSeconds );
                const auto run = [ & ]( double seconds ) {
                    for( double time = 0.0; time < seconds; time += 1.0 )
                    {
                        for( const GameCommand& command : ai.update( match.mWorld, match.mRules, 1.0 ) )
                            match.mRules.execute( match.mWorld, command );
                        match.advance( 1.0, 0.5 );
                    }
                };
                run( minutes * kMinutes );
                std::vector<BuildingInstance>& buildings = match.mWorld.mBuildings.at( home );
                if( isRaided )
                {
                    std::erase_if( buildings,
                                             []( const BuildingInstance& building ) { return building.mType == BuildingType::TradingPost; } );
                    run( 5.0 * kMinutes );
                }
                runner.check( economy::empireOutput( match.mWorld, factionId ).mCredits >= 0.0, "a neutral planet can pay what it builds" );
                // Windtraps only follow the others.
                return std::count_if( buildings.begin(), buildings.end(),
                                                []( const BuildingInstance& building ) { return building.mType != BuildingType::Windtrap; } );
            };
            const auto finished = built( 0.0, 60.0 );
            const auto slow     = built( kInterval, 60.0 );
            runner.check( slow >= finished + 8 && slow <= finished + 9, "a neutral planet adds one building per interval" );
            runner.check( built( kInterval, 30.0 ) < slow, "over the whole match" );
            const auto slower = built( kInterval * 4.0, 60.0 );
            runner.check( slower > finished && slower < slow, "a slower one adds fewer" );
            runner.check( built( kInterval * 4.0, 60.0, true ) >= slower, "destroyed buildings are replaced at once" );
        }

        void testNeutral( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t factionId = match.neutralFaction();
            const Planet&       home      = match.homeworld( factionId );
            NeutralAI           ai;
            ai.configure( factionId, home.mId, AIProfile::Neutral );
            match.revealGalaxy();
            bool allAccepted = true;
            for( int step = 0; step < 4 * 60 * 30; ++step )
            {
                for( const GameCommand& command : ai.update( match.mWorld, match.mRules, 0.25 ) )
                    allAccepted = match.mRules.execute( match.mWorld, command ) && allAccepted;
                match.advance( 0.25 );
            }
            const std::vector<Planet>& planets = match.mWorld.mGalaxy.planets();
            runner.check( std::count_if( planets.begin(), planets.end(),
                                         [ factionId ]( const Planet& planet ) { return planet.mOwnerFactionId == factionId; } )
                          == 1,
                          "neutral planets do not expand" );
            runner.check( match.mWorld.mShips.empty() && match.buildingCount( home.mId, BuildingType::Starport ) == 0,
                          "nor do they build ships" );
            runner.check( match.buildingCount( home.mId, BuildingType::TradingPost ) == 2
                          && match.buildingCount( home.mId, BuildingType::RocketTower ) == 1,
                          "but they develop, with a modest defence" );
            runner.check( allAccepted && !match.faction( factionId ).mResources.isExhausted(), "within the rules and their means" );

            // The nearest planet known to the conqueror is a neutral one.
            Rival rival( AIProfile::Conqueror );
            for( const Planet& planet : rival.mMatch.mWorld.mGalaxy.planets() )
            {
                const Faction* owner = rival.mMatch.mWorld.findFaction( planet.mOwnerFactionId );
                if( owner && !owner->mIsNeutral && owner->mId != kOpponent )
                    std::erase( rival.mMatch.faction( kOpponent ).mDiscoveredPlanetIds, planet.mId );
            }
            rival.addFleet( { 150.0, 150.0 } );
            rival.think();
            runner.check( !rival.isAttacking(), "opponents leave neutral planets alone" );
        }

        void testSettler( TestRunner& runner )
        {
            Rival      rival( AIProfile::Settler );
            TestMatch& match = rival.mMatch;
            // Within sight, but out of weapon range.
            const Vec2 meeting{ 150.0, 150.0 };
            rival.addFleet( meeting );
            const std::uint32_t visitor = match.addShip( kPlayer, ShipType::Fighter, meeting + Vec2{ 30.0, 0.0 } );
            rival.think();
            runner.check( !rival.isAttacking(), "a settler leaves others in peace" );

            // Even close by, nobody fires without an order.
            match.mWorld.findShip( visitor )->mPosition = meeting + Vec2{ 5.0, 0.0 };
            match.mRules.updateCombat( match.mWorld, 0.25 );
            rival.think();
            runner.check( !rival.isAttacking() && !diplomacy::isAtWar( match.mWorld, kPlayer, kOpponent ),
                          "a chance encounter starts no war" );

            std::uint32_t victim = 0;
            for( const auto& [ shipId, ship ] : match.mWorld.mShips )
            {
                if( ship.mFactionId == kOpponent && distanceTo( ship, meeting ) < 1.0 )
                    victim = shipId;
            }
            match.mRules.execute( match.mWorld, AttackShip{ kPlayer, { visitor }, victim } );
            match.mWorld.findShip( visitor )->mReloadSeconds = 0.0;
            match.mWorld.findShip( visitor )->mHitPoints     = 1000.0;
            match.mRules.updateCombat( match.mWorld, 0.25 );
            rival.think();
            runner.check( diplomacy::isAtWar( match.mWorld, kPlayer, kOpponent ), "an attack starts a war" );
            runner.check( rival.isAttacking(), "and fights back" );
            match.mWorld.mShips.erase( visitor );
            rival.think();
            runner.check( std::any_of( match.mWorld.mShips.begin(), match.mWorld.mShips.end(),
                                       []( const auto& entry ) { return entry.second.mAttackedPlanetId != 0; } ),
                          "even against the attacker's planets" );

            Rival               other( AIProfile::Settler );
            TestMatch&          siege  = other.mMatch;
            const Planet&       home   = siege.homeworld( kOpponent );
            const std::uint32_t raider = siege.addShip( kPlayer, ShipType::Fighter, siege.settlementPosition( home.mId ) );
            siege.mRules.execute( siege.mWorld, AttackPlanet{ kPlayer, { raider }, home.mId } );
            siege.mRules.updateCombat( siege.mWorld, 0.25 );
            runner.check( diplomacy::isAtWar( siege.mWorld, kPlayer, kOpponent ), "an attack on a planet does so as well" );
        }

    } // namespace

    void testAI( TestRunner& runner )
    {
        testConqueror( runner );
        testBattleships( runner );
        testSeveralWars( runner );
        testThreats( runner );
        testDifficulty( runner );
        testDefender( runner );
        testLargeBuildings( runner );
        testNeutral( runner );
        testNeutralDevelopment( runner );
        testReaction( runner );
        testSettler( runner );

        TestMatch match;
        NeutralAI ai;
        // It develops in peace first; the war begins further below.
        ai.configure( kOpponent, match.faction( kOpponent ).mHomeworldId, AIProfile::Conqueror, 0.0 );
        match.mWorld.mRelations.clear();

        constexpr double kStepSeconds = 0.25;
        constexpr double kLimit       = 20.0 * 60.0;
        double           seconds      = 0.0;
        bool             allAccepted  = true;
        const auto       play         = [ & ]() {
            for( const GameCommand& command : ai.update( match.mWorld, match.mRules, kStepSeconds ) )
            {
                allAccepted = match.mRules.execute( match.mWorld, command ) && allAccepted;
            }
            match.advance( kStepSeconds, kStepSeconds );
            seconds += kStepSeconds;
        };
        const auto playFor = [ & ]( double duration ) {
            const double end = seconds + duration;
            while( seconds < end )
                play();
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
        const auto warships = [ & ]() {
            return std::count_if( match.mWorld.mShips.begin(), match.mWorld.mShips.end(), []( const auto& entry ) {
                return entry.second.mFactionId == kOpponent && entry.second.mType == ShipType::Fighter;
            } );
        };
        const double expansionStart = seconds;
        while( seconds < expansionStart + 10.0 * 60.0 && colonies() < 3 )
            play();
        runner.check( match.faction( kOpponent ).mDiscoveredPlanetIds.size() > 3, "the AI explores with its ships" );
        runner.check( colonies() >= 3, "the AI founds colonies within 10 minutes of its starport" );
        while( seconds < expansionStart + 20.0 * 60.0 && warships() == 0 )
            play();
        runner.check( warships() > 0, "the AI builds warships" );

        // Every colony is developed and defended. One of them has hardly any energy.
        std::vector<std::uint32_t> colonyIds;
        for( const Planet& planet : match.mWorld.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == kOpponent && planet.mId != ai.mHomeworldId )
                colonyIds.push_back( planet.mId );
        }
        if( colonyIds.empty() )
            return;
        const std::uint32_t colonyId                     = colonyIds.front();
        match.mWorld.findPlanet( colonyId )->mBaseEnergy = 1;
        playFor( 5.0 * 60.0 );
        bool developed = true;
        bool powered   = true;
        for( const std::uint32_t id : colonyIds )
        {
            developed = developed && match.buildingCount( id, BuildingType::RocketTower ) > 0
                        && match.buildingCount( id, BuildingType::TradingPost ) > 0;
            powered = powered && economy::colonyOutput( match.mWorld, *match.mWorld.findPlanet( id ) ).mEfficiency == 1.0;
        }
        runner.check( developed, "the AI builds on its colonies and defends them" );
        runner.check( powered, "its colonies do not run short of energy" );
        runner.check( !match.faction( kOpponent ).mResources.isExhausted(), "its colonies do not ruin it" );
        const economy::ColonyOutput colony = economy::colonyOutput( match.mWorld, *match.mWorld.findPlanet( colonyId ) );
        runner.check( match.buildingCount( ai.mHomeworldId, BuildingType::DrillingTower ) == 1
                      && match.buildingCount( ai.mHomeworldId, BuildingType::Starport ) == 1
                      && colony.mEnergySupply - colony.mEnergyDemand < buildingDefinition( BuildingType::Windtrap )->mEnergySupply
                                                                       + buildingDefinition( BuildingType::Refinery )->mEnergyDemand,
                      "the AI builds no more than it needs" );

        std::erase_if( match.mWorld.mBuildings.at( colonyId ),
                       []( const BuildingInstance& building ) { return building.mType == BuildingType::RocketTower; } );
        playFor( 3.0 * 60.0 );
        runner.check( match.buildingCount( colonyId, BuildingType::RocketTower ) == 1, "the AI replaces destroyed defences" );

        // A rival ship in the open attracts the AI's warships.
        runner.check( !match.faction( kPlayer ).mIsDefeated, "in peace the AI does not conquer" );
        diplomacy::startWar( match.mWorld, kPlayer, kOpponent );
        const Planet&       home   = match.homeworld( kOpponent );
        const std::uint32_t target = match.addShip(
        kPlayer, ShipType::ColonyShip,
        home.mPosition - home.mPosition * ( ( home.mRadius + 25.0 ) / std::hypot( home.mPosition.mX, home.mPosition.mY ) ) );
        for( const double end = seconds + 60.0; seconds < end && match.mWorld.findShip( target ); )
            play();
        runner.check( !match.mWorld.findShip( target ), "the AI destroys a rival ship near its homeworld" );
        // A strong fleet goes for the nearest rival planet it knows.
        Planet& prey = *match.mWorld.findPlanet( match.homeworld( kPlayer ).mId );
        match.revealGalaxy();
        for( int i = 0; i < 4; ++i )
            match.addShip( kOpponent, ShipType::Fighter, prey.mPosition + Vec2{ 60.0, 20.0 * i } );
        for( const double end = seconds + 180.0; seconds < end && prey.mOwnerFactionId == kPlayer; )
            play();
        runner.check( prey.mOwnerFactionId != kPlayer, "the AI conquers with its warships" );
        runner.check( allAccepted, "the AI only gives orders the rules allow" );
        // It goes on from another planet when it loses its homeworld.
        const std::uint32_t lostId = match.homeworld( kOpponent ).mId;
        match.mRules.colonizePlanet( match.mWorld, lostId, kPlayer );
        const Planet& lost = *match.mWorld.findPlanet( lostId );
        ai.update( match.mWorld, match.mRules, 2.0 );
        runner.check( lost.mOwnerFactionId == kPlayer && ai.mHomeworldId != lostId
                      && match.mWorld.findPlanet( ai.mHomeworldId )->mOwnerFactionId == kOpponent,
                      "the AI moves its base when its homeworld is lost" );
    }

} // namespace gm::test
