// library includes
#include <algorithm>

// project includes
#include "audio/MatchMood.hpp"
#include "core/Diplomacy.hpp"
#include "ui/NoticeLog.hpp"

namespace gm
{
    namespace
    {

        constexpr double kLookSeconds = 0.5;

        bool isThreatened( const WorldState& world, std::uint32_t factionId )
        {
            return seesEnemyWarships( world, factionId ) || std::ranges::any_of( world.mFactions, [ & ]( const auto& entry ) {
                       return entry.first != factionId
                              && diplomacy::standing( world, factionId, entry.first ) == diplomacy::Standing::WarDeclared;
                   } );
        }

    } // namespace

    void MatchMood::Fight::addShot( double seconds )
    {
        if( seconds - mLastShot > kFightGapSeconds )
            mStart = seconds;
        mLastShot = seconds;
        if( seconds - mStart >= kFightSeconds )
            mLastBattle = seconds;
    }

    bool MatchMood::Fight::isBattle( double seconds ) const
    {
        return seconds - mLastBattle < kBattleMemorySeconds;
    }

    MusicMood MatchMood::mood() const
    {
        if( mBuildings.isBattle( mSeconds ) )
            return MusicMood::Defence;
        if( mFleet.isBattle( mSeconds ) )
            return MusicMood::Battle;
        return mSeconds - mLastThreat < kThreatMemorySeconds ? MusicMood::Tension : MusicMood::Peace;
    }

    void MatchMood::noticeShots( const std::vector<Shot>& shots, std::uint32_t factionId )
    {
        for( const Shot& shot : shots )
        {
            if( shot.mFactionId != factionId && shot.mTargetFactionId != factionId )
                continue;
            mFleet.addShot( mSeconds );
            if( shot.mTargetFactionId == factionId && shot.mHitsBuilding )
                mBuildings.addShot( mSeconds );
        }
    }

    void MatchMood::update( const WorldState& world, std::uint32_t factionId, double deltaSeconds )
    {
        mSeconds += deltaSeconds;
        if( mSeconds < mNextLook )
            return;
        mNextLook = mSeconds + kLookSeconds;
        if( isThreatened( world, factionId ) )
            mLastThreat = mSeconds;
    }

} // namespace gm
