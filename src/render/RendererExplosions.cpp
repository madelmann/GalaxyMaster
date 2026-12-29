// library includes
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// project includes
#include "render/Explosions.hpp"
#include "render/Renderer.hpp"

namespace gm
{
    namespace
    {

        constexpr float kFullTurn = 6.28318530718F;

        // The same number between 0 and 1 for the same explosion and index.
        float randomShare( std::uint32_t seed, std::uint32_t index )
        {
            std::uint32_t value = seed + index * 0x9E3779B9U;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            value               = ( value ^ ( value >> 16U ) ) * 0x45D9F3BU;
            return static_cast<float>( ( value ^ ( value >> 16U ) ) & 0xFFFFU ) / 65535.0F;
        }

    } // namespace

    void Renderer::drawExplosions( const GameContext& context )
    {
        constexpr std::uint32_t kSmokeClouds = 7;
        constexpr std::uint32_t kFireballs   = 11;
        constexpr std::uint32_t kSparks      = 14;
        constexpr double        kMinRadius   = 7.0; // Pixels, so that it can be seen from the galaxy view.
        const Camera&           camera       = context.mPresentation.mCamera;
        for( const Explosion& explosion : context.mPresentation.mExplosions )
        {
            const Vec2       screen = camera.worldToScreen( explosion.mPosition );
            const SDL_FPoint centre{ static_cast<float>( screen.mX ), static_cast<float>( screen.mY ) };
            const float      radius = static_cast<float>( std::max( explosion.mRadius * camera.mZoom, kMinRadius ) );
            const float      time   = static_cast<float>( std::clamp( explosion.mAge / kExplosionSeconds, 0.0, 1.0 ) );
            // Everything bursts out quickly and then slows down.
            const float spread = 1.0F - ( 1.0F - time ) * ( 1.0F - time ) * ( 1.0F - time );
            const auto  cloud  = [ & ]( std::uint32_t index, float distance ) {
                const float angle = randomShare( explosion.mSeed, index ) * kFullTurn;
                const float reach = radius * distance * spread * ( 0.3F + 0.7F * randomShare( explosion.mSeed, index + 100 ) );
                return SDL_FPoint{ centre.x + std::cos( angle ) * reach, centre.y + std::sin( angle ) * reach };
            };

            const float smoke = 0.55F * std::min( time * 5.0F, 1.0F ) * ( 1.0F - time );
            for( std::uint32_t i = 0; i < kSmokeClouds; ++i )
            {
                SDL_FPoint position = cloud( 200 + i, 1.1F );
                position.y -= radius * 0.5F * time;
                drawGlow( position, radius * ( 0.5F + 0.6F * spread ), { 0.09F, 0.08F, 0.08F, smoke }, SDL_BLENDMODE_BLEND );
            }
            // From yellow over orange to a dark red.
            const float heat = std::max( 1.0F - time * 1.4F, 0.0F );
            for( std::uint32_t i = 0; i < kFireballs; ++i )
            {
                const float size = radius * ( 0.35F + 0.45F * randomShare( explosion.mSeed, 300 + i ) ) * ( 0.5F + spread * 0.7F );
                drawGlow( cloud( 400 + i, 1.0F ), size, { 1.0F, 0.2F + 0.6F * heat * heat, 0.05F + 0.3F * heat * heat * heat, heat * 0.8F },
                          SDL_BLENDMODE_ADD );
            }
            const float flash = std::max( 1.0F - time * 5.0F, 0.0F );
            drawGlow( centre, radius * 2.0F, { 1.0F, 0.95F, 0.8F, flash }, SDL_BLENDMODE_ADD );

            SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_ADD );
            SDL_SetRenderDrawColorFloat( mRenderer, 1.0F, 0.75F, 0.35F, heat );
            for( std::uint32_t i = 0; i < kSparks; ++i )
            {
                const float angle = kFullTurn * ( static_cast<float>( i ) + randomShare( explosion.mSeed, 500 + i ) ) / kSparks;
                const float reach = radius * spread * ( 1.2F + 1.0F * randomShare( explosion.mSeed, 600 + i ) );
                const float tail  = reach * ( 0.75F + 0.2F * time );
                SDL_RenderLine( mRenderer, centre.x + std::cos( angle ) * tail, centre.y + std::sin( angle ) * tail,
                                centre.x + std::cos( angle ) * reach, centre.y + std::sin( angle ) * reach );
            }
            SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
        }
    }

    void Renderer::drawGlow( const SDL_FPoint& centre, float radius, const SDL_FColor& color, SDL_BlendMode blendMode )
    {
        constexpr int kSegments = 24;
        if( color.a <= 0.0F )
            return;
        const auto rim = [ & ]( int segment ) {
            const float angle = static_cast<float>( segment ) * kFullTurn / static_cast<float>( kSegments );
            return SDL_FPoint{ centre.x + std::cos( angle ) * radius, centre.y + std::sin( angle ) * radius };
        };
        const SDL_FColor                      edge{ color.r, color.g, color.b, 0.0F };
        std::array<SDL_Vertex, kSegments * 3> triangles{};
        for( int i = 0; i < kSegments; ++i )
        {
            const auto first       = static_cast<std::size_t>( i ) * 3;
            triangles[ first ]     = { centre, color, {} };
            triangles[ first + 1 ] = { rim( i ), edge, {} };
            triangles[ first + 2 ] = { rim( i + 1 ), edge, {} };
        }
        SDL_SetRenderDrawBlendMode( mRenderer, blendMode );
        SDL_RenderGeometry( mRenderer, nullptr, triangles.data(), static_cast<int>( triangles.size() ), nullptr, 0 );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

} // namespace gm
