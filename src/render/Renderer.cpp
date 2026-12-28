// library includes
#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

// project includes
#include "render/Renderer.hpp"

namespace gm
{
    namespace
    {

        constexpr double kBuildingFadeStartDiameter  = 360.0;
        constexpr double kBuildingFadeStartZoom      = kBuildingFadeStartDiameter / kHomeworldDiameterWorldUnits;
        constexpr double kBuildingFullZoom           = 480.0 / kHomeworldDiameterWorldUnits;
        constexpr double kSurfaceTransitionStartZoom = kBuildingFadeStartDiameter / kHomeworldDiameterWorldUnits;
        constexpr int    kPlanetSurfaceAtlasGridSize = 12;

        // Cuts the part outside a disc off a rectangle. The disc is a polygon with
        // fixed corners, so neighbouring tiles meet exactly along the rim.
        std::vector<SDL_FPoint> clippedToDisc( const SDL_FRect& rect, const Vec2& center, double radius )
        {
            constexpr int           kSegments     = 256;
            constexpr double        kSegmentAngle = 2.0 * std::numbers::pi / kSegments;
            std::vector<SDL_FPoint> polygon{
                { rect.x, rect.y }, { rect.x + rect.w, rect.y }, { rect.x + rect.w, rect.y + rect.h }, { rect.x, rect.y + rect.h }
            };

            // Only the sides of the disc that lie in the rectangle's direction matter.
            const double middleX = rect.x + rect.w * 0.5 - center.mX;
            const double middleY = rect.y + rect.h * 0.5 - center.mY;
            const double middle  = std::atan2( middleY, middleX );
            double       spread  = 0.0;
            for( const SDL_FPoint& corner : polygon )
            {
                const double angle = std::atan2( corner.y - center.mY, corner.x - center.mX );
                spread             = std::max( spread, std::abs( std::remainder( angle - middle, 2.0 * std::numbers::pi ) ) );
            }
            if( std::abs( middleX ) <= rect.w * 0.5 && std::abs( middleY ) <= rect.h * 0.5 )
                spread = std::numbers::pi;

            const int first = static_cast<int>( std::floor( ( middle - spread ) / kSegmentAngle ) );
            const int last  = static_cast<int>( std::floor( ( middle + spread ) / kSegmentAngle ) );
            // Distance of each side from the centre.
            const double inner = radius * std::cos( kSegmentAngle * 0.5 );
            for( int segment = first; segment <= last && !polygon.empty(); ++segment )
            {
                const double normal  = ( segment + 0.5 ) * kSegmentAngle;
                const double normalX = std::cos( normal );
                const double normalY = std::sin( normal );
                const auto   outside = [ & ]( const SDL_FPoint& point ) {
                    return ( point.x - center.mX ) * normalX + ( point.y - center.mY ) * normalY - inner;
                };
                std::vector<SDL_FPoint> kept;
                for( std::size_t i = 0; i < polygon.size(); ++i )
                {
                    const SDL_FPoint& from     = polygon[ i ];
                    const SDL_FPoint& to       = polygon[ ( i + 1 ) % polygon.size() ];
                    const double      fromSide = outside( from );
                    const double      toSide   = outside( to );
                    if( fromSide <= 0.0 )
                        kept.push_back( from );
                    if( ( fromSide < 0.0 && toSide > 0.0 ) || ( fromSide > 0.0 && toSide < 0.0 ) )
                    {
                        const float share = static_cast<float>( fromSide / ( fromSide - toSide ) );
                        kept.push_back( { from.x + ( to.x - from.x ) * share, from.y + ( to.y - from.y ) * share } );
                    }
                }
                polygon = std::move( kept );
            }
            return polygon;
        }

    } // namespace

    SDL_Texture* Renderer::buildingImage( BuildingType type ) const
    {
        const auto it = mBuildingImages.find( type );
        return it == mBuildingImages.end() ? nullptr : it->second;
    }

