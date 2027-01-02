// library includes
#include <array>

// project includes
#include "audio/MusicDirector.hpp"

namespace gm
{
    namespace
    {

        constexpr std::array kCalmPieces{ MusicTrack::Elegy, MusicTrack::UnexploredSpace, MusicTrack::Pioneer2, MusicTrack::Pleiades,
                                          MusicTrack::Pioneer };
        constexpr std::array kBattlePieces{ MusicTrack::PlazmaSteel, MusicTrack::Mars, MusicTrack::Encounter };

        constexpr double kBattleFadeSeconds   = 4.0;
        constexpr double kCalmFadeSeconds     = 8.0;
        constexpr double kShortestRestSeconds = 30.0; // Less of an interrupted piece is not worth going on with.
        constexpr double kStartFadeSeconds    = 0.5;  // After silence; the pieces begin softly themselves.

        double secondsOf( MusicTrack track )
        {
            return musicFiles()[ static_cast<std::size_t>( track ) ].mSeconds;
        }

    } // namespace

    MusicDirector::MusicDirector( std::size_t firstCalmPiece )
    : mCalmPiece( firstCalmPiece % kCalmPieces.size() )
    {
    }

    std::optional<MusicChange> MusicDirector::update( MusicMood mood, double deltaSeconds )
    {
        const auto track = [ this ]( MusicMood of ) {
            return of == MusicMood::Menu ? MusicTrack::SpacedPiano
                                         : ( of == MusicMood::Battle ? kBattlePieces[ mBattlePiece ] : kCalmPieces[ mCalmPiece ] );
        };
        const auto nextPiece = [ this ]( MusicMood of ) {
            if( of == MusicMood::Battle )
                mBattlePiece = ( mBattlePiece + 1 ) % kBattlePieces.size();
            else if( of == MusicMood::Peace )
                mCalmPiece = ( mCalmPiece + 1 ) % kCalmPieces.size();
        };

        mSeconds += deltaSeconds;
        if( mood == mMood )
        {
            const double pause = mood == MusicMood::Battle ? 0.0 : kMusicPauseSeconds;
            if( mood == MusicMood::Silence || mSeconds < secondsOf( track( mood ) ) + pause )
                return std::nullopt;
            nextPiece( mood );
            mSeconds = 0.0;
            return MusicChange{ track( mood ), 0.0, kStartFadeSeconds };
        }

        if( mMood == MusicMood::Battle )
            nextPiece( MusicMood::Battle );
        else if( mMood == MusicMood::Peace )
        {
            mCalmSeconds = mSeconds;
            if( mSeconds > secondsOf( track( MusicMood::Peace ) ) - kShortestRestSeconds )
            {
                nextPiece( MusicMood::Peace );
                mCalmSeconds = 0.0;
            }
        }
        const double fade = !mMood ? kStartFadeSeconds : ( mood == MusicMood::Battle ? kBattleFadeSeconds : kCalmFadeSeconds );
        mMood             = mood;
        mSeconds          = mood == MusicMood::Peace ? mCalmSeconds : 0.0;
        if( mood == MusicMood::Silence )
            return MusicChange{ std::nullopt, 0.0, kBattleFadeSeconds };
        return MusicChange{ track( mood ), mSeconds, fade };
    }

} // namespace gm
