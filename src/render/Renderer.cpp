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
#include "core/WorldRules.hpp"
#include "render/Renderer.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"

namespace gm
{
    namespace
    {

        // Zoom at which planet images start to turn into surfaces with buildings.
        double surfaceFadeStart( const Camera& camera )
        {
            constexpr double kShareOfLevel2 = 0.47;
            return std::max( camera.mZoomLevels[ 1 ] * kShareOfLevel2, camera.mZoomLevels[ 0 ] );
        }

        // Dark haze over everything the player has not explored.
        constexpr SDL_Color kFogColor{ 34, 38, 52, 255 };
        constexpr double    kShotSeconds                = 0.2;
        constexpr int       kShipHeadings               = 8; // Sprite columns, clockwise from up.
        constexpr int       kPlanetSurfaceAtlasGridSize = 12;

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

        updateFog( context.mWorld.localFaction().mExplored );
        drawStars( context.mPresentation.mCamera );
        drawGalaxyAndPlanets( context );
        drawPlacementPreview( context );
        drawBuildings( context );
        drawBuildingSelection( context );
        // Planets that are only partly explored disappear into the fog.
        drawFog( context );
        drawPlanetSelection( context );
        drawShips( context );
        drawShots( context );
        drawPlanetOverviews( context );
        drawSelectionBox( context );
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

            const double fadeStart = surfaceFadeStart( context.mPresentation.mCamera );
            // Buildings are complete well before the surface is.
            const double fadeLength = ( context.mPresentation.mCamera.mZoomLevels[ 1 ] - fadeStart ) * 0.3;
            if( context.mPresentation.mCamera.mZoom <= fadeStart )
                continue;
            const float buildingOpacity = static_cast<float>(
            std::clamp( ( context.mPresentation.mCamera.mZoom - fadeStart ) / fadeLength, 0.0, 1.0 ) );
            const float buildingScreenSize = static_cast<float>( ( planet.mRadius * 2.0 / planetMap.mSize )
                                                                 * context.mPresentation.mCamera.mZoom );
            // Marks the building that a click would demolish.
            const std::optional<DemolitionTarget>& target = context.mInterface.mDemolitionTarget;
            const auto demolitionTint = [ & ]( const BuildingInstance& building ) -> std::optional<std::array<float, 3>> {
                if( !target || target->mBuildingId != building.mId || building.mType == BuildingType::CommandCenter )
                    return std::nullopt;
                return std::array<float, 3>{ 1.0F, 0.3F, 0.3F };
            };
            // Unowned planets have no buildings yet.
            if( buildingsIt != context.mWorld.mBuildings.end() )
            {
                for( const BuildingInstance& building : buildingsIt->second )
                {
                    drawBuildingInstance( planet, planetMap, building, context.mPresentation.mCamera, buildingScreenSize, buildingOpacity,
                                          buildingImage( building.mType ), demolitionTint( building ) );
                    if( const BuildingDefinition* definition = buildingDefinition( building.mType ); definition && building.mDamage > 0.0 )
                    {
                        const Vec2 centre = context.mPresentation.mCamera.worldToScreen(
                        planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY ) );
                        const float width = building.mVisualWidthTiles * buildingScreenSize;
                        const float left  = static_cast<float>( centre.mX ) + building.mVisualPivotOffsetXTiles * buildingScreenSize
                                           - width * 0.5F;
                        const float top = static_cast<float>( centre.mY )
                                          + ( building.mVisualPivotOffsetYTiles - building.mVisualHeightTiles * 0.5F ) * buildingScreenSize;
                        drawHitPoints( definition->mHitPoints - building.mDamage, definition->mHitPoints, { left, top, width, 0.0F } );
                    }
                    // The progress of a ship shows on the Starport building it.
                    const auto shipsIt = context.mWorld.mShipQueues.find( building.mId );
                    if( building.mFactionId == context.mWorld.mLocalFactionId && shipsIt != context.mWorld.mShipQueues.end() )
                    {
                        const ShipOrder& order = shipsIt->second.front();
                        drawConstructionProgress( planet, planetMap, order.mAccumulatedIndustry / order.mRequiredIndustry, building,
                                                  context.mPresentation.mCamera, buildingScreenSize, buildingOpacity );
                    }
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
                            drawConstructionProgress( planet, planetMap, order.mAccumulatedIndustry / order.mRequiredIndustry, building,
                                                      context.mPresentation.mCamera, buildingScreenSize, buildingOpacity );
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

    void Renderer::drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, double progress,
                                             const SurfaceBuilding& building, const Camera& camera, float tileScreenSize, float opacity )
    {
        const Vec2  pivot   = camera.worldToScreen( planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY ) );
        const float centerX = static_cast<float>( pivot.mX ) + building.mVisualPivotOffsetXTiles * tileScreenSize;
        const float centerY = static_cast<float>( pivot.mY ) + building.mVisualPivotOffsetYTiles * tileScreenSize;
        const float width   = building.mVisualWidthTiles * tileScreenSize * 0.8F;
        const float height  = std::clamp( tileScreenSize * 0.25F, 5.0F, 12.0F );

