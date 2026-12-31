// library includes
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>
#include <type_traits>
#include <unordered_set>
#include <utility>

// project includes
#include "core/MatchSave.hpp"
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        // A file consists of this mark, the version, the checksum of the rest, the summary
        // and the match. All numbers are little endian, whatever the computer uses.
        constexpr std::array<std::uint8_t, 4> kMark{ 'G', 'M', 'S', 'V' };
        constexpr std::size_t                 kHeaderSize = kMark.size() + sizeof( std::uint32_t ) + sizeof( std::uint64_t );

        // The last value of each saved enumeration; anything beyond it is refused.
        template <typename T>
        constexpr T kLastValue = T{};
        template <>
        constexpr AIProfile kLastValue<AIProfile> = AIProfile::Neutral;
        template <>
        constexpr Attitude kLastValue<Attitude> = Attitude::Friendly;
        template <>
        constexpr BuildingType kLastValue<BuildingType> = BuildingType::ShieldGenerator;
        template <>
        constexpr Difficulty kLastValue<Difficulty> = Difficulty::Hard;
        template <>
        constexpr PlanetType kLastValue<PlanetType> = PlanetType::Ice;
        template <>
        constexpr ShipType kLastValue<ShipType> = ShipType::Destroyer;
        template <>
        constexpr SiteKind kLastValue<SiteKind> = SiteKind::CrystalField;
        template <>
        constexpr Technology kLastValue<Technology> = Technology::EnhancedRadar;

        // Either collects bytes or reads them. Reading beyond the end or an invalid value
        // makes it fail; from then on it only delivers zeros.
        class SaveStream
        {
         public:
            explicit SaveStream( std::uint32_t version )
            : mVersion( version )
            {
            }
            explicit SaveStream( std::span<const std::uint8_t> source, std::uint32_t version )
            : mIsReading( true )
            , mSource( source )
            , mVersion( version )
            {
            }

            const std::vector<std::uint8_t>& bytes() const
            {
                return mBytes;
            }
            void fail()
            {
                mHasFailed = true;
            }
            bool hasFailed() const
            {
                return mHasFailed;
            }
            bool isAtEnd() const
            {
                return mSource.empty();
            }
            bool isReading() const
            {
                return mIsReading;
            }
            void transferBits( std::uint64_t& bits, std::size_t byteCount )
            {
                if( !mIsReading )
                {
                    for( std::size_t i = 0; i < byteCount; ++i )
                        mBytes.push_back( static_cast<std::uint8_t>( bits >> ( 8 * i ) ) );
                    return;
                }
                bits = 0;
                if( mHasFailed || mSource.size() < byteCount )
                {
                    fail();
                    return;
                }
                for( std::size_t i = 0; i < byteCount; ++i )
                    bits |= static_cast<std::uint64_t>( mSource[ i ] ) << ( 8 * i );
                mSource = mSource.subspan( byteCount );
            }
            // The version of the format that is read or written.
            std::uint32_t version() const
            {
                return mVersion;
            }
            // The number of elements that follow. Each takes at least one byte, so a wrong
            // number cannot claim more memory than the file is large.
            std::size_t transferCount( std::size_t count )
            {
                std::uint64_t bits = count;
                transferBits( bits, sizeof( std::uint32_t ) );
                if( mIsReading && bits > mSource.size() )
                {
                    fail();
                    return 0;
                }
                return static_cast<std::size_t>( bits );
            }

         private:
            std::vector<std::uint8_t>     mBytes;
            bool                          mHasFailed{ false };
            bool                          mIsReading{ false };
            std::span<const std::uint8_t> mSource; // What is left to read.
            std::uint32_t                 mVersion{ kSaveVersion };
        };

        template <typename T>
        concept Scalar = std::is_arithmetic_v<T> || std::is_enum_v<T>;

        template <typename T>
        concept Map = requires { typename T::mapped_type; };

        // Declared up front, because containers and structures contain each other.
        template <Scalar T>
        void transfer( SaveStream& stream, T& value );
        template <Map T>
        void transfer( SaveStream& stream, T& map );
        template <typename T, std::size_t N>
        void transfer( SaveStream& stream, std::array<T, N>& values );
        template <typename T>
        void transfer( SaveStream& stream, std::optional<T>& value );
        template <typename T>
        void transfer( SaveStream& stream, std::vector<T>& values );
        void transfer( SaveStream& stream, BuildingInstance& building );
        void transfer( SaveStream& stream, ConstructionOrder& order );
        void transfer( SaveStream& stream, ExploredMap& map );
        void transfer( SaveStream& stream, Faction& faction );
        void transfer( SaveStream& stream, Galaxy& galaxy );
        void transfer( SaveStream& stream, NeutralAI& ai );
        void transfer( SaveStream& stream, PeaceOffer& offer );
        void transfer( SaveStream& stream, PeaceRefusal& refusal );
        void transfer( SaveStream& stream, Planet& planet );
        void transfer( SaveStream& stream, PlanetMap& map );
        void transfer( SaveStream& stream, PlanetMapTile& tile );
        void transfer( SaveStream& stream, Relation& relation );
        void transfer( SaveStream& stream, ResearchRoute& route );
        void transfer( SaveStream& stream, ResourceStock& stock );
        void transfer( SaveStream& stream, Ruin& ruin );
        void transfer( SaveStream& stream, SaveSummary& summary );
        void transfer( SaveStream& stream, SavedMatch& match );
        void transfer( SaveStream& stream, Ship& ship );
        void transfer( SaveStream& stream, ShipOrder& order );
        void transfer( SaveStream& stream, Sighting& sighting );
        void transfer( SaveStream& stream, SpecialSite& site );
        void transfer( SaveStream& stream, Species& species );
        void transfer( SaveStream& stream, std::string& text );
        void transfer( SaveStream& stream, TileOffset& offset );
        void transfer( SaveStream& stream, TradeRoute& route );
        void transfer( SaveStream& stream, Vec2& vector );
        void transfer( SaveStream& stream, WorldState& world );

        // FNV-1a; finds damaged files, but is no protection against manipulation.
        std::uint64_t checksum( std::span<const std::uint8_t> bytes )
        {
            std::uint64_t hash = 0xCBF29CE484222325U;
            for( const std::uint8_t byte : bytes )
                hash = ( hash ^ byte ) * 0x100000001B3U;
            return hash;
        }

        // Whether the parts of a match that the rules rely on fit together.
        bool isConsistent( const SavedMatch& match )
        {
            const WorldState& world     = match.mWorld;
            const auto        isFaction = [ &world ]( std::uint32_t id ) { return world.findFaction( id ) != nullptr; };
            if( !isFaction( world.mLocalFactionId ) )
                return false;

            std::unordered_set<std::uint32_t> planetIds;
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                if( !planetIds.insert( planet.mId ).second || !world.mPlanetMaps.contains( planet.mId )
                    || ( planet.mOwnerFactionId != 0 && !isFaction( planet.mOwnerFactionId ) ) )
                    return false;
            }
            const auto isPlanet = [ &planetIds ]( const auto& entry ) { return planetIds.contains( entry.first ); };
            if( !std::all_of( world.mBuildings.begin(), world.mBuildings.end(), isPlanet )
                || !std::all_of( world.mRuins.begin(), world.mRuins.end(), isPlanet )
                || !std::all_of( world.mConstructionQueues.begin(), world.mConstructionQueues.end(), isPlanet ) )
                return false;

            const auto hasOwnId = []( const auto& entry ) { return entry.first == entry.second.mId; };
            if( !std::all_of( world.mFactions.begin(), world.mFactions.end(), hasOwnId )
                || !std::all_of( world.mShips.begin(), world.mShips.end(), hasOwnId ) )
                return false;
            const auto isOwned = [ & ]( const auto& entry ) { return isFaction( entry.second.mFactionId ); };
            return std::all_of( world.mShips.begin(), world.mShips.end(), isOwned )
                   && std::all_of( match.mNeutralAIs.begin(), match.mNeutralAIs.end(),
                                   [ & ]( const NeutralAI& ai ) { return isFaction( ai.mFactionId ); } );
        }

        // Checks the header and returns what follows it, or nothing.
        std::optional<std::span<const std::uint8_t>> payloadOf( std::span<const std::uint8_t> bytes, std::string& error )
        {
            if( bytes.size() < kHeaderSize || !std::equal( kMark.begin(), kMark.end(), bytes.begin() ) )
            {
                error = "This is not a saved game.";
                return std::nullopt;
            }
            SaveStream    header( bytes.subspan( kMark.size() ), kSaveVersion );
            std::uint32_t version  = 0;
            std::uint64_t expected = 0;
            transfer( header, version );
            transfer( header, expected );
            if( version < kOldestSaveVersion || version > kSaveVersion )
            {
                error = "Saved by another game version.";
                return std::nullopt;
            }
            const std::span<const std::uint8_t> payload = bytes.subspan( kHeaderSize );
            if( checksum( payload ) != expected )
            {
                error = "This saved game is damaged.";
                return std::nullopt;
            }
            error.clear();
            return payload;
        }

        template <Scalar T>
        void transfer( SaveStream& stream, T& value )
        {
            std::uint64_t bits = 0;
            if constexpr( std::is_same_v<T, bool> )
            {
                bits = value ? 1 : 0;
                stream.transferBits( bits, 1 );
                if( bits > 1 )
                    stream.fail();
                value = bits == 1;
            }
            else if constexpr( std::is_enum_v<T> )
            {
                bits = static_cast<std::uint64_t>( value );
                stream.transferBits( bits, 1 );
                if( bits > static_cast<std::uint64_t>( kLastValue<T> ) )
                {
                    stream.fail();
                    bits = 0;
                }
                value = static_cast<T>( bits );
            }
            else if constexpr( std::is_floating_point_v<T> )
            {
                // The exact bits, so that a loaded match goes on exactly like the saved one.
                using Bits = std::conditional_t<sizeof( T ) == sizeof( std::uint32_t ), std::uint32_t, std::uint64_t>;
                static_assert( sizeof( T ) == sizeof( Bits ) && std::numeric_limits<T>::is_iec559 );
                bits = std::bit_cast<Bits>( value );
                stream.transferBits( bits, sizeof( T ) );
                value = std::bit_cast<T>( static_cast<Bits>( bits ) );
                if( stream.isReading() && !std::isfinite( value ) )
                {
                    stream.fail();
                    value = T{};
                }
            }
            else
            {
                bits = static_cast<std::make_unsigned_t<T>>( value );
                stream.transferBits( bits, sizeof( T ) );
                value = static_cast<T>( static_cast<std::make_unsigned_t<T>>( bits ) );
            }
        }

        // In the order of the keys, so that the same match always gives the same bytes.
        template <Map T>
        void transfer( SaveStream& stream, T& map )
        {
            const std::size_t count = stream.transferCount( map.size() );
            if( stream.isReading() )
            {
                map.clear();
                for( std::size_t i = 0; i < count && !stream.hasFailed(); ++i )
                {
                    typename T::key_type    key{};
                    typename T::mapped_type value{};
                    transfer( stream, key );
                    transfer( stream, value );
                    if( !map.emplace( key, std::move( value ) ).second )
                        stream.fail();
                }
                return;
            }
            std::vector<typename T::key_type> keys;
            keys.reserve( count );
            for( const auto& entry : map )
                keys.push_back( entry.first );
            std::sort( keys.begin(), keys.end() );
            for( typename T::key_type& key : keys )
            {
                transfer( stream, key );
                transfer( stream, map.at( key ) );
            }
        }

        template <typename T, std::size_t N>
        void transfer( SaveStream& stream, std::array<T, N>& values )
        {
            for( T& value : values )
                transfer( stream, value );
        }

        template <typename T>
        void transfer( SaveStream& stream, std::optional<T>& value )
        {
            bool hasValue = value.has_value();
            transfer( stream, hasValue );
            if( stream.isReading() )
                value = hasValue ? std::optional<T>( T{} ) : std::nullopt;
            if( value )
                transfer( stream, *value );
        }

        template <typename T>
        void transfer( SaveStream& stream, std::vector<T>& values )
        {
            const std::size_t count = stream.transferCount( values.size() );
            if( !stream.isReading() )
            {
                for( T& value : values )
                    transfer( stream, value );
                return;
            }
            values.clear();
            for( std::size_t i = 0; i < count && !stream.hasFailed(); ++i )
                transfer( stream, values.emplace_back() );
        }

        template <typename... Fields>
        void transferAll( SaveStream& stream, Fields&... fields )
        {
            ( transfer( stream, fields ), ... );
        }

        void transfer( SaveStream& stream, BuildingInstance& building )
        {
            transferAll( stream, building.mTileX, building.mTileY, building.mVisualWidthTiles, building.mVisualHeightTiles,
                         building.mVisualPivotOffsetXTiles, building.mVisualPivotOffsetYTiles, building.mFootprint, building.mId,
                         building.mFactionId, building.mType, building.mDamage, building.mReloadSeconds, building.mShotPosition );
            if( stream.version() >= 10 )
                transfer( stream, building.mIsRepaired );
        }

        void transfer( SaveStream& stream, ConstructionOrder& order )
        {
            transferAll( stream, order.mId, order.mPlanetId, order.mFactionId, order.mBuildingType, order.mBuilding,
                         order.mRequiredIndustry, order.mAccumulatedIndustry, order.mPaidCredits );
        }

        void transfer( SaveStream& stream, ExploredMap& map )
        {
            transferAll( stream, map.mOrigin, map.mCellSize, map.mWidth, map.mHeight, map.mCells );
            if( map.mCellSize <= 0.0 || map.mWidth < 0 || map.mHeight < 0
                || static_cast<std::uint64_t>( map.mWidth ) * static_cast<std::uint64_t>( map.mHeight ) != map.mCells.size() )
                stream.fail();
        }

        void transfer( SaveStream& stream, Faction& faction )
        {
            transferAll( stream, faction.mId, faction.mName, faction.mSpecies, faction.mHomeworldId, faction.mDiscoveredPlanetIds,
                         faction.mExplored, faction.mResources, faction.mResearchOffer, faction.mResearchPrice, faction.mResearchPoints,
                         faction.mCurrentResearch, faction.mTechnologies, faction.mIsDefeated, faction.mIsNeutral );
        }

        void transfer( SaveStream& stream, Galaxy& galaxy )
        {
            std::vector<Planet> planets = galaxy.planets();
            transfer( stream, planets );
            if( stream.isReading() )
                galaxy.restore( std::move( planets ) );
        }

        void transfer( SaveStream& stream, NeutralAI& ai )
        {
            transferAll( stream, ai.mFactionId, ai.mHomeworldId, ai.mProfile, ai.mAggression, ai.mDevelopmentSeconds );
            if( stream.version() >= 9 )
                transfer( stream, ai.mDifficulty );
            transferAll( stream, ai.mSecondsSinceUpdate, ai.mSightings );
        }

        void transfer( SaveStream& stream, PeaceOffer& offer )
        {
            transferAll( stream, offer.mFactionId, offer.mCredits );
        }

        void transfer( SaveStream& stream, PeaceRefusal& refusal )
        {
            transferAll( stream, refusal.mFactionId, refusal.mPrice, refusal.mCount );
        }

        void transfer( SaveStream& stream, Planet& planet )
        {
            transferAll( stream, planet.mId, planet.mPosition, planet.mType, planet.mRadius, planet.mIsHomeworld, planet.mOwnerFactionId,
                         planet.mLastOwnerFactionId, planet.mIndustryRichness, planet.mResearchRichness, planet.mBaseEnergy,
                         planet.mIndustryOffer, planet.mIndustryPrice );
        }

        void transfer( SaveStream& stream, PlanetMap& map )
        {
            transfer( stream, map.mSize );
            if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize )
            {
                stream.fail();
                map.mSize = kMaxPlanetMapSize;
                return;
            }
            // The tiles beyond its size are unused.
            for( int y = 0; y < map.mSize; ++y )
            {
                for( int x = 0; x < map.mSize; ++x )
                    transfer( stream, map.at( x, y ) );
            }
            if( stream.version() >= 13 )
                transfer( stream, map.mSites );
        }

        void transfer( SaveStream& stream, PlanetMapTile& tile )
        {
            transferAll( stream, tile.mEmpire, tile.mSurfaceTileIndex, tile.mPassable, tile.mShipIndex, tile.mTag );
        }

        void transfer( SaveStream& stream, Relation& relation )
        {
            transferAll( stream, relation.mFactionIds, relation.mAttitudes, relation.mWarningSeconds, relation.mSeconds,
                         relation.mPeaceOffer, relation.mPeaceRefusal );
        }

        void transfer( SaveStream& stream, ResearchRoute& route )
        {
            transferAll( stream, route.mBuyerFactionId, route.mSellerFactionId, route.mAmount, route.mAcceptedPrice );
        }

        void transfer( SaveStream& stream, ResourceStock& stock )
        {
            transfer( stream, stock.mCredits );
        }

        void transfer( SaveStream& stream, Ruin& ruin )
        {
            transferAll( stream, ruin.mTileX, ruin.mTileY, ruin.mVisualWidthTiles, ruin.mVisualHeightTiles, ruin.mVisualPivotOffsetXTiles,
                         ruin.mVisualPivotOffsetYTiles, ruin.mFootprint, ruin.mType, ruin.mSpecies );
        }

        void transfer( SaveStream& stream, SaveSummary& summary )
        {
            transferAll( stream, summary.mHomeworldType, summary.mOpponents, summary.mPlanets, summary.mElapsedSeconds, summary.mSavedAt );
        }

        void transfer( SaveStream& stream, SavedMatch& match )
        {
            transferAll( stream, match.mSummary, match.mWorld, match.mNeutralAIs, match.mCameraCenter, match.mZoomLevel );
            if( stream.version() >= 12 )
                transfer( stream, match.mStoredGroups );
        }

        void transfer( SaveStream& stream, Ship& ship )
        {
            transferAll( stream, ship.mId, ship.mFactionId, ship.mName, ship.mPosition, ship.mDestination, ship.mSpeed, ship.mSensorRange,
                         ship.mRadius, ship.mHasDestination, ship.mTargetPlanetId, ship.mHeading, ship.mType, ship.mHitPoints,
                         ship.mTargetShipId, ship.mAttackedPlanetId, ship.mTargetBuildingId, ship.mReloadSeconds, ship.mShotPosition,
                         ship.mDetourSide, ship.mDetourStart, ship.mDetourSeconds );
        }

        void transfer( SaveStream& stream, ShipOrder& order )
        {
            transferAll( stream, order.mId, order.mPlanetId, order.mFactionId, order.mType, order.mRequiredIndustry,
                         order.mAccumulatedIndustry, order.mPaidCredits );
        }

        void transfer( SaveStream& stream, Sighting& sighting )
        {
            transferAll( stream, sighting.mType, sighting.mSeconds );
        }

        void transfer( SaveStream& stream, SpecialSite& site )
        {
            transferAll( stream, site.mKind, site.mTileX, site.mTileY );
        }

        void transfer( SaveStream& stream, Species& species )
        {
            transferAll( stream, species.mName, species.mHomeworldType );
        }

        void transfer( SaveStream& stream, std::string& text )
        {
            text.resize( stream.transferCount( text.size() ) );
            for( char& character : text )
                transfer( stream, character );
        }

        void transfer( SaveStream& stream, TileOffset& offset )
        {
            transferAll( stream, offset.mX, offset.mY );
        }

        void transfer( SaveStream& stream, TradeRoute& route )
        {
            transferAll( stream, route.mBuyerFactionId, route.mSellerFactionId, route.mSellerPlanetId, route.mReceiverPlanetId,
                         route.mAmount, route.mAcceptedPrice );
        }

        void transfer( SaveStream& stream, Vec2& vector )
        {
            transferAll( stream, vector.mX, vector.mY );
        }

        void transfer( SaveStream& stream, WorldState& world )
        {
            transferAll( stream, world.mGalaxy, world.mFactions, world.mShips, world.mLocalFactionId, world.mPlanetMaps, world.mBuildings,
                         world.mRuins, world.mConstructionQueues, world.mShipQueues, world.mRelations, world.mContactCheckSeconds,
                         world.mTradeRoutes, world.mResearchRoutes, world.mNextBuildingId, world.mNextShipId, world.mHalfExtent,
                         world.mEconomySeconds, world.mElapsedSeconds, world.mWinnerFactionId );
        }

        // Only for files that payloadOf has accepted.
        std::uint32_t versionOf( std::span<const std::uint8_t> bytes )
        {
            SaveStream    header( bytes.subspan( kMark.size() ), kSaveVersion );
            std::uint32_t version = 0;
            transfer( header, version );
            return version;
        }

    } // namespace

    std::optional<SavedMatch> decodeMatch( std::span<const std::uint8_t> bytes, std::string& error )
    {
        const std::optional<std::span<const std::uint8_t>> payload = payloadOf( bytes, error );
        if( !payload )
            return std::nullopt;
        SaveStream stream( *payload, versionOf( bytes ) );
        SavedMatch match;
        transfer( stream, match );
        if( stream.hasFailed() || !stream.isAtEnd() || !isConsistent( match ) )
        {
            error = "This saved game is damaged.";
            return std::nullopt;
        }
        // Ships follow the current balance instead of that of the time they were built.
        for( auto& [ shipId, ship ] : match.mWorld.mShips )
        {
            (void)shipId;
            if( const ShipDefinition* definition = shipDefinition( ship.mType ) )
            {
                ship.mSensorRange = definition->mSensorRange;
                ship.mSpeed       = definition->mSpeed;
            }
        }
        return match;
    }

    std::optional<SaveSummary> decodeSummary( std::span<const std::uint8_t> bytes, std::string& error )
    {
        const std::optional<std::span<const std::uint8_t>> payload = payloadOf( bytes, error );
        if( !payload )
            return std::nullopt;
        SaveStream  stream( *payload, versionOf( bytes ) );
        SaveSummary summary;
        transfer( stream, summary );
        if( stream.hasFailed() )
        {
            error = "This saved game is damaged.";
            return std::nullopt;
        }
        return summary;
    }

    std::vector<std::uint8_t> encodeMatch( SavedMatch match, std::uint32_t version )
    {
        SaveStream payload( version );
        transfer( payload, match );

        SaveStream    header( version );
        std::uint64_t sum = checksum( payload.bytes() );
        transferAll( header, version, sum );
        std::vector<std::uint8_t> bytes( kMark.begin(), kMark.end() );
        bytes.insert( bytes.end(), header.bytes().begin(), header.bytes().end() );
        bytes.insert( bytes.end(), payload.bytes().begin(), payload.bytes().end() );
        return bytes;
    }

    SaveSummary summarize( const WorldState& world, std::int64_t savedAt )
    {
        SaveSummary summary;
        summary.mHomeworldType  = world.localFaction().mSpecies.mHomeworldType;
        summary.mElapsedSeconds = world.mElapsedSeconds;
        summary.mSavedAt        = savedAt;
        for( const auto& [ factionId, faction ] : world.mFactions )
        {
            if( factionId != world.mLocalFactionId && !faction.mIsNeutral && !faction.mIsDefeated )
                ++summary.mOpponents;
        }
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == world.mLocalFactionId )
                ++summary.mPlanets;
        }
        return summary;
    }

} // namespace gm