    void Renderer::draw( const GameContext& context )
    {
        SDL_SetRenderDrawColor( mRenderer, 5, 8, 20, 255 );
        SDL_RenderClear( mRenderer );
        SDL_SetRenderScale( mRenderer, mScale, mScale );

        drawStars( context.mPresentation.mCamera );
        drawGalaxyAndPlanets( context );
        drawPlanetSelection( context );
        drawPlacementPreview( context );
        drawBuildings( context );
        drawBuildingSelection( context );
        drawShips( context );
        drawPlanetOverviews( context );
        drawInterface( context );
        SDL_RenderPresent( mRenderer );
    }

    void Renderer::drawBuildingInstance( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building,
                                         const Camera& camera, float buildingScreenSize, float opacity, SDL_Texture* texture,
                                         std::optional<std::array<float, 3>> colorMod ) const
    {
        if( !texture || building.mVisualWidthTiles <= 0.0F || building.mVisualHeightTiles <= 0.0F )
        {
            return;
        }
        const double tileWorldSize  = planet.mRadius * 2.0 / static_cast<double>( planetMap.mSize );
        const double buildingWorldX = planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY ).mX
                                      + building.mVisualPivotOffsetXTiles * tileWorldSize;
        const double buildingWorldY = planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY ).mY
                                      + building.mVisualPivotOffsetYTiles * tileWorldSize;
        const Vec2      screen         = camera.worldToScreen( { buildingWorldX, buildingWorldY } );
        const float     buildingWidth  = buildingScreenSize * building.mVisualWidthTiles;
        const float     buildingHeight = buildingScreenSize * building.mVisualHeightTiles;
        const SDL_FRect destination{ static_cast<float>( screen.mX ) - buildingWidth * 0.5F,
                                     static_cast<float>( screen.mY ) - buildingHeight * 0.5F, buildingWidth, buildingHeight };

        if( colorMod )
        {
            SDL_SetTextureColorModFloat( texture, ( *colorMod )[ 0 ], ( *colorMod )[ 1 ], ( *colorMod )[ 2 ] );
        }
        SDL_SetTextureAlphaModFloat( texture, opacity );
        SDL_RenderTexture( mRenderer, texture, nullptr, &destination );
        SDL_SetTextureColorModFloat( texture, 1.0F, 1.0F, 1.0F );
        SDL_SetTextureAlphaModFloat( texture, 1.0F );
    }

    void Renderer::drawBuildings( const GameContext& context )
    {
        const Faction&                          localFaction = context.mWorld.localFaction();
        const std::unordered_set<std::uint32_t> discovered( localFaction.mDiscoveredPlanetIds.begin(),
                                                            localFaction.mDiscoveredPlanetIds.end() );
        for( const Planet& planet : context.mWorld.mGalaxy.planets() )
        {
            if( !discovered.contains( planet.mId ) )
                continue;
            const auto mapIt       = context.mWorld.mPlanetMaps.find( planet.mId );
            const auto buildingsIt = context.mWorld.mBuildings.find( planet.mId );
            if( mapIt == context.mWorld.mPlanetMaps.end() )
                continue;
            const PlanetMap& planetMap = mapIt->second;
            if( planetMap.mSize < 1 || planetMap.mSize > kMaxPlanetMapSize )
                continue;

            if( context.mPresentation.mCamera.mZoom <= kBuildingFadeStartZoom )
                continue;
            const float buildingOpacity    = static_cast<float>( std::clamp(
            ( context.mPresentation.mCamera.mZoom - kBuildingFadeStartZoom ) / ( kBuildingFullZoom - kBuildingFadeStartZoom ), 0.0, 1.0 ) );
            const float buildingScreenSize = static_cast<float>( ( planet.mRadius * 2.0 / planetMap.mSize )
                                                                 * context.mPresentation.mCamera.mZoom );
            // Marks the building that a click would demolish.
            const std::optional<DemolitionTarget>& target = context.mInterface.mDemolitionTarget;
            const auto demolitionTint = [ & ]( const BuildingInstance& building ) -> std::optional<std::array<float, 3>> {
                if( !target || target->mBuildingId != building.mId || building.mType == BuildingType::CommandCenter )
                    return std::nullopt;
                return std::array<float, 3>{ 1.0F, 0.3F, 0.3F };
            };
            // Unowned planets have no buildings yet but can show a colony preview.
            if( buildingsIt != context.mWorld.mBuildings.end() )
            {
                for( const BuildingInstance& building : buildingsIt->second )
                {
                    drawBuildingInstance( planet, planetMap, building, context.mPresentation.mCamera, buildingScreenSize, buildingOpacity,
                                          buildingImage( building.mType ), demolitionTint( building ) );
                }
            }

            const auto constructionIt = context.mWorld.mConstructionQueues.find( planet.mId );
            if( constructionIt != context.mWorld.mConstructionQueues.end() )
            {
                for( const ConstructionOrder& order : constructionIt->second )
                {
                    const BuildingInstance& building = order.mBuilding;
                    if( order.mFactionId != context.mWorld.mLocalFactionId )
                    {
                        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
                        SDL_SetRenderDrawColor( mRenderer, 120, 120, 120, 90 );
                        for( const TileOffset& offset : building.mFootprint )
                        {
                            const int  tileX      = building.mTileX + offset.mX;
                            const int  tileY      = building.mTileY + offset.mY;
                            const Vec2 tileScreen = context.mPresentation.mCamera.worldToScreen(
                            planetMapTileCenter( planet, planetMap, tileX, tileY ) );
                            const float     tileScreenSize = static_cast<float>( ( planet.mRadius * 2.0 / planetMap.mSize )
                                                                                 * context.mPresentation.mCamera.mZoom );
                            const SDL_FRect tileRect{ static_cast<float>( tileScreen.mX - tileScreenSize * 0.5F ),
                                                      static_cast<float>( tileScreen.mY - tileScreenSize * 0.5F ), tileScreenSize,
                                                      tileScreenSize };
                            SDL_RenderFillRect( mRenderer, &tileRect );
                        }
                        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
                    }
                    else
                    {
                        // Waiting orders are fainter than the one being built.
                        const bool  inProgress = &order == &constructionIt->second.front();
                        const float opacity    = inProgress ? 0.72F : 0.45F;
                        drawBuildingInstance( planet, planetMap, building, context.mPresentation.mCamera, buildingScreenSize,
                                              buildingOpacity * opacity, buildingImage( building.mType ),
                                              demolitionTint( building ).value_or( std::array<float, 3>{ 0.55F, 0.55F, 0.55F } ) );
                        if( inProgress )
                        {
                            drawConstructionProgress( planet, planetMap, order, context.mPresentation.mCamera, buildingScreenSize,
                                                      buildingOpacity );
                        }
                    }
                }
            }
            if( context.mPlacementPreview && context.mPlacementPreview->mCanPlace && context.mPlacementPreview->mPlanetId == planet.mId )
            {
                drawBuildingInstance( planet, planetMap, context.mPlacementPreview->mBuilding, context.mPresentation.mCamera,
                                      buildingScreenSize, buildingOpacity, buildingImage( context.mPlacementPreview->mType ), std::nullopt );
            }
        }
    }

    void Renderer::drawCircle( float x, float y, float radius )
    {
        constexpr int segments  = 48;
        float         previousX = x + radius;
        float         previousY = y;
        for( int i = 1; i <= segments; ++i )
        {
            const float angle = static_cast<float>( i ) * 6.28318530718F / static_cast<float>( segments );
            const float nextX = x + std::cos( angle ) * radius;
            const float nextY = y + std::sin( angle ) * radius;
            SDL_RenderLine( mRenderer, previousX, previousY, nextX, nextY );
            previousX = nextX;
            previousY = nextY;
        }
    }

    void Renderer::drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, const ConstructionOrder& order,
                                             const Camera& camera, float tileScreenSize, float opacity )
    {
        const BuildingInstance& building = order.mBuilding;
        const Vec2              pivot = camera.worldToScreen( planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY ) );
        const float             centerX  = static_cast<float>( pivot.mX ) + building.mVisualPivotOffsetXTiles * tileScreenSize;
        const float             centerY  = static_cast<float>( pivot.mY ) + building.mVisualPivotOffsetYTiles * tileScreenSize;
        const float             width    = building.mVisualWidthTiles * tileScreenSize * 0.8F;
        const float             height   = std::clamp( tileScreenSize * 0.25F, 5.0F, 12.0F );
        const float             progress = order.mRequiredIndustry > 0
                                           ? static_cast<float>( std::clamp( order.mAccumulatedIndustry / order.mRequiredIndustry, 0.0, 1.0 ) )
                                           : 1.0F;

        const SDL_FRect frame{ std::round( centerX - width * 0.5F ), std::round( centerY - height * 0.5F ), std::round( width ),
                               std::round( height ) };
        const SDL_FRect fill{ frame.x + 1.0F, frame.y + 1.0F, ( frame.w - 2.0F ) * progress, frame.h - 2.0F };
        const Uint8     alpha = static_cast<Uint8>( opacity * 255.0F );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_SetRenderDrawColor( mRenderer, 10, 12, 30, alpha );
        SDL_RenderFillRect( mRenderer, &frame );
        SDL_SetRenderDrawColor( mRenderer, 40, 200, 60, alpha );
        SDL_RenderFillRect( mRenderer, &fill );
        SDL_SetRenderDrawColor( mRenderer, 235, 238, 245, alpha );
        SDL_RenderRect( mRenderer, &frame );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

    void Renderer::drawGalaxyAndPlanets( const GameContext& context )
    {
        const Galaxy&                           galaxy       = context.mWorld.mGalaxy;
        const Camera&                           camera       = context.mPresentation.mCamera;
        const Faction&                          localFaction = context.mWorld.localFaction();
        const std::unordered_set<std::uint32_t> discovered( localFaction.mDiscoveredPlanetIds.begin(),
                                                            localFaction.mDiscoveredPlanetIds.end() );
        for( const Planet& planet : galaxy.planets() )
        {
            if( !discovered.contains( planet.mId ) )
                continue;
            const Vec2        screen          = camera.worldToScreen( planet.mPosition );
            const double      diameter        = planet.mRadius * 2.0 * camera.mZoom;
            const auto        mapIt           = context.mWorld.mPlanetMaps.find( planet.mId );
            const PlanetMap*  planetMap       = mapIt == context.mWorld.mPlanetMaps.end() ? nullptr : &mapIt->second;
            const std::size_t imageIndex      = static_cast<std::size_t>( planet.mType );
            SDL_Texture*      planetImage     = mPlanetImages[ imageIndex ];
            const double      imageAspect     = mPlanetImageAspect[ imageIndex ];
            const float       imageHalfWidth  = static_cast<float>( std::max( diameter * imageAspect, 8.0 ) * 0.5 );
            const float       imageHalfHeight = static_cast<float>( std::max( diameter, 8.0 ) * 0.5 );
            if( screen.mX < -imageHalfWidth - 5 || screen.mY < -imageHalfHeight - 5 || screen.mX > camera.mScreenWidth + imageHalfWidth + 5
                || screen.mY > camera.mScreenHeight + imageHalfHeight + 5 )
                continue;

            const float     imageWidth  = std::max( static_cast<float>( diameter * imageAspect ), 8.0F );
            const float     imageHeight = std::max( static_cast<float>( diameter ), 8.0F );
            const SDL_FRect imageRect{ static_cast<float>( screen.mX ) - imageWidth * 0.5F,
                                       static_cast<float>( screen.mY ) - imageHeight * 0.5F, imageWidth, imageHeight };

            if( planetMap && camera.mZoom < kZoomLevel2 )
            {
                const float tileOpacity = static_cast<float>(
                std::clamp( ( camera.mZoom - kSurfaceTransitionStartZoom ) / ( kZoomLevel2 - kSurfaceTransitionStartZoom ), 0.0, 1.0 ) );
                // Fade both representations with the same progress so coast tiles
                // cannot appear ahead of the rest of the planetary surface.
                const float imageOpacity = 1.0F - tileOpacity;
                if( imageOpacity > 0.0F )
                {
                    SDL_SetTextureAlphaModFloat( planetImage, imageOpacity );
                    SDL_RenderTexture( mRenderer, planetImage, nullptr, &imageRect );
                }
                SDL_SetTextureAlphaModFloat( planetImage, 1.0F );
                // Do not submit surface tiles while fully in the planet-image view.
                // Some backends still show keyed edge pixels when a texture is
                // submitted with zero alpha, which leaks coast fragments in galaxy view.
                if( tileOpacity > 0.0F )
                {
                    drawPlanetSurface( planet, *planetMap, camera, tileOpacity );
                }
                continue;
            }

            if( planetMap )
            {
                drawPlanetSurface( planet, *planetMap, camera, 1.0F );
                continue;
            }

            SDL_RenderTexture( mRenderer, planetImage, nullptr, &imageRect );
        }
    }

    void Renderer::drawLine( const Vec2& a, const Vec2& b )
    {
        SDL_RenderLine( mRenderer, static_cast<float>( a.mX ), static_cast<float>( a.mY ), static_cast<float>( b.mX ),
                        static_cast<float>( b.mY ) );
    }

    void Renderer::drawPlacementPreview( const GameContext& context )
    {
        if( !context.mPlacementPreview )
            return;
        const PlacementPreview& placementPreview = *context.mPlacementPreview;
        const Planet*           previewPlanet    = context.mWorld.findPlanet( placementPreview.mPlanetId );
        if( !previewPlanet )
            return;
        const auto previewMapIt = context.mWorld.mPlanetMaps.find( previewPlanet->mId );
        if( previewMapIt == context.mWorld.mPlanetMaps.end() )
            return;
        const PlanetMap& previewMap = previewMapIt->second;
        if( previewMap.mSize < 1 || previewMap.mSize > kMaxPlanetMapSize )
            return;

        const double tileWorldSize  = ( previewPlanet->mRadius * 2.0 ) / previewMap.mSize;
        const float  tileScreenSize = static_cast<float>( tileWorldSize * context.mPresentation.mCamera.mZoom );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        const SDL_Color placementColor = placementPreview.mCanPlace ? SDL_Color{ 45, 230, 90, 112 } : SDL_Color{ 245, 45, 45, 140 };
        SDL_SetRenderDrawColor( mRenderer, placementColor.r, placementColor.g, placementColor.b, placementColor.a );
        for( const TileOffset& offset : placementPreview.mBuilding.mFootprint )
        {
            const int  tileX  = placementPreview.mBuilding.mTileX + offset.mX;
            const int  tileY  = placementPreview.mBuilding.mTileY + offset.mY;
            const Vec2 screen = context.mPresentation.mCamera.worldToScreen(
            { previewPlanet->mPosition.mX - previewPlanet->mRadius + tileX * tileWorldSize,
              previewPlanet->mPosition.mY - previewPlanet->mRadius + tileY * tileWorldSize } );
            const SDL_FRect tileRect{ static_cast<float>( screen.mX ), static_cast<float>( screen.mY ), tileScreenSize, tileScreenSize };
            SDL_RenderFillRect( mRenderer, &tileRect );
        }
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

    void Renderer::drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity )
    {
        if( map.mSize < 1 || map.mSize > kMaxPlanetMapSize )
            return;
        float tintRed   = 1.0F;
        float tintGreen = 1.0F;
        float tintBlue  = 1.0F;
        switch( planet.mType )
        {
            case PlanetType::Thea: break;
            case PlanetType::Desert:
                tintRed   = 1.0F;
                tintGreen = 0.88F;
                tintBlue  = 0.68F;
                break;
            case PlanetType::Vulcanic:
                tintRed   = 1.0F;
                tintGreen = 0.58F;
                tintBlue  = 0.43F;
                break;
            case PlanetType::Ice:
                tintRed   = 0.70F;
                tintGreen = 0.87F;
                tintBlue  = 1.0F;
                break;
        }
        // The source grid fits inside the planet's compact world-space diameter.
        const double tileWorldSize = ( planet.mRadius * 2.0 ) / static_cast<double>( map.mSize );
        const Vec2   origin        = camera.worldToScreen( { planet.mPosition.mX - planet.mRadius, planet.mPosition.mY - planet.mRadius } );
        // Neighbouring tiles share the same whole-pixel edge. Rounding position and
        // size separately leaves seams on some render backends.
        const auto tileEdge = [ & ]( double start, int index ) {
            return static_cast<float>( std::round( start + index * tileWorldSize * camera.mZoom ) );
        };

        constexpr float  kAtlasSide = static_cast<float>( kPlanetSurfaceAtlasGridSize * kPlanetTileGraphicSize );
        const Vec2       center     = camera.worldToScreen( planet.mPosition );
        const double     radius     = planet.mRadius * camera.mZoom;
        const SDL_FColor tint{ tintRed, tintGreen, tintBlue, opacity };

        SDL_SetTextureColorModFloat( mPlanetSurfaceAtlas, tintRed, tintGreen, tintBlue );
        SDL_SetTextureAlphaModFloat( mPlanetSurfaceAtlas, opacity );
        for( int y = 0; y < map.mSize; ++y )
        {
            const float top    = tileEdge( origin.mY, y );
            const float bottom = tileEdge( origin.mY, y + 1 );
            if( top > camera.mScreenHeight || bottom < 0.0F )
                continue;
            for( int x = 0; x < map.mSize; ++x )
            {
                const PlanetMapTile& tile  = map.at( x, y );
                const float          left  = tileEdge( origin.mX, x );
                const float          right = tileEdge( origin.mX, x + 1 );
                if( left > camera.mScreenWidth || right < 0.0F )
                    continue;

                const SDL_FRect   destination{ left, top, right - left, bottom - top };
                const std::size_t atlasIndex = tile.mSurfaceTileIndex < kPlanetSurfaceAtlasGridSize * kPlanetSurfaceAtlasGridSize
                                               ? tile.mSurfaceTileIndex
                                               : 0;
                const SDL_FRect   source{ static_cast<float>( ( atlasIndex % kPlanetSurfaceAtlasGridSize ) * kPlanetTileGraphicSize ),
                                        static_cast<float>( ( atlasIndex / kPlanetSurfaceAtlasGridSize ) * kPlanetTileGraphicSize ),
                                        static_cast<float>( kPlanetTileGraphicSize ), static_cast<float>( kPlanetTileGraphicSize ) };

                // The farthest corner decides whether the rim crosses this tile.
                const double farX = std::max( std::abs( left - center.mX ), std::abs( right - center.mX ) );
                const double farY = std::max( std::abs( top - center.mY ), std::abs( bottom - center.mY ) );
                if( std::hypot( farX, farY ) <= radius )
                {
                    SDL_RenderTexture( mRenderer, mPlanetSurfaceAtlas, &source, &destination );
                    continue;
                }
                const std::vector<SDL_FPoint> polygon = clippedToDisc( destination, center, radius );
                if( polygon.size() < 3 )
                    continue;
                std::vector<SDL_Vertex> vertices;
                for( const SDL_FPoint& point : polygon )
                {
                    const SDL_FPoint texturePoint{ ( source.x + ( point.x - left ) / destination.w * source.w ) / kAtlasSide,
                                                   ( source.y + ( point.y - top ) / destination.h * source.h ) / kAtlasSide };
                    vertices.push_back( { point, tint, texturePoint } );
                }
                std::vector<int> indices;
                for( int i = 2; i < static_cast<int>( vertices.size() ); ++i )
                    indices.insert( indices.end(), { 0, i - 1, i } );
                SDL_RenderGeometry( mRenderer, mPlanetSurfaceAtlas, vertices.data(), static_cast<int>( vertices.size() ), indices.data(),
                                    static_cast<int>( indices.size() ) );
            }
        }
        SDL_SetTextureAlphaModFloat( mPlanetSurfaceAtlas, 1.0F );
        SDL_SetTextureColorModFloat( mPlanetSurfaceAtlas, 1.0F, 1.0F, 1.0F );
    }

    void Renderer::drawShips( const GameContext& context )
    {
        const Camera& camera = context.mPresentation.mCamera;
        for( const auto& [ shipId, ship ] : context.mWorld.mShips )
        {
            (void)shipId;
            const Vec2 screen = camera.worldToScreen( ship.mPosition );
            if( screen.mX < -20.0F || screen.mY < -20.0F || screen.mX > camera.mScreenWidth + 20.0F
                || screen.mY > camera.mScreenHeight + 20.0F )
                continue;

            if( ship.mHasDestination )
            {
                const Vec2 destinationScreen = camera.worldToScreen( ship.mDestination );
                SDL_SetRenderDrawColor( mRenderer, 100, 190, 240, 255 );
                drawLine( screen, destinationScreen );
                drawCircle( static_cast<float>( destinationScreen.mX ), static_cast<float>( destinationScreen.mY ), 5.0F );
            }

            SDL_SetRenderDrawColor( mRenderer, 240, 240, 245, 255 );
            const float sx = static_cast<float>( screen.mX );
            const float sy = static_cast<float>( screen.mY );
            const float r  = std::max( 7.0F, static_cast<float>( ship.mRadius * camera.mZoom ) );
            SDL_RenderLine( mRenderer, sx, sy - r, sx - r * 0.72F, sy + r * 0.75F );
            SDL_RenderLine( mRenderer, sx - r * 0.72F, sy + r * 0.75F, sx + r * 0.72F, sy + r * 0.75F );
            SDL_RenderLine( mRenderer, sx + r * 0.72F, sy + r * 0.75F, sx, sy - r );
        }
    }

    void Renderer::drawStars( const Camera& camera )
    {
        SDL_SetRenderDrawColor( mRenderer, 45, 54, 75, 255 );
        for( int x = 0; x < camera.mScreenWidth; x += 97 )
        {
            for( int y = 0; y < camera.mScreenHeight; y += 113 )
            {
                SDL_RenderPoint( mRenderer, static_cast<float>( ( x * 37 + y * 13 ) % camera.mScreenWidth ),
                                 static_cast<float>( ( y * 19 + x * 7 ) % camera.mScreenHeight ) );
            }
        }
    }

    bool Renderer::initialize( SDL_Window* window )
    {
        mRenderer = SDL_CreateRenderer( window, nullptr );
        if( !mRenderer )
        {
            SDL_Log( "SDL_CreateRenderer failed: %s", SDL_GetError() );
            return false;
        }
        SDL_SetRenderVSync( mRenderer, 1 );
        return loadPlanetSurfaceAtlas() && loadPlanetImages() && loadBuildingImage() && loadInterface();
    }

    bool Renderer::loadBuildingImage()
    {
        struct BuildingAsset
        {
            BuildingType     mType;
            std::string_view mPath;
            Uint32           mKeyRed;
            Uint32           mKeyGreen;
            Uint32           mKeyBlue;
        };
        const std::array<BuildingAsset, 9> buildingAssets{ {
        { BuildingType::CommandCenter, "data/Buildings/commandcentre.bmp", 111, 67, 44 },
        { BuildingType::DrillingTower, "data/Buildings/drillingtower.bmp", 204, 204, 204 },
        { BuildingType::IronMine, "data/Buildings/ironmine.bmp", 204, 204, 204 },
        { BuildingType::Barracks, "data/Buildings/barracks.bmp", 125, 117, 94 },
        { BuildingType::Repair, "data/Buildings/repairstation.bmp", 124, 118, 94 },
        { BuildingType::Starport, "data/Buildings/starport.bmp", 255, 255, 255 },
        { BuildingType::Windtrap, "data/Buildings/windtrap.bmp", 255, 255, 255 },
        { BuildingType::Laboratory, "data/Buildings/hitech.bmp", 255, 0, 255 },
        { BuildingType::TradingPost, "data/Buildings/outpost.bmp", 255, 255, 255 },
        } };

        for( const BuildingAsset& asset : buildingAssets )
        {
            SDL_Surface* surface = SDL_LoadBMP( asset.mPath.data() );
            if( !surface )
            {
                SDL_Log( "Could not load building image %s: %s", asset.mPath.data(), SDL_GetError() );
                return false;
            }
            const Uint32 transparent = SDL_MapSurfaceRGB( surface, asset.mKeyRed, asset.mKeyGreen, asset.mKeyBlue );
            SDL_SetSurfaceColorKey( surface, true, transparent );
            SDL_Texture* texture = SDL_CreateTextureFromSurface( mRenderer, surface );
            SDL_DestroySurface( surface );
            if( !texture )
            {
                SDL_Log( "Could not create building texture %s: %s", asset.mPath.data(), SDL_GetError() );
                return false;
            }
            SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
            mBuildingImages[ asset.mType ] = texture;
        }
        return true;
    }

    bool Renderer::loadPlanetImages()
    {
        constexpr std::array<std::string_view, 4> filenames{ "thea.bmp", "desert.bmp", "vulcan.bmp", "ice.bmp" };

        for( std::size_t index = 0; index < filenames.size(); ++index )
        {
            const std::string assetPath = "data/Planets/" + std::string( filenames[ index ] );
            SDL_Surface*      surface   = SDL_LoadBMP( assetPath.c_str() );
            if( !surface )
            {
                SDL_Log( "Could not load planet image %s: %s", assetPath.c_str(), SDL_GetError() );
                return false;
            }
            mPlanetImageAspect[ index ] = static_cast<float>( surface->w ) / static_cast<float>( surface->h );
            const Uint32 transparent    = SDL_MapSurfaceRGB( surface, 255, 0, 255 );
            SDL_SetSurfaceColorKey( surface, true, transparent );
            mPlanetImages[ index ] = SDL_CreateTextureFromSurface( mRenderer, surface );
            SDL_DestroySurface( surface );
            if( !mPlanetImages[ index ] )
            {
                SDL_Log( "Could not create texture for %s: %s", assetPath.c_str(), SDL_GetError() );
                return false;
            }
            SDL_SetTextureScaleMode( mPlanetImages[ index ], SDL_SCALEMODE_NEAREST );
        }
        return true;
    }

    bool Renderer::loadPlanetSurfaceAtlas()
    {
        constexpr std::string_view assetPath = "data/Images/Surfaces/PlanetSurfaceAtlas.bmp";
        SDL_Surface*               surface   = SDL_LoadBMP( assetPath.data() );
        if( !surface )
        {
            SDL_Log( "Could not load planet surface atlas %s: %s", assetPath.data(), SDL_GetError() );
            return false;
        }
        constexpr int kAtlasSide = kPlanetSurfaceAtlasGridSize * kPlanetTileGraphicSize;
        if( surface->w != kAtlasSide || surface->h != kAtlasSide )
        {
            SDL_Log( "Planet surface atlas has wrong dimensions" );
            SDL_DestroySurface( surface );
            return false;
        }
        const Uint32 transparent = SDL_MapSurfaceRGB( surface, 255, 0, 255 );
        SDL_SetSurfaceColorKey( surface, true, transparent );
        mPlanetSurfaceAtlas = SDL_CreateTextureFromSurface( mRenderer, surface );
        SDL_DestroySurface( surface );
        if( !mPlanetSurfaceAtlas )
        {
            SDL_Log( "Could not create planet surface atlas texture: %s", SDL_GetError() );
            return false;
        }
        SDL_SetTextureScaleMode( mPlanetSurfaceAtlas, SDL_SCALEMODE_NEAREST );
        return true;
    }

    void Renderer::setScale( int scale )
    {
        mScale = static_cast<float>( scale );
    }

    void Renderer::shutdown()
    {
        if( mPlanetSurfaceAtlas )
            SDL_DestroyTexture( mPlanetSurfaceAtlas );
        mPlanetSurfaceAtlas = nullptr;
        for( SDL_Texture*& image : mPlanetImages )
        {
            if( image )
                SDL_DestroyTexture( image );
            image = nullptr;
        }
        for( const auto& [ type, texture ] : mBuildingImages )
        {
            (void)type;
            if( texture )
                SDL_DestroyTexture( texture );
        }
        mBuildingImages.clear();
        unloadInterface();
        if( mRenderer )
            SDL_DestroyRenderer( mRenderer );
        mRenderer = nullptr;
    }

} // namespace gm
