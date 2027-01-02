// library includes
#include <algorithm>
#include <cmath>
#include <functional>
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

        // Even with time to spare, the next ship does not wait until the one before it has finished.
        constexpr double kOverlapSeconds = 0.1;
        // The outermost ships of a group of five are heard this far from the middle.
        constexpr float kWidth = 0.6F;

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
                mAnswers.push_back( { shipId, { { type, voiceOf( shipId, type ), order, nextLine( type, order ) } } } );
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
            const std::vector<Answer> others = std::exchange( mAnswers, {} );
            addAnswers( world, VoiceOrder::Colonize, { colonization->mShipId } );
            for( const Answer& answer : others )
            {
                if( answer.mShipId != colonization->mShipId && mAnswers.size() < kMaxAnswers )
                    mAnswers.push_back( answer );
            }
            mIsNew = true;
            return;
        }
        if( const auto* move = std::get_if<MoveShips>( &command ) )
            replaceAnswers( world, VoiceOrder::Move, move->mShipIds );
        else if( const auto* ship = std::get_if<AttackShip>( &command ) )
            replaceAnswers( world, VoiceOrder::Attack, ship->mShipIds );
        else if( const auto* planet = std::get_if<AttackPlanet>( &command ) )
            replaceAnswers( world, VoiceOrder::Attack, planet->mShipIds );
        else if( const auto* building = std::get_if<AttackBuilding>( &command ) )
            replaceAnswers( world, VoiceOrder::Attack, building->mShipIds );
    }

    void ShipVoices::clear()
    {
        mAnswers.clear();
        mIsNew = false;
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

    void ShipVoices::replaceAnswers( const WorldState& world, VoiceOrder order, const std::vector<std::uint32_t>& shipIds )
    {
        if( mBusySeconds > 0.0 && order == mLastOrder && shipIds == mLastShipIds )
            return;
        mAnswers.clear();
        addAnswers( world, order, shipIds );
        mIsNew       = !mAnswers.empty();
        mLastOrder   = order;
        mLastShipIds = shipIds;
    }

    void ShipVoices::schedule( const LengthOf& lengthOf )
    {
        struct Timed
        {
            Answer mAnswer;
            double mLength;
        };
        std::vector<Timed> timed;
        for( const Answer& answer : mAnswers )
            timed.push_back( { answer, lengthOf( answer.mRequest.mLine ) } );
        // Whoever has most to say begins, which leaves the others more room.
        std::ranges::stable_sort( timed, std::ranges::greater{}, &Timed::mLength );
        double step = kAnswerSeconds;
        for( std::size_t i = 1; i < timed.size(); ++i )
            step = std::min( step, std::max( kAnswerSeconds - timed[ i ].mLength, 0.0 ) / static_cast<double>( i ) );

        mAnswers.clear();
        mBusySeconds       = 0.0;
        double      latest = 0.0;
        const float count  = static_cast<float>( timed.size() );
        for( std::size_t i = 0; i < timed.size(); ++i )
        {
            auto& [ answer, length ] = timed[ i ];
            answer.mStartSeconds     = std::min( static_cast<double>( i ) * step, latest );
            latest                   = answer.mStartSeconds + std::max( length - kOverlapSeconds, 0.0 );
            mBusySeconds             = std::max( mBusySeconds, answer.mStartSeconds + length );
            // Together they are only a little louder than one.
            answer.mRequest.mGain = 1.0F / std::sqrt( std::sqrt( count ) );
            // From the middle alternately to both sides.
            const float side     = ( i % 2 == 0 ? 1.0F : -1.0F ) * static_cast<float>( ( i + 1 ) / 2 );
            answer.mRequest.mPan = side * kWidth / 2.0F;
            mAnswers.push_back( answer );
        }
        mIsNew = false;
    }

    std::vector<VoiceRequest> ShipVoices::update( double deltaSeconds, const LengthOf& lengthOf )
    {
        mBusySeconds = std::max( mBusySeconds - deltaSeconds, 0.0 );
        for( Answer& answer : mAnswers )
            answer.mStartSeconds -= deltaSeconds;
        if( mIsNew )
            schedule( lengthOf );
        std::vector<VoiceRequest> requests;
        for( const Answer& answer : mAnswers )
        {
            if( answer.mStartSeconds <= 0.0 )
                requests.push_back( answer.mRequest );
        }
        std::erase_if( mAnswers, []( const Answer& answer ) { return answer.mStartSeconds <= 0.0; } );
        return requests;
    }

} // namespace gm