        const SDL_FRect frame{ std::round( centerX - width * 0.5F ), std::round( centerY - height * 0.5F ), std::round( width ),
                               std::round( height ) };
        const SDL_FRect fill{ frame.x + 1.0F, frame.y + 1.0F, ( frame.w - 2.0F ) * static_cast<float>( std::clamp( progress, 0.0, 1.0 ) ),
                              frame.h - 2.0F };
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

    void Renderer::drawFog( const GameContext& context )
    {
        const Camera&   camera    = context.mPresentation.mCamera;
        const Vec2&     extent    = context.mWorld.mHalfExtent;
        const Vec2      upperLeft = camera.worldToScreen( { -extent.mX, -extent.mY } );
        const SDL_FRect galaxy{ static_cast<float>( upperLeft.mX ), static_cast<float>( upperLeft.mY ),
                                static_cast<float>( 2.0 * extent.mX * camera.mZoom ), static_cast<float>( 2.0 * extent.mY * camera.mZoom ) };
        // Only the visible cells are drawn. Close up, the whole texture would be tens of
        // thousands of pixels wide, which stalls SDL's software renderer.
        const ExploredMap& map      = context.mWorld.localFaction().mExplored;
        const double       cellSize = map.mCellSize * camera.mZoom;
        const auto         cellAt   = [ cellSize ]( double offset, int size ) {
            return std::clamp( static_cast<int>( std::floor( offset / cellSize ) ), 0, size );
        };
        // One more cell on each side keeps the soft transitions at the screen's edge.
        const int firstX = cellAt( -upperLeft.mX - cellSize, map.mWidth );
        const int firstY = cellAt( -upperLeft.mY - cellSize, map.mHeight );
        const int endX   = cellAt( camera.mScreenWidth - upperLeft.mX + 2.0 * cellSize, map.mWidth );
        const int endY   = cellAt( camera.mScreenHeight - upperLeft.mY + 2.0 * cellSize, map.mHeight );
        if( endX > firstX && endY > firstY )
        {
            const SDL_FRect source{ static_cast<float>( firstX ), static_cast<float>( firstY ), static_cast<float>( endX - firstX ),
                                    static_cast<float>( endY - firstY ) };
            const SDL_FRect target{ static_cast<float>( upperLeft.mX + firstX * cellSize ),
                                    static_cast<float>( upperLeft.mY + firstY * cellSize ), static_cast<float>( source.w * cellSize ),
                                    static_cast<float>( source.h * cellSize ) };
            SDL_RenderTexture( mRenderer, mFog, &source, &target );
        }

        // Beyond the galaxy the fog never lifts. These areas reach one pixel into the
        // texture, because its scaled border can leave a gap.
        const float innerLeft   = galaxy.x + 1.0F;
        const float innerTop    = galaxy.y + 1.0F;
        const float innerRight  = galaxy.x + galaxy.w - 1.0F;
        const float innerBottom = galaxy.y + galaxy.h - 1.0F;
        const float width       = static_cast<float>( camera.mScreenWidth );
        const float height      = static_cast<float>( camera.mScreenHeight );
        SDL_SetRenderDrawColor( mRenderer, kFogColor.r, kFogColor.g, kFogColor.b, kFogColor.a );
        for( const SDL_FRect& outside :
             { SDL_FRect{ 0.0F, 0.0F, width, innerTop }, SDL_FRect{ 0.0F, 0.0F, innerLeft, height },
               SDL_FRect{ 0.0F, innerBottom, width, height - innerBottom }, SDL_FRect{ innerRight, 0.0F, width - innerRight, height } } )
        {
            if( outside.w > 0.0F && outside.h > 0.0F )
                SDL_RenderFillRect( mRenderer, &outside );
        }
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

            if( planetMap && camera.mZoom < camera.mZoomLevels[ 1 ] )
            {
                const double fadeStart   = surfaceFadeStart( camera );
                const float  tileOpacity = static_cast<float>(
                std::clamp( ( camera.mZoom - fadeStart ) / ( camera.mZoomLevels[ 1 ] - fadeStart ), 0.0, 1.0 ) );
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

    // Shows how damaged a ship is; an undamaged one needs no bar.
    void Renderer::drawHitPoints( double hitPoints, double maximum, const SDL_FRect& area )
    {
        if( maximum <= 0.0 || hitPoints >= maximum )
            return;
        const float     share = static_cast<float>( std::clamp( hitPoints / maximum, 0.0, 1.0 ) );
        const SDL_FRect back{ area.x, area.y - 6.0F, area.w, 4.0F };
        const SDL_FRect bar{ back.x + 1.0F, back.y + 1.0F, ( back.w - 2.0F ) * share, 2.0F };
        SDL_SetRenderDrawColor( mRenderer, 10, 12, 30, 255 );
        SDL_RenderFillRect( mRenderer, &back );
        if( share > 0.5F )
            SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, 255 );
        else
            SDL_SetRenderDrawColor( mRenderer, 255, 95, 80, 255 );
        SDL_RenderFillRect( mRenderer, &bar );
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

    void Renderer::drawSelectionBox( const GameContext& context )
    {
        const std::optional<SelectionBox>& box    = context.mInterface.mSelectionBox;
        const Camera&                      camera = context.mPresentation.mCamera;
        if( !box || !camera.isDragged( box->mStart, box->mEnd ) )
            return;
        const Vec2      a = camera.worldToScreen( box->mStart );
        const Vec2      b = camera.worldToScreen( box->mEnd );
        const SDL_FRect area{ static_cast<float>( std::min( a.mX, b.mX ) ), static_cast<float>( std::min( a.mY, b.mY ) ),
                              static_cast<float>( std::abs( a.mX - b.mX ) ), static_cast<float>( std::abs( a.mY - b.mY ) ) };
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, 30 );
        SDL_RenderFillRect( mRenderer, &area );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
        SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, 255 );
        SDL_RenderRect( mRenderer, &area );
    }

