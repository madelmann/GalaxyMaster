// library includes
#include <algorithm>
#include <iterator>
#include <map>
#include <numeric>
#include <utility>
#include <variant>
#include <vector>

// project includes
#include "audio/ShipVoices.hpp"
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        // The next ship begins this long before the one before it has finished, which sounds
        // more like a busy radio and keeps the answers of a group short.
        constexpr double kOverlapSeconds = 0.25;

        int voiceOf( std::uint32_t shipId, ShipType type );

        // Different speakers take turns as long as there are any.
        void alternateVoices( std::vector<std::uint32_t>& shipIds, ShipType type )
        {
            const int count = voiceCount( type );
            const int first = voiceOf( shipIds.front(), type );
            // The ships are shuffled, so another speaker begins each time.
            std::map<int, std::vector<std::uint32_t>> speakers;
            for( const std::uint32_t shipId : shipIds )
                speakers[ ( voiceOf( shipId, type ) - first + count ) % count ].push_back( shipId );
            shipIds.clear();
            for( std::size_t turn = 0; !speakers.empty(); ++turn )
            {
                std::erase_if( speakers, [ turn ]( const auto& entry ) { return entry.second.size() <= turn; } );
                for( const auto& [ voice, ids ] : speakers )
                    shipIds.push_back( ids[ turn ] );
            }
            // The answers are taken from the end.
            std::ranges::reverse( shipIds );
        }

        // A ship never changes its voice.
        int voiceOf( std::uint32_t shipId, ShipType type )
        {
            return static_cast<int>( shipId % static_cast<std::uint32_t>( voiceCount( type ) ) );
        }

    } // namespace

    ShipVoices::ShipVoices( std::uint32_t seed )
    : mRandom( seed )
    {
    }

    void ShipVoices::addAnswers( const WorldState& world, VoiceOrder order, const std::vector<std::uint32_t>& shipIds )
    {
        // By type, so that a mixed group is heard as one.
        std::map<ShipType, std::vector<std::uint32_t>> ships;
        for( const std::uint32_t shipId : shipIds )
        {
            const Ship* ship = world.findShip( shipId );
            if( ship && ship->mFactionId == world.mLocalFactionId && lineCount( ship->mType, order ) > 0 )
                ships[ ship->mType ].push_back( shipId );
        }
        for( auto& [ type, ids ] : ships )
            std::ranges::shuffle( ids, mRandom );
        for( auto& [ type, ids ] : ships )
            alternateVoices( ids, type );
        while( !ships.empty() && mAnswers.size() < kMaxAnswers )
        {
            for( auto it = ships.begin(); it != ships.end() && mAnswers.size() < kMaxAnswers; )
            {
                const std::uint32_t shipId = it->second.back();
                const ShipType      type   = it->first;
                mAnswers.push_back( { shipId, { type, voiceOf( shipId, type ), order, nextLine( type, order ) } } );
                it->second.pop_back();
                it = it->second.empty() ? ships.erase( it ) : std::next( it );
            }
        }
    }

    void ShipVoices::answer( const WorldState& world, const GameCommand& command )
    {
        if( const auto* colonization = std::get_if<ColonizePlanet>( &command ) )
        {
            // It follows the order to move there, which the other ships of the group answer.
            std::deque<Answer> others = std::exchange( mAnswers, {} );
            addAnswers( world, VoiceOrder::Colonize, { colonization->mShipId } );
            for( const Answer& answer : others )
            {
                if( answer.mShipId != colonization->mShipId && mAnswers.size() < kMaxAnswers )
                    mAnswers.push_back( answer );
            }
            return;
        }
        const auto replace = [ & ]( VoiceOrder order, const std::vector<std::uint32_t>& shipIds ) {
            mAnswers.clear();
            addAnswers( world, order, shipIds );
        };
        if( const auto* move = std::get_if<MoveShips>( &command ) )
            replace( VoiceOrder::Move, move->mShipIds );
        else if( const auto* ship = std::get_if<AttackShip>( &command ) )
            replace( VoiceOrder::Attack, ship->mShipIds );
        else if( const auto* planet = std::get_if<AttackPlanet>( &command ) )
            replace( VoiceOrder::Attack, planet->mShipIds );
        else if( const auto* building = std::get_if<AttackBuilding>( &command ) )
            replace( VoiceOrder::Attack, building->mShipIds );
    }

    void ShipVoices::begin( double seconds )
    {
        mWaitSeconds = std::max( seconds - kOverlapSeconds, 0.0 );
    }

    void ShipVoices::clear()
    {
        mAnswers.clear();
    }

    int ShipVoices::nextLine( ShipType type, VoiceOrder order )
    {
        std::vector<int>& lines = mLines[ { type, order } ];
        if( lines.empty() )
        {
            lines.resize( static_cast<std::size_t>( lineCount( type, order ) ) );
            std::iota( lines.begin(), lines.end(), 0 );
            std::ranges::shuffle( lines, mRandom );
        }
        const int line = lines.back();
        lines.pop_back();
        return line;
    }

    std::optional<VoiceLine> ShipVoices::update( double deltaSeconds )
    {
        mWaitSeconds = std::max( mWaitSeconds - deltaSeconds, 0.0 );
        if( mAnswers.empty() || mWaitSeconds > 0.0 )
            return std::nullopt;
        const VoiceLine line = mAnswers.front().mLine;
        mAnswers.pop_front();
        return line;
    }

} // namespace gm
