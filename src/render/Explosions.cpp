// library includes
#include <cmath>

// project includes
#include "core/WorldRules.hpp"
#include "render/Explosions.hpp"

namespace gm
{

    void addExplosions( std::vector<Explosion>& explosions, const std::vector<Destruction>& destructions, const WorldState& world,
                        std::uint32_t factionId )
    {
        for( const Destruction& destruction : destructions )
        {
            // The lost ship itself may have been the only one that saw it.
            if( destruction.mFactionId != factionId && !WorldRules::isInSight( world, factionId, destruction.mPosition ) )
                continue;
            const auto seed = static_cast<std::uint32_t>( std::llround( destruction.mPosition.mX * 64.0 ) * 73856093
                                                          + std::llround( destruction.mPosition.mY * 64.0 ) * 19349663 );
            explosions.push_back( { destruction.mPosition, destruction.mRadius, 0.0, seed } );
        }
    }

    void updateExplosions( std::vector<Explosion>& explosions, double deltaSeconds )
    {
        for( Explosion& explosion : explosions )
            explosion.mAge += deltaSeconds;
        std::erase_if( explosions, []( const Explosion& explosion ) { return explosion.mAge >= kExplosionSeconds; } );
    }

} // namespace gm