    void Renderer::drawShips( const GameContext& context )
    {
        const Camera&                     camera   = context.mPresentation.mCamera;
        const WorldState&                 world    = context.mWorld;
        const std::vector<std::uint32_t>& selected = context.mInterface.mSelectedShipIds;
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            const bool own = ship.mFactionId == world.mLocalFactionId;
            if( !own && !WorldRules::isInSight( world, world.mLocalFactionId, ship.mPosition ) )
                continue;
            const auto image = mShipImages.find( ship.mType );
            if( image == mShipImages.end() )
                continue;
            const Vec2  screen = camera.worldToScreen( ship.mPosition );
            const float x      = static_cast<float>( screen.mX );
            const float y      = static_cast<float>( screen.mY );
            const float size   = static_cast<float>( camera.shipScreenSize( ship ) );
            if( !own )
            {
                SDL_SetRenderDrawColor( mRenderer, 255, 95, 80, 255 );
                drawCircle( x, y, size * 0.6F );
            }
            if( std::find( selected.begin(), selected.end(), shipId ) != selected.end() )
            {
                if( ship.mHasDestination )
                {
                    const Vec2 destination = camera.worldToScreen( ship.mDestination );
                    SDL_SetRenderDrawColor( mRenderer, 100, 190, 240, 255 );
                    drawLine( screen, destination );
                    drawCircle( static_cast<float>( destination.mX ), static_cast<float>( destination.mY ), 5.0F );
                }
                SDL_SetRenderDrawColor( mRenderer, 60, 90, 130, 255 );
                drawCircle( x, y, static_cast<float>( ship.mSensorRange * camera.mZoom ) );
                const ShipDefinition* definition = shipDefinition( ship.mType );
                if( definition && definition->mWeaponRange > 0.0 )
                {
                    SDL_SetRenderDrawColor( mRenderer, 150, 70, 60, 255 );
                    drawCircle( x, y, static_cast<float>( definition->mWeaponRange * camera.mZoom ) );
                }
                SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, 255 );
                drawCircle( x, y, size * 0.6F );
            }

