// library includes
#include <algorithm>
#include <cmath>
#include <cstddef>

// project includes
#include "navigation/Movement.hpp"

namespace gm::navigation
{
    namespace
    {

        constexpr double kDetourAngle    = 0.13089969390; // 7.5 degrees.
        constexpr double kDetourGiveUp   = 60.0;          // Seconds without getting any closer.
        constexpr double kDetourProgress = 0.5;           // Closer by this much, a detour has paid off.
        constexpr int    kDetourTowards  = 14;            // Steps back towards the obstacle; a bit over 90 degrees.
        constexpr int    kDetourSteps    = 47;            // Almost a full turn.
        constexpr double kPushGap        = 0.01;

        // Where a ship would be after the step that is being tried.
        struct Shift
        {
            Ship*  mShip{ nullptr };
            Vec2   mPosition{};
            double mSide{ 0.0 }; // The side it steps aside to.
        };

        double distanceBetween( const Vec2& a, const Vec2& b )
        {
            return std::hypot( a.mX - b.mX, a.mY - b.mY );
        }

        Vec2 rotated( const Vec2& direction, double angle )
        {
            return { direction.mX * std::cos( angle ) - direction.mY * std::sin( angle ),
                     direction.mX * std::sin( angle ) + direction.mY * std::cos( angle ) };
        }

        // Whether the ship is next to a waiting ship that does not step aside.
        bool touchesIdleRival( const Ship& ship, double tolerance, const std::vector<Ship*>& others )
        {
            return std::any_of( others.begin(), others.end(), [ & ]( const Ship* other ) {
                return other->mFactionId != ship.mFactionId && !other->mHasDestination
                       && distanceBetween( ship.mPosition, other->mPosition ) < ship.mRadius + other->mRadius + tolerance;
            } );
        }

        // Moves the ship by this distance if there is room. Idle ships of its faction
        // are shifted sideways, just far enough to let it pass, and may shift others in
        // turn. Changes nothing if anything else is in the way.
        bool tryMove( Ship& ship, const Vec2& direction, double distance, const std::vector<Ship*>& others )
        {
            const Vec2               sideways{ -direction.mY, direction.mX };
            std::vector<Shift>       shifts{ { &ship, ship.mPosition + direction * distance, 0.0 } };
            std::vector<std::size_t> pending{ 0 };
            const std::size_t        limit = 8 * ( others.size() + 1 );
            for( std::size_t next = 0; next < pending.size(); ++next )
            {
                if( next >= limit )
                    return false;
                const Shift current = shifts[ pending[ next ] ];
                for( Ship* other : others )
                {
                    if( other == &ship || other == current.mShip )
                        continue;
                    const auto   known    = std::find_if( shifts.begin(), shifts.end(),
                                                          [ other ]( const Shift& shift ) { return shift.mShip == other; } );
                    const Vec2   position = known == shifts.end() ? other->mPosition : known->mPosition;
                    const double reach    = current.mShip->mRadius + other->mRadius;
                    const double gap      = distanceBetween( current.mPosition, position );
                    if( gap >= reach )
                        continue;
                    if( other->mFactionId != ship.mFactionId || other->mHasDestination )
                    {
                        // Ships that overlap for any reason may still move apart.
                        if( gap >= distanceBetween( current.mShip->mPosition, other->mPosition ) )
                            continue;
                        return false;
                    }
                    const Vec2   offset = position - current.mPosition;
                    const double ahead  = offset.mX * direction.mX + offset.mY * direction.mY;
                    const double beside = offset.mX * sideways.mX + offset.mY * sideways.mY;
                    const double side   = current.mSide != 0.0 ? current.mSide : beside < 0.0 ? -1.0 : 1.0;
                    const double room   = std::sqrt( ( reach + kPushGap ) * ( reach + kPushGap ) - ahead * ahead );
                    const Shift  shift{ other, current.mPosition + direction * ahead + sideways * ( side * room ), side };
                    if( known == shifts.end() )
                    {
                        pending.push_back( shifts.size() );
                        shifts.push_back( shift );
                    }
                    else
                    {
                        pending.push_back( static_cast<std::size_t>( known - shifts.begin() ) );
                        *known = shift;
                    }
                }
            }
            for( const Shift& shift : shifts )
                shift.mShip->mPosition = shift.mPosition;
            ship.mHeading = direction;
            return true;
        }

    } // namespace

    void updateShip( Ship& ship, double deltaSeconds, const std::vector<Ship*>& others )
    {
        if( !ship.mHasDestination || deltaSeconds <= 0.0 )
            return;

        const Vec2   delta     = ship.mDestination - ship.mPosition;
        const double remaining = std::hypot( delta.mX, delta.mY );
        if( remaining < 1.0e-6 )
        {
            ship.mHasDestination = false;
            ship.mDetourSide     = 0.0;
            return;
        }

        const Vec2   direction = delta * ( 1.0 / remaining );
        const double travel    = ship.mSpeed * deltaSeconds;
        // A detour follows the outline of the obstacles until the ship is closer to its
        // destination than where it began. This leads out of any pocket between them.
        // Moving ships have no lasting outline; following one could lead anywhere.
        if( ( ship.mDetourSide == 0.0 || remaining < ship.mDetourStart - kDetourProgress || !touchesIdleRival( ship, travel, others ) )
            && tryMove( ship, direction, std::min( travel, remaining ), others ) )
        {
            ship.mDetourSide = 0.0;
            if( travel >= remaining )
            {
                ship.mPosition       = ship.mDestination;
                ship.mHasDestination = false;
            }
            return;
        }

        if( ship.mDetourSide == 0.0 )
        {
            ship.mDetourStart   = remaining;
            ship.mDetourSeconds = 0.0;
            for( int step = 1; step <= kDetourSteps; ++step )
            {
                for( const double side : { 1.0, -1.0 } )
                {
                    if( !tryMove( ship, rotated( direction, side * step * kDetourAngle ), travel, others ) )
                        continue;
                    ship.mDetourSide = side;
                    return;
                }
            }
            return;
        }

        ship.mDetourSeconds += deltaSeconds;
        if( ship.mDetourSeconds > kDetourGiveUp )
        {
            ship.mDetourSide     = 0.0;
            ship.mHasDestination = false;
            return;
        }
        const Vec2 heading = ship.mHeading;
        for( int step = -kDetourTowards; step < kDetourSteps - kDetourTowards; ++step )
        {
            if( !tryMove( ship, rotated( heading, ship.mDetourSide * step * kDetourAngle ), travel, others ) )
                continue;
            // The obstacle has moved away.
            if( step == -kDetourTowards )
                ship.mDetourSide = 0.0;
            return;
        }
    }

} // namespace gm::navigation
