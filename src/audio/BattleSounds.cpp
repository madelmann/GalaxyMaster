// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "audio/BattleSounds.hpp"
#include "core/WorldRules.hpp"

namespace gm
{

    void BattleSounds::request( std::vector<SoundRequest>& requests, SoundEffect effect, const Vec2& position, const Camera& camera )
    {
        double&      wait  = mWaitSeconds[ static_cast<std::size_t>( effect ) ];
        SoundRequest sound = heardAt( position, camera );
        if( wait > 0.0 || sound.mGain <= 0.0F )
            return;
        wait          = kEffectGapSeconds;
        sound.mEffect = effect;
        sound.mRate   = std::uniform_real_distribution( 0.93, 1.07 )( mRandom );
        requests.push_back( sound );
    }

    std::vector<SoundRequest> BattleSounds::listen( const CombatEvents& events, const WorldState& world, std::uint32_t factionId,
                                                    const Camera& camera )
    {
        std::vector<SoundRequest> requests;
        for( const Shot& shot : events.mShots )
        {
            // The same shots are drawn.
            if( WorldRules::isInSight( world, factionId, shot.mPosition ) || WorldRules::isInSight( world, factionId, shot.mTargetPosition ) )
                request( requests, shotSound( shot ), shot.mPosition, camera );
        }
        for( const Destruction& destruction : events.mDestructions )
        {
            if( destruction.mFactionId == factionId || WorldRules::isInSight( world, factionId, destruction.mPosition ) )
                request( requests, explosionSound( destruction ), destruction.mPosition, camera );
        }
        return requests;
    }

    void BattleSounds::update( double deltaSeconds )
    {
        for( double& seconds : mWaitSeconds )
            seconds = std::max( seconds - deltaSeconds, 0.0 );
    }

    SoundEffect explosionSound( const Destruction& destruction )
    {
        if( destruction.mBuildingType )
            return *destruction.mBuildingType == BuildingType::CommandCenter ? SoundEffect::HugeExplosion : SoundEffect::LargeExplosion;
        return destruction.mRadius >= shipDefinition( ShipType::Destroyer )->mRadius ? SoundEffect::LargeExplosion
                                                                                     : SoundEffect::SmallExplosion;
    }

    SoundRequest heardAt( const Vec2& position, const Camera& camera )
    {
        constexpr double kFarGain = 0.35; // In the galaxy view.
        constexpr double kReach   = 0.5;  // How far sounds reach beyond the view, in halves of its size.
        constexpr double kWidth   = 0.7;  // No sound comes from one side only.

        const Vec2 screen = camera.worldToScreen( position );
        // -1 and 1 are the edges of the view.
        const double x       = 2.0 * screen.mX / camera.mScreenWidth - 1.0;
        const double y       = 2.0 * screen.mY / camera.mScreenHeight - 1.0;
        const double outside = std::max( { std::abs( x ) - 1.0, std::abs( y ) - 1.0, 0.0 } );
        const double nearby  = std::max( 1.0 - outside / kReach, 0.0 );
        // Every doubling of the zoom counts the same.
        const double farthest = camera.mZoomLevels.front();
        const double closest  = camera.mZoomLevels.back();
        const double share    = std::clamp( std::log( camera.mZoom / farthest ) / std::log( closest / farthest ), 0.0, 1.0 );
        return { .mGain = static_cast<float>( nearby * std::lerp( kFarGain, 1.0, share ) ),
                 .mPan  = static_cast<float>( std::clamp( x, -1.0, 1.0 ) * kWidth ) };
    }

    SoundEffect shotSound( const Shot& shot )
    {
        if( shot.mBuildingType )
        {
            switch( *shot.mBuildingType )
            {
                case BuildingType::RocketTower: return SoundEffect::RocketShot;
                case BuildingType::CannonTower: return SoundEffect::CannonShot;
                default: return SoundEffect::CommandCenterShot;
            }
        }
        switch( shot.mShipType )
        {
            case ShipType::Bomber: return SoundEffect::BomberShot;
            case ShipType::Destroyer: return SoundEffect::DestroyerShot;
            case ShipType::Battleship: return SoundEffect::BattleshipShot;
            default: return SoundEffect::FighterShot;
        }
    }

} // namespace gm