            constexpr double kEighthTurn = 0.78539816339;
            const int        turns = static_cast<int>( std::lround( std::atan2( ship.mHeading.mX, -ship.mHeading.mY ) / kEighthTurn ) );
            const float      frame = image->second.mFrameSize;
            const SDL_FRect  source{ static_cast<float>( ( turns + kShipHeadings ) % kShipHeadings ) * frame, 0.0F, frame, frame };
            const SDL_FRect  target{ x - size * 0.5F, y - size * 0.5F, size, size };
            SDL_RenderTexture( mRenderer, image->second.mTexture, &source, &target );
            if( const ShipDefinition* definition = shipDefinition( ship.mType ) )
                drawHitPoints( ship.mHitPoints, definition->mHitPoints, target );
        }
    }

    void Renderer::drawShots( const GameContext& context )
    {
        const WorldState& world    = context.mWorld;
        const Camera&     camera   = context.mPresentation.mCamera;
        const auto        drawShot = [ & ]( const Vec2& shooter, const Vec2& hit ) {
            if( !WorldRules::isInSight( world, world.mLocalFactionId, shooter )
                && !WorldRules::isInSight( world, world.mLocalFactionId, hit ) )
                return;
            const Vec2 from = camera.worldToScreen( shooter );
            const Vec2 to   = camera.worldToScreen( hit );
            SDL_SetRenderDrawColor( mRenderer, 255, 90, 90, 255 );
            for( const double offset : { -1.0, 1.0 } )
                drawLine( from + Vec2{ offset, offset }, to + Vec2{ offset, offset } );
            SDL_SetRenderDrawColor( mRenderer, 255, 225, 210, 255 );
            drawLine( from, to );
        };
        // A shot shows for a moment after it was fired.
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            const ShipDefinition* definition = shipDefinition( ship.mType );
            if( definition && definition->mWeaponRange > 0.0 && ship.mReloadSeconds > definition->mReloadSeconds - kShotSeconds )
                drawShot( ship.mPosition, ship.mShotPosition );
        }
        for( const auto& [ planetId, buildings ] : world.mBuildings )
        {
            const Planet* planet = world.findPlanet( planetId );
            const auto    mapIt  = world.mPlanetMaps.find( planetId );
            if( !planet || planet->mOwnerFactionId == 0 || mapIt == world.mPlanetMaps.end() )
                continue;
            for( const BuildingInstance& building : buildings )
            {
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                if( definition && definition->mWeaponRange > 0.0 && building.mReloadSeconds > definition->mReloadSeconds - kShotSeconds )
                    drawShot( planetMapTileCenter( *planet, mapIt->second, building.mTileX, building.mTileY ), building.mShotPosition );
            }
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
        return loadPlanetSurfaceAtlas() && loadPlanetImages() && loadBuildingImage() && loadShipImages() && loadInterface();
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
            int              mFrameSize{ 0 }; // Only the first picture of a strip; 0 for all.
        };
        const std::array<BuildingAsset, 10> buildingAssets{ {
        { BuildingType::CommandCenter, "data/Buildings/commandcentre.bmp", 111, 67, 44 },
        { BuildingType::DrillingTower, "data/Buildings/drillingtower.bmp", 204, 204, 204 },
        { BuildingType::IronMine, "data/Buildings/ironmine.bmp", 204, 204, 204 },
        { BuildingType::Barracks, "data/Buildings/barracks.bmp", 125, 117, 94 },
        { BuildingType::Repair, "data/Buildings/repairstation.bmp", 124, 118, 94 },
        { BuildingType::Starport, "data/Buildings/starport.bmp", 255, 255, 255 },
        { BuildingType::Windtrap, "data/Buildings/windtrap.bmp", 255, 255, 255 },
        { BuildingType::Laboratory, "data/Buildings/hitech.bmp", 255, 0, 255 },
        { BuildingType::TradingPost, "data/Buildings/outpost.bmp", 255, 255, 255 },
        { BuildingType::RocketTower, "data/Ships/rockettower.bmp", 0, 255, 0, 92 },
        } };

        for( const BuildingAsset& asset : buildingAssets )
        {
            SDL_Surface* surface = SDL_LoadBMP( asset.mPath.data() );
            if( !surface )
            {
                SDL_Log( "Could not load building image %s: %s", asset.mPath.data(), SDL_GetError() );
                return false;
            }
            if( asset.mFrameSize > 0 )
            {
                SDL_Surface* frame = SDL_CreateSurface( asset.mFrameSize, asset.mFrameSize, surface->format );
                if( frame )
                    SDL_BlitSurface( surface, nullptr, frame, nullptr );
                SDL_DestroySurface( surface );
                surface = frame;
                if( !surface )
                {
                    SDL_Log( "Could not cut out building image %s: %s", asset.mPath.data(), SDL_GetError() );
                    return false;
                }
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

    bool Renderer::loadShipImages()
    {
        struct ShipAsset
        {
            ShipType    mType;
            const char* mPath;
            float       mFrameSize;
            SDL_Color   mKey;
        };
        for( const ShipAsset& asset : { ShipAsset{ ShipType::Scout, "data/Ships/scout.bmp", 64.0F, { 255, 0, 255, 255 } },
                                        ShipAsset{ ShipType::ColonyShip, "data/Ships/transporter.bmp", 72.0F, { 255, 255, 255, 255 } },
                                        ShipAsset{ ShipType::Warship, "data/Ships/jaeger.bmp", 48.0F, { 0, 255, 0, 255 } } } )
        {
            SDL_Surface* surface = SDL_LoadBMP( asset.mPath );
            if( !surface )
            {
                SDL_Log( "Could not load ship image %s: %s", asset.mPath, SDL_GetError() );
                return false;
            }
            // The fighter's edges are blended with its green background; it has no green
            // of its own.
            const bool cleansEdges = asset.mType == ShipType::Warship;
            for( int y = 0; cleansEdges && y < surface->h; ++y )
            {
                for( int x = 0; x < surface->w; ++x )
                {
                    Uint8 red   = 0;
                    Uint8 green = 0;
                    Uint8 blue  = 0;
                    if( SDL_ReadSurfacePixel( surface, x, y, &red, &green, &blue, nullptr ) && green > std::max( red, blue ) + 30 )
                        SDL_WriteSurfacePixel( surface, x, y, asset.mKey.r, asset.mKey.g, asset.mKey.b, 255 );
                }
            }
            SDL_SetSurfaceColorKey( surface, true, SDL_MapSurfaceRGB( surface, asset.mKey.r, asset.mKey.g, asset.mKey.b ) );
            SDL_Texture* texture = SDL_CreateTextureFromSurface( mRenderer, surface );
            SDL_DestroySurface( surface );
            if( !texture )
            {
                SDL_Log( "Could not create ship texture %s: %s", asset.mPath, SDL_GetError() );
                return false;
            }
            SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
            mShipImages[ asset.mType ] = { texture, asset.mFrameSize };
        }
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
        for( const auto& [ type, image ] : mShipImages )
        {
            (void)type;
            SDL_DestroyTexture( image.mTexture );
        }
        mShipImages.clear();
        if( mFog )
            SDL_DestroyTexture( mFog );
        mFog = nullptr;
        unloadInterface();
        if( mRenderer )
            SDL_DestroyRenderer( mRenderer );
        mRenderer = nullptr;
    }

    void Renderer::updateFog( const ExploredMap& explored )
    {
        float width  = 0.0F;
        float height = 0.0F;
        if( mFog )
            SDL_GetTextureSize( mFog, &width, &height );
        if( !mFog || static_cast<int>( width ) != explored.mWidth || static_cast<int>( height ) != explored.mHeight )
        {
            if( mFog )
                SDL_DestroyTexture( mFog );
            mFog = SDL_CreateTexture( mRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, explored.mWidth, explored.mHeight );
            if( !mFog )
                return;
            SDL_SetTextureBlendMode( mFog, SDL_BLENDMODE_BLEND );
            SDL_SetTextureScaleMode( mFog, SDL_SCALEMODE_LINEAR );
        }

        // Averaging each cell with its neighbours gives the fog a soft edge.
        std::vector<Uint8> pixels;
        pixels.reserve( explored.mCells.size() * 4 );
        for( int y = 0; y < explored.mHeight; ++y )
        {
            for( int x = 0; x < explored.mWidth; ++x )
            {
                int seen = 0;
                for( int offsetY = -1; offsetY <= 1; ++offsetY )
                {
                    for( int offsetX = -1; offsetX <= 1; ++offsetX )
                        seen += isExplored( explored, x + offsetX, y + offsetY ) ? 1 : 0;
                }
                pixels.insert( pixels.end(), { kFogColor.r, kFogColor.g, kFogColor.b, static_cast<Uint8>( 255 - 255 * seen / 9 ) } );
            }
        }
        SDL_UpdateTexture( mFog, nullptr, pixels.data(), explored.mWidth * 4 );
    }

} // namespace gm
