// library includes
#include <algorithm>

// project includes
#include "audio/MatchMood.hpp"

namespace gm
{

    MusicMood MatchMood::mood() const
    {
        return mSeconds < mBattleEnd ? MusicMood::Battle : MusicMood::Peace;
    }

    void MatchMood::noticeShots( const std::vector<Shot>& shots, std::uint32_t factionId )
    {
        const bool isInvolved = std::ranges::any_of(
        shots, [ factionId ]( const Shot& shot ) { return shot.mFactionId == factionId || shot.mTargetFactionId == factionId; } );
        if( !isInvolved )
            return;
        if( mSeconds - mLastShot > kFightGapSeconds )
            mFightStart = mSeconds;
        mLastShot = mSeconds;
        // While the battle music plays, every shot makes it last longer.
        if( mood() == MusicMood::Battle )
            mBattleEnd = std::max( mBattleEnd, mSeconds + kBattleMemorySeconds );
        else if( mSeconds - mFightStart >= kFightSeconds && mSeconds - mBattleEnd >= kMinimumPeaceSeconds )
            mBattleEnd = mSeconds + kMinimumBattleSeconds;
    }

    void MatchMood::update( double deltaSeconds )
    {
        mSeconds += deltaSeconds;
    }

} // namespace gm
