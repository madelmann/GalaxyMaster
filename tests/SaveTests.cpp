// library includes
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <random>
#include <string>
#include <vector>

// project includes
#include "TestMatch.hpp"
#include "TestRunner.hpp"
#include "core/Diplomacy.hpp"
#include "core/MatchSave.hpp"
#include "core/SaveFolder.hpp"
#include "ui/SaveScreen.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm::test
{
    namespace
    {

        // Every type with a definition, including those that are added later.
        std::vector<BuildingType> buildingTypes()
        {
            std::vector<BuildingType> types;
            for( int value = 0; value < 256; ++value )
            {
                if( buildingDefinition( static_cast<BuildingType>( value ) ) )
                    types.push_back( static_cast<BuildingType>( value ) );
            }
            return types;
        }

        // Runs the match with its opponents, like the game does.
        void play( SavedMatch& match, double seconds )
        {
            constexpr double kStep = 0.25;
            WorldRules       rules;
            WorldState&      world = match.mWorld;
            for( double time = 0.0; time < seconds; time += kStep )
            {
                rules.updateEconomy( world, kStep );
                rules.updateConstruction( world, kStep );
                for( NeutralAI& ai : match.mNeutralAIs )
                {
                    for( const GameCommand& command : ai.update( world, rules, kStep ) )
                        rules.execute( world, command );
                }
                rules.updateShips( world, kStep );
                rules.updateCombat( world, kStep );
                rules.updateRepairs( world, kStep );
                rules.updateOutcome( world, kStep );
                diplomacy::update( world, kStep );
            }
        }

        // A match in which every faction is controlled by the computer.
        SavedMatch startedMatch()
        {
            MatchOptions options;
            options.mOpponents     = kMaxOpponents;
            options.mGalaxySize    = GalaxySize::Small;
            const MatchSetup setup = createMatchSetup( options );
            SavedMatch       match;
            match.mWorld = TestMatch( options ).mWorld;
            for( const MatchFactionSetup& faction : setup.mFactions )
            {
                NeutralAI& ai = match.mNeutralAIs.emplace_back();
                ai.configure( faction.mId, match.mWorld.findFaction( faction.mId )->mHomeworldId, faction.mProfile, faction.mAggression,
                              faction.mDevelopmentSeconds, faction.mDifficulty );
            }
            return match;
        }

        void testContent( TestRunner& runner )
        {
            // Something of everything that a match can contain, with every type.
            TestMatch           match;
            const std::uint32_t home   = match.homeworld( kPlayer ).mId;
            Faction&            player = match.faction( kPlayer );
            for( const TechnologyDefinition& technology : technologyDefinitions() )
                player.mTechnologies.push_back( technology.mTechnology );
            player.mCurrentResearch = technologyDefinitions().back().mTechnology;
            for( const BuildingType type : buildingTypes() )
            {
                ConstructionOrder order;
                order.mId             = match.mWorld.mNextBuildingId++;
                order.mBuildingType   = type;
                order.mBuilding.mType = type;
                order.mPaidCredits    = 12.5;
                match.mWorld.mConstructionQueues[ home ].push_back( order );
            }
            for( const BuildingType port : { BuildingType::Starport, BuildingType::LargeStarport } )
            {
                for( const ShipType type : shipsBuiltAt( port ) )
                {
                    match.addShip( kPlayer, type, { 1.0 / 3.0, -2.0 } );
                    match.mWorld.mShipQueues[ 7 ].push_back( { 1, home, kPlayer, type, 100, 0.1, 5.0 } );
                }
            }
            Ruin ruin;
            ruin.mTileX   = 5;
            ruin.mType    = BuildingType::Refinery;
            ruin.mSpecies = PlanetType::Ice;
            match.mWorld.mRuins[ home ].push_back( ruin );
            match.mWorld.mTradeRoutes.push_back( { kPlayer, kOpponent, 2, home, 1.5, 4.0 } );
            match.mWorld.mResearchRoutes.push_back( { kPlayer, kOpponent, 2.5, 5.0 } );
            player.mResearchOffer                           = 3.5;
            player.mResearchPrice                           = 6.0;
            match.mWorld.findPlanet( home )->mIndustryPrice = 7.0;
            match.setRelation( kPlayer, kOpponent, Attitude::Friendly );
            match.mWorld.mRelations.front().mPeaceOffer   = PeaceOffer{ kOpponent, -250.0 };
            match.mWorld.mRelations.front().mPeaceRefusal = PeaceRefusal{ kOpponent, 800.0, 3 };

            ShipIdsByDigit groups{};
            groups[ 0 ] = { 7, 8 };
            groups[ 9 ] = { 8 };
            NeutralAI ai;
            ai.mFactionId  = kOpponent;
            ai.mDifficulty = Difficulty::Hard;
            ai.mSightings  = { { 9, { ShipType::Bomber, 12.5 } } };
            const SavedMatch saved{ summarize( match.mWorld, 1234567890123 ), match.mWorld, { ai }, { 3.0, -4.0 }, 2, groups };
            const std::vector<std::uint8_t> bytes = encodeMatch( saved );
            std::string                     error;
            const std::optional<SavedMatch> loaded = decodeMatch( bytes, error );
            runner.check( loaded.has_value() && error.empty(), "a match with everything in it can be loaded" );
            if( !loaded )
                return;
            runner.check( encodeMatch( *loaded ) == bytes, "a loaded match is the saved one" );
            const WorldState& world = loaded->mWorld;
            runner.check( loaded->mCameraCenter.mX == 3.0 && loaded->mCameraCenter.mY == -4.0 && loaded->mZoomLevel == 2,
                          "the view is saved" );
            runner.check( loaded->mStoredGroups == groups, "stored groups of ships are saved" );
            runner.check( world.mShips.size() == match.mWorld.mShips.size() && world.mShipQueues.at( 7 ).back().mAccumulatedIndustry == 0.1
                          && world.mConstructionQueues.at( home ).size() == buildingTypes().size()
                          && world.localFaction().mTechnologies == player.mTechnologies
                          && world.localFaction().mCurrentResearch == player.mCurrentResearch && world.mTradeRoutes.front().mAmount == 1.5
                          && world.mResearchRoutes.size() == 1 && world.mResearchRoutes.front().mAmount == 2.5
                          && world.localFaction().mResearchOffer == 3.5 && world.mTradeRoutes.front().mAcceptedPrice == 4.0
                          && world.mResearchRoutes.front().mAcceptedPrice == 5.0 && world.localFaction().mResearchPrice == 6.0
                          && world.findPlanet( home )->mIndustryPrice == 7.0 && world.mRelations.front().mPeaceOffer->mCredits == -250.0
                          && world.mRelations.front().mPeaceRefusal && world.mRelations.front().mPeaceRefusal->mPrice == 800.0
                          && diplomacy::attitude( world, kPlayer, kOpponent ) == Attitude::Friendly
                          && world.mGalaxy.planets().size() == match.mWorld.mGalaxy.planets().size(),
                          "ships, orders, research, trade and relations are saved" );
            runner.check( world.mRuins.at( home ).size() == 1 && world.mRuins.at( home ).front().mTileX == 5
                          && world.mRuins.at( home ).front().mType == BuildingType::Refinery
                          && world.mRuins.at( home ).front().mSpecies == PlanetType::Ice,
                          "ruins are saved" );
            runner.check( loaded->mNeutralAIs.size() == 1 && loaded->mNeutralAIs.front().mSightings.contains( 9 )
                          && loaded->mNeutralAIs.front().mSightings.at( 9 ).mType == ShipType::Bomber
                          && loaded->mNeutralAIs.front().mSightings.at( 9 ).mSeconds == 12.5,
                          "what an AI has seen is saved" );
            runner.check( loaded->mNeutralAIs.front().mDifficulty == Difficulty::Hard, "so is its difficulty" );
            const std::optional<SaveSummary> summary = decodeSummary( bytes, error );
            runner.check( summary && summary->mSavedAt == 1234567890123 && summary->mPlanets == 1 && summary->mOpponents == 1
                          && summary->mHomeworldType == player.mSpecies.mHomeworldType,
                          "the summary describes the match" );
        }

        void testContinuation( TestRunner& runner )
        {
            SavedMatch match = startedMatch();
            // Not a multiple of the interval in which the computer players decide.
            play( match, 900.75 );
            std::string               error;
            std::optional<SavedMatch> loaded = decodeMatch( encodeMatch( match ), error );
            runner.check( loaded.has_value(), "a match in progress can be loaded" );
            if( !loaded )
                return;
            runner.check( !match.mWorld.mShips.empty() && !match.mWorld.mConstructionQueues.empty(), "the saved match was in full swing" );
            play( match, 600.0 );
            play( *loaded, 600.0 );
            runner.check( encodeMatch( match ) == encodeMatch( *loaded ), "a loaded match goes on exactly like the saved one" );
        }

        void testCompatibleVersions( TestRunner& runner )
        {
            SavedMatch match = startedMatch();
            play( match, 300.0 );
            match.mWorld.mBuildings.begin()->second.front().mIsRepaired = true;
            for( NeutralAI& ai : match.mNeutralAIs )
                ai.mDifficulty = Difficulty::Hard;
            match.mStoredGroups[ 3 ] = { 1, 2 };
            for( std::uint32_t version = kOldestSaveVersion; version <= kSaveVersion; ++version )
            {
                const std::string               name  = "version " + std::to_string( version );
                const std::vector<std::uint8_t> bytes = encodeMatch( match, version );
                std::string                     error;
                std::optional<SavedMatch>       loaded = decodeMatch( bytes, error );
                runner.check( loaded.has_value() && decodeSummary( bytes, error ).has_value(), "files of " + name + " can be loaded" );
                if( !loaded )
                    continue;
                runner.check( encodeMatch( *loaded, version ) == bytes, "with everything that is in them, " + name );
                runner.check( loaded->mNeutralAIs.front().mDifficulty == ( version >= 9 ? Difficulty::Hard : Difficulty::Normal ),
                              "the difficulty is Normal if it is missing, " + name );
                runner.check( loaded->mWorld.mBuildings.at( match.mWorld.mBuildings.begin()->first ).front().mIsRepaired
                              == ( version >= 10 ),
                              "no building is under repair if that is missing, " + name );
                const bool hasSites = std::any_of( loaded->mWorld.mPlanetMaps.begin(), loaded->mWorld.mPlanetMaps.end(),
                                                   []( const auto& entry ) { return !entry.second.mSites.empty(); } );
                runner.check( hasSites == ( version >= 13 ), "no special sites if they are missing, " + name );
                runner.check( loaded->mStoredGroups[ 3 ].size() == ( version >= 12 ? 2U : 0U ), "no groups if they are missing, " + name );
            }
        }

        void testDamagedFiles( TestRunner& runner )
        {
            const TestMatch                 match;
            const std::vector<std::uint8_t> bytes = encodeMatch( { summarize( match.mWorld, 0 ), match.mWorld, {}, {}, 0 } );
            std::string                     error;
            const auto                      isRefused = [ &error ]( const std::vector<std::uint8_t>& data ) {
                error.clear();
                return !decodeMatch( data, error ) && !error.empty();
            };
            bool refusesAll = isRefused( {} ) && isRefused( { 'G', 'M' } );
            for( std::size_t size = 0; size < bytes.size(); size += bytes.size() / 50 + 1 )
                refusesAll = isRefused( { bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>( size ) } ) && refusesAll;
            runner.check( refusesAll, "incomplete files are refused" );
            for( std::size_t position = 0; position < bytes.size(); position += bytes.size() / 50 + 1 )
            {
                std::vector<std::uint8_t> damaged = bytes;
                damaged[ position ] ^= 0x10;
                refusesAll = isRefused( damaged ) && refusesAll;
            }
            runner.check( refusesAll, "damaged files are refused" );
            std::vector<std::uint8_t> newer = bytes;
            ++newer[ 4 ];
            runner.check( isRefused( newer ) && error.find( "version" ) != std::string::npos, "files of newer versions are refused" );
            std::vector<std::uint8_t> older = bytes;
            older[ 4 ]                      = static_cast<std::uint8_t>( kOldestSaveVersion - 1 );
            runner.check( isRefused( older ) && error.find( "version" ) != std::string::npos, "and those that are too old" );

            // Contents that do not fit together, in a file that is not damaged.
            SavedMatch broken{ {}, match.mWorld, {}, {}, 0 };
            broken.mWorld.mPlanetMaps.erase( broken.mWorld.mPlanetMaps.begin() );
            runner.check( isRefused( encodeMatch( broken ) ), "a planet without a surface is refused" );
            broken.mWorld                 = match.mWorld;
            broken.mWorld.mLocalFactionId = 99;
            runner.check( isRefused( encodeMatch( broken ) ), "a match without its player is refused" );
            broken.mWorld                                          = match.mWorld;
            broken.mWorld.mBuildings.begin()->second.front().mType = static_cast<BuildingType>( 200 );
            runner.check( isRefused( encodeMatch( broken ) ), "unknown building types are refused" );
        }

        // Encoding a loaded match again cannot show that a field was forgotten.
        void testFields( TestRunner& runner )
        {
            TestMatch           match;
            const std::uint32_t home = match.homeworld( kPlayer ).mId;
            Ship ship{ 40, kPlayer, "Name", { 1.0, 2.0 }, { 3.0, 4.0 },   5.0,  6.0,  7.0, true, 8, { 9.0, 10.0 }, ShipType::Bomber, 11.0,
                       12, 13,      14,     15.0,         { 16.0, 17.0 }, 18.0, 19.0, 20.0 };
            match.mWorld.mShips.emplace( ship.mId, ship );
            BuildingInstance& building = match.mWorld.mBuildings.at( home ).front();
            building.mDamage           = 21.0;
            building.mReloadSeconds    = 22.0;
            building.mShotPosition     = { 23.0, 24.0 };

            std::string                     error;
            const std::optional<SavedMatch> loaded = decodeMatch( encodeMatch( { {}, match.mWorld, {}, {}, 0 } ), error );
            const Ship*                     copy   = loaded ? loaded->mWorld.findShip( ship.mId ) : nullptr;
            runner.check( copy != nullptr, "a match with a busy ship can be loaded" );
            if( !copy )
                return;
            const auto areSame = []( const Vec2& a, const Vec2& b ) { return a.mX == b.mX && a.mY == b.mY; };
            runner.check( copy->mFactionId == ship.mFactionId && copy->mName == ship.mName && areSame( copy->mPosition, ship.mPosition )
                          && areSame( copy->mDestination, ship.mDestination ) && copy->mRadius == ship.mRadius
                          && copy->mHasDestination == ship.mHasDestination && copy->mTargetPlanetId == ship.mTargetPlanetId
                          && areSame( copy->mHeading, ship.mHeading ) && copy->mType == ship.mType && copy->mHitPoints == ship.mHitPoints,
                          "ships keep their state" );
            const ShipDefinition& definition = *shipDefinition( ship.mType );
            runner.check( ship.mSpeed != definition.mSpeed && copy->mSpeed == definition.mSpeed
                          && copy->mSensorRange == definition.mSensorRange,
                          "but get the speed and sensor range that their type has now" );
            runner.check( copy->mTargetShipId == ship.mTargetShipId && copy->mAttackedPlanetId == ship.mAttackedPlanetId
                          && copy->mTargetBuildingId == ship.mTargetBuildingId && copy->mReloadSeconds == ship.mReloadSeconds
                          && areSame( copy->mShotPosition, ship.mShotPosition ) && copy->mDetourSide == ship.mDetourSide
                          && copy->mDetourStart == ship.mDetourStart && copy->mDetourSeconds == ship.mDetourSeconds,
                          "and their orders" );
            const BuildingInstance& other = loaded->mWorld.mBuildings.at( home ).front();
            runner.check( other.mDamage == building.mDamage && other.mReloadSeconds == building.mReloadSeconds
                          && areSame( other.mShotPosition, building.mShotPosition ) && other.mTileX == building.mTileX
                          && other.mTileY == building.mTileY && other.mFootprint.size() == building.mFootprint.size(),
                          "buildings keep their state" );
        }

        void testFolder( TestRunner& runner )
        {
            const std::filesystem::path directory = std::filesystem::temp_directory_path()
                                                    / ( "galaxy-master-save-test-" + std::to_string( std::random_device{}() ) );
            const SaveFolder folder( directory / "saves" );
            const auto       areEmpty = []( const std::vector<SaveSlot>& slots ) {
                return slots.size() == static_cast<std::size_t>( kSaveSlots )
                       && std::all_of( slots.begin(), slots.end(), []( const SaveSlot& slot ) { return slot.isEmpty(); } );
            };
            runner.check( areEmpty( folder.slots() ), "without a folder all slots are empty" );

            TestMatch   match;
            std::string error;
            const auto  save = [ & ]( int slot ) {
                return folder.save( slot, { summarize( match.mWorld, 0 ), match.mWorld, {}, {}, 0 }, error );
            };
            runner.check( save( 2 ), "a match can be saved in a new folder" );
            match.mWorld.mElapsedSeconds = 600.0;
            runner.check( save( 2 ) && save( kAutosaveSlot ), "a slot can be overwritten" );
            std::vector<SaveSlot> slots = folder.slots();
            runner.check( slots[ 2 ].mSummary && slots[ 2 ].mSummary->mElapsedSeconds == 600.0 && slots[ 0 ].mSummary
                          && slots[ 1 ].isEmpty(),
                          "each slot has its own match" );
            const std::optional<SavedMatch> loaded = folder.load( 2, error );
            runner.check( loaded && loaded->mWorld.mElapsedSeconds == 600.0, "and can be loaded" );
            runner.check( !folder.load( 1, error ) && !error.empty(), "an empty slot cannot be loaded" );
            runner.check( !save( kSaveSlots ) && !save( -1 ), "there are no other slots" );
            const auto files = std::distance( std::filesystem::directory_iterator( directory / "saves" ), {} );
            runner.check( files == 2, "no temporary files are left" );
            bool keepsNames = save( kQuicksaveSlot ) && std::filesystem::exists( directory / "saves" / "quicksave.gmsave" );
            for( int slot = 1; slot <= 5; ++slot )
                keepsNames = keepsNames && save( slot )
                             && std::filesystem::exists( directory / "saves" / ( "slot" + std::to_string( slot ) + ".gmsave" ) );
            runner.check( keepsNames && folder.slots()[ kQuicksaveSlot ].mSummary,
                          "the quicksave has a file of its own, next to the player's five" );

            for( const auto& entry : std::filesystem::directory_iterator( directory / "saves" ) )
                std::ofstream( entry.path(), std::ios::binary | std::ios::trunc ) << "GMSV";
            slots = folder.slots();
            runner.check( !slots[ 2 ].mSummary && !slots[ 2 ].isEmpty() && !canChoose( SaveScreenMode::Load, slots[ 2 ] )
                          && canChoose( SaveScreenMode::Save, slots[ 2 ] ),
                          "a damaged file is reported and can only be replaced" );
            std::filesystem::remove_all( directory );
            runner.check( !SaveFolder().save( 1, { {}, match.mWorld, {}, {}, 0 }, error ) && areEmpty( SaveFolder().slots() ),
                          "without a place for them nothing is saved" );
        }

        void testScreen( TestRunner& runner )
        {
            SaveScreen screen;
            screen.layout( 800, 600 );
            const UiRect& window = screen.windowRect();
            bool          fits   = window.mY + window.mHeight <= 600.0F && screen.rows().size() == static_cast<std::size_t>( kSaveSlots );
            for( const SaveSlotRow& row : screen.rows() )
            {
                fits = fits && row.mRect.mY + row.mRect.mHeight < screen.backRect().mY - 10.0F
                       && screen.slotAt( row.mRect.mX + 1.0F, row.mRect.mY + 1.0F ) == row.mSlot;
            }
            runner.check( fits, "all slots fit into the smallest window" );
            runner.check( screen.isOnBack( screen.backRect().mX + 1.0F, screen.backRect().mY + 1.0F ), "the way back can be clicked" );
            SaveSlot slot;
            runner.check( !canChoose( SaveScreenMode::Load, slot ) && !canChoose( SaveScreenMode::Save, slot ),
                          "the autosave cannot be chosen for saving, and no empty slot for loading" );
            slot.mIndex = kQuicksaveSlot;
            runner.check( !canChoose( SaveScreenMode::Save, slot ), "nor the quicksave" );
            slot.mSummary = SaveSummary{};
            runner.check( canChoose( SaveScreenMode::Load, slot ), "which can be loaded" );
            slot        = {};
            slot.mIndex = 1;
            runner.check( canChoose( SaveScreenMode::Save, slot ) && slotDescription( slot ) == "Empty", "an empty slot can be used" );
        }

    } // namespace

    void testSaves( TestRunner& runner )
    {
        testContent( runner );
        testContinuation( runner );
        testCompatibleVersions( runner );
        testDamagedFiles( runner );
        testFields( runner );
        testFolder( runner );
        testScreen( runner );
    }

} // namespace gm::test
