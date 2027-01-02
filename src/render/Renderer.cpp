// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#include <stb_image.h>

// project includes
#include "core/Trade.hpp"
#include "core/WorldRules.hpp"
#include "render/BuildingLights.hpp"
#include "render/EngineTrail.hpp"
#include "render/Renderer.hpp"
#include "render/RuinPicture.hpp"
#include "render/ShipGroups.hpp"
#include "render/ShipHeading.hpp"
#include "render/Smoke.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
#include "world/SpecialSites.hpp"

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
        constexpr double    kShotSeconds  = 0.2;
        constexpr int       kSpriteLevels = 4; // Sizes in a sprite, each half as large as the one before.
        // All rows of a sprite sheet together are this many times as high as the first one.
        constexpr float kSpriteSheetRows = 2.0F - 1.0F / static_cast<float>( 1 << ( kSpriteLevels - 1 ) );

        // Larger pictures of surfaces are used from this scale on.
        constexpr float kReducedPictureScale = 0.35F;
        // For all large pictures together, about 14 of the largest planets.
        constexpr std::size_t kFullPictureBytes = 256U * 1024U * 1024U;

        // The same for two planets that look the same.
        std::uint64_t surfaceKey( PlanetType type, const PlanetMap& map )
        {
            std::uint64_t hash = 1469598103934665603ULL;
            const auto    add  = [ &hash ]( std::uint64_t value ) { hash = ( hash ^ value ) * 1099511628211ULL; };
            add( static_cast<std::uint64_t>( type ) );
            add( static_cast<std::uint64_t>( map.mSize ) );
            for( int y = 0; y < map.mSize; ++y )
            {
                for( int x = 0; x < map.mSize; ++x )
                    add( map.at( x, y ).mSurfaceTileIndex );
            }
            for( const SpecialSite& site : map.mSites )
                add( static_cast<std::uint64_t>( site.mTileY * kMaxPlanetMapSize + site.mTileX ) );
            return hash;
        }

        // Something that stands on a planet, or would after it was placed.
        struct Standing
        {
            const SurfaceBuilding*   mPlace{ nullptr };
            BuildingType             mType{ BuildingType::CommandCenter };
            const BuildingInstance*  mBuilding{ nullptr }; // Finished or under construction.
            const ConstructionOrder* mOrder{ nullptr };
            float                    mDepth{ 0.0F }; // Larger is farther in front.
        };

        // Buildings reach over the ones behind them, so the front ones come last. Construction
        // sites of others are not included, because they are only marked on the ground.
        std::vector<Standing> fromBackToFront( const WorldState& world, std::uint32_t planetId, const PlacementPreview* preview )
        {
            std::vector<Standing> sorted;
            if( const auto buildings = world.mBuildings.find( planetId ); buildings != world.mBuildings.end() )
            {
                for( const BuildingInstance& building : buildings->second )
                    sorted.push_back( { &building, building.mType, &building, nullptr, 0.0F } );
            }
            if( const auto orders = world.mConstructionQueues.find( planetId ); orders != world.mConstructionQueues.end() )
            {
                for( const ConstructionOrder& order : orders->second )
                {
                    if( order.mFactionId == world.mLocalFactionId )
                        sorted.push_back( { &order.mBuilding, order.mBuilding.mType, &order.mBuilding, &order, 0.0F } );
                }
            }
            if( preview && preview->mCanPlace && preview->mPlanetId == planetId )
                sorted.push_back( { &preview->mBuilding, preview->mType, nullptr, nullptr, 0.0F } );
            const auto depthOf = []( const SurfaceBuilding& place ) {
                return static_cast<float>( place.mTileX + place.mTileY ) + place.mVisualPivotOffsetXTiles + place.mVisualPivotOffsetYTiles;
            };
            for( Standing& standing : sorted )
            {
                standing.mDepth = depthOf( *standing.mPlace );
                if( standing.mBuilding && !standing.mOrder )
                    continue;
                // What replaces a building shows in front of it.
                for( const Standing& older : sorted )
                {
                    if( older.mBuilding && !older.mOrder && footprintsOverlap( *standing.mPlace, *older.mPlace ) )
                        standing.mDepth = std::max( standing.mDepth, depthOf( *older.mPlace ) );
                }
            }
            std::ranges::stable_sort( sorted, {}, &Standing::mDepth );
            return sorted;
        }

        GroundTexture groundTexture( const char* name )
        {
            GroundTexture texture;
            if( *name == '\0' )
                return texture;
            const std::string path   = "data/Images/Surfaces/Landscape/" + std::string( name ) + ".jpg";
            int               width  = 0;
            int               height = 0;
            int               parts  = 0;
            stbi_uc* const    pixels = stbi_load( path.c_str(), &width, &height, &parts, 3 );
            if( pixels && width == GroundTexture::kSize && height == GroundTexture::kSize )
                texture.mPixels.assign( pixels, pixels + static_cast<std::size_t>( width ) * static_cast<std::size_t>( height ) * 3 );
            else
            {
                SDL_Log( "Could not load %s", path.c_str() );
                texture.mPixels.assign( static_cast<std::size_t>( GroundTexture::kSize ) * GroundTexture::kSize * 3, 128 );
            }
            stbi_image_free( pixels );
            return texture;
        }

        LandscapeTextures landscapeTextures( PlanetType type )
        {
            const auto [ cover, ground, liquid, rock ] = landscapeTextureNames( type );
            return { groundTexture( cover ), groundTexture( ground ), groundTexture( liquid ), groundTexture( rock ) };
        }

        bool isAbovePlanet( const WorldState& world, const Vec2& position )
        {
            return std::ranges::any_of( world.mGalaxy.planets(), [ &position ]( const Planet& planet ) {
                const Vec2 offset = galaxyToGrid( position - planet.mPosition );
                return std::hypot( offset.mX, offset.mY ) < planet.mRadius;
            } );
        }

        SDL_FPoint screenPoint( const Camera& camera, const Vec2& position )
        {
            const Vec2 screen = camera.worldToScreen( position );
            return { static_cast<float>( screen.mX ), static_cast<float>( screen.mY ) };
        }

    } // namespace

    Renderer::Renderer()
    : mLandscapeQueue( landscapeTextures )
    {
    }

    SDL_FRect Renderer::buildingArea( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building,
                                      const Camera& camera )
    {
        const float  tileSize      = static_cast<float>( planet.mRadius * 2.0 / planetMap.mSize * camera.mZoom );
        const double tileWorldSize = planet.mRadius * 2.0 / planetMap.mSize;
        const Vec2   middle        = planetMapTileCenter( planet, planetMap, building.mTileX, building.mTileY )
                            + gridToGalaxy(
                            { building.mVisualPivotOffsetXTiles * tileWorldSize, building.mVisualPivotOffsetYTiles * tileWorldSize } );
        const Vec2  centre = camera.worldToScreen( middle );
        const float width  = building.mVisualWidthTiles * tileSize;
        const float height = building.mVisualHeightTiles * tileSize;
        // The ground lies a little above the liquids.
        const float bottom = static_cast<float>( centre.mY ) + ( width + height ) * 0.15F - tileSize * 0.11F;
        return { static_cast<float>( centre.mX ) - width * 0.5F, bottom - height, width, height };
    }

    std::optional<Vec2> Renderer::buildingTileAt( const WorldState& world, const Camera& camera, const Vec2& position ) const
    {
        const Vec2 point = camera.worldToScreen( position );
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() || !hasDiscovered( world.localFaction(), planet.mId ) )
                continue;
            const PlanetMap& map      = mapIt->second;
            const float      tileSize = static_cast<float>( planet.mRadius * 2.0 / map.mSize * camera.mZoom );
            const auto       isHit    = [ & ]( const SpeciesSprites& sprites, BuildingType type, const SurfaceBuilding& building ) {
                const auto sprite = sprites.mBuildings.find( type );
                if( sprite == sprites.mBuildings.end() )
                    return false;
                const SDL_FRect picture = pictureArea( sprites, type, buildingArea( planet, map, building, camera ), tileSize );
                return sprite->second.mMask.isVisibleAt( ( point.mX - picture.x ) / picture.w, ( point.mY - picture.y ) / picture.h );
            };
            const auto tileOf = [ & ]( const SurfaceBuilding& building ) {
                const TileOffset offset = building.mFootprint.empty() ? TileOffset{} : building.mFootprint.front();
                return planetMapTileCenter( planet, map, building.mTileX + offset.mX, building.mTileY + offset.mY );
            };
            // In the opposite order of drawing: the latest picture covers the others. Mountains
            // let the click through, so that hidden buildings can still be reached.
            const std::vector<Standing> standings = fromBackToFront( world, planet.mId, nullptr );
            for( auto standing = standings.rbegin(); standing != standings.rend(); ++standing )
            {
                const SpeciesSprites& sprites = standing->mOrder ? spritesOf( world, standing->mOrder->mFactionId )
                                                                 : spritesOf( world, planet );
                if( isHit( sprites, standing->mType, *standing->mPlace ) )
                    return tileOf( *standing->mPlace );
            }
        }
        return std::nullopt;
    }

    bool Renderer::createSprite( SDL_Surface* surface, int pictures, Sprite& sprite )
    {
        sprite.mPictures = pictures;
        sprite.mWidth    = static_cast<float>( surface->w ) / static_cast<float>( pictures );
        sprite.mHeight   = static_cast<float>( surface->h ) / kSpriteSheetRows;
        sprite.mTexture  = SDL_CreateTextureFromSurface( mRenderer, surface );
        if( !sprite.mTexture )
        {
            SDL_Log( "Could not create a sprite texture: %s", SDL_GetError() );
            return false;
        }
        SDL_SetTextureBlendMode( sprite.mTexture, SDL_BLENDMODE_BLEND );
        return true;
    }

    void Renderer::draw( const GameContext& context )
    {
        SDL_SetRenderDrawColor( mRenderer, 5, 8, 20, 255 );
        SDL_RenderClear( mRenderer );
        SDL_SetRenderScale( mRenderer, mScale, mScale );

        updateFog( context.mWorld.localFaction().mExplored );
        drawStars( context.mPresentation.mCamera );
        prepareLandscapes( context );
        drawGalaxyAndPlanets( context );
        drawSpecialSites( context );
        // Blocked tiles can lie on a mountain and must stay visible there.
        const bool isBlocked = context.mPlacementPreview && !context.mPlacementPreview->mCanPlace;
        if( !isBlocked )
            drawPlacementTiles( context );
        drawBuildings( context );
        drawPlacementRange( context );
        if( isBlocked )
            drawPlacementTiles( context );
        drawBuildingSelection( context );
        // Planets that are only partly explored disappear into the fog.
        drawFog( context );
        drawTradeRoutes( context );
        drawAttackTargets( context );
        drawPlanetSelection( context );
        drawShips( context );
        drawShots( context );
        drawExplosions( context );
        drawPlanetOverviews( context );
        drawSelectionBox( context );
        drawInterface( context );
        SDL_RenderPresent( mRenderer );
    }

    void Renderer::drawAttackTargets( const GameContext& context )
    {
        const Camera&     camera = context.mPresentation.mCamera;
        const WorldState& world  = context.mWorld;
        if( !camera.allowsBuildingPlacement() )
            return;
        for( const std::uint32_t shipId : context.mInterface.mSelectedShipIds )
        {
            const Ship*             ship     = world.findShip( shipId );
            const Planet*           planet   = ship ? world.findPlanet( ship->mAttackedPlanetId ) : nullptr;
            const BuildingInstance* building = planet ? world.findBuilding( planet->mId, ship->mTargetBuildingId ) : nullptr;
            const auto              mapIt    = planet ? world.mPlanetMaps.find( planet->mId ) : world.mPlanetMaps.end();
            if( !building || mapIt == world.mPlanetMaps.end() )
                continue;
            const float     tileSize = static_cast<float>( planet->mRadius * 2.0 / mapIt->second.mSize * camera.mZoom );
            const SDL_FRect area     = pictureArea( spritesOf( world, *planet ), building->mType,
                                                    buildingArea( *planet, mapIt->second, *building, camera ), tileSize );
            SDL_SetRenderDrawColor( mRenderer, 255, 95, 80, 255 );
            for( const float distance : { 1.0F, 2.0F } )
            {
                const SDL_FRect frame{ area.x - distance, area.y - distance, area.w + 2.0F * distance, area.h + 2.0F * distance };
                SDL_RenderRect( mRenderer, &frame );
            }
        }
    }

    float Renderer::drawBuilding( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize,
                                  float opacity, std::optional<std::array<float, 3>> colorMod )
    {
        const auto it = sprites.mBuildings.find( type );
        if( it == sprites.mBuildings.end() )
            return area.y;
        const Sprite&   sprite = it->second;
        const SDL_FRect target = pictureArea( sprites, type, area, tileScreenSize );
        if( colorMod )
            SDL_SetTextureColorModFloat( sprite.mTexture, ( *colorMod )[ 0 ], ( *colorMod )[ 1 ], ( *colorMod )[ 2 ] );
        SDL_SetTextureAlphaModFloat( sprite.mTexture, opacity );
        drawSprite( sprite, 0, target );
        SDL_SetTextureColorModFloat( sprite.mTexture, 1.0F, 1.0F, 1.0F );
        SDL_SetTextureAlphaModFloat( sprite.mTexture, 1.0F );
        return target.y;
    }

    void Renderer::drawBuildingShadow( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize,
                                       float opacity )
    {
        const auto it = sprites.mBuildings.find( type );
        if( it == sprites.mBuildings.end() )
            return;
        const Sprite&   sprite        = it->second;
        const SDL_FRect picture       = pictureArea( sprites, type, area, tileScreenSize );
        float           textureHeight = sprite.mHeight;
        SDL_GetTextureSize( sprite.mTexture, nullptr, &textureHeight );
        const float                     lowest = sprite.mHeight / textureHeight;
        const float                     bottom = picture.y + picture.h * 0.96F;
        const float                     top    = bottom - picture.h * 0.42F;
        const float                     lean   = picture.h * 0.5F;
        const SDL_FColor                color{ 0.0F, 0.0F, 0.03F, 0.38F * opacity };
        const std::array<SDL_Vertex, 4> corners{ SDL_Vertex{ { picture.x + lean, top }, color, { 0.0F, 0.0F } },
                                                 { { picture.x + picture.w + lean, top }, color, { 1.0F, 0.0F } },
                                                 { { picture.x + picture.w, bottom }, color, { 1.0F, lowest } },
                                                 { { picture.x, bottom }, color, { 0.0F, lowest } } };
        constexpr std::array<int, 6>    kIndices{ 0, 1, 2, 0, 2, 3 };
        SDL_RenderGeometry( mRenderer, sprite.mTexture, corners.data(), 4, kIndices.data(), 6 );
    }

    void Renderer::drawBuildingLights( const SpeciesSprites& sprites, const BuildingInstance& building, const SDL_FRect& picture,
                                       double seconds, bool isBuildingShip, float opacity )
    {
        const bool isAlien = sprites.mSpecies == PlanetType::Desert || sprites.mSpecies == PlanetType::Ice;
        // Like the windows in the pictures of the species.
        const bool                           isBlue = sprites.mSpecies == PlanetType::Thea || sprites.mSpecies == PlanetType::Ice;
        const SDL_FColor                     glow = isBlue ? SDL_FColor{ 0.35F, 0.85F, 1.0F, 1.0F } : SDL_FColor{ 1.0F, 0.7F, 0.2F, 1.0F };
        const std::span<const BuildingLight> lights = buildingLights( building.mType, isAlien );
        for( std::size_t i = 0; i < lights.size(); ++i )
        {
            const BuildingLight& light      = lights[ i ];
            const float          brightness = static_cast<float>( lightBrightness( lights, i, seconds, building.mId, isBuildingShip ) );
            if( brightness <= 0.0F )
                continue;
            SDL_FColor color = light.mColor == LightColor::Red     ? SDL_FColor{ 1.0F, 0.18F, 0.12F, 1.0F }
                               : light.mColor == LightColor::Amber ? SDL_FColor{ 1.0F, 0.72F, 0.15F, 1.0F }
                                                                   : glow;
            color.a          = brightness * opacity;
            const SDL_FPoint centre{ picture.x + light.mX * picture.w, picture.y + light.mY * picture.h };
            const float      radius = light.mRadius * picture.w;
            drawGlow( centre, radius * 1.6F, color, SDL_BLENDMODE_ADD );
            // Warning lamps have a bright core.
            if( light.mKind == LightKind::Blink || light.mKind == LightKind::Run )
                drawGlow( centre, radius * 0.7F, color, SDL_BLENDMODE_ADD );
        }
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
            const auto mapIt = context.mWorld.mPlanetMaps.find( planet.mId );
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
            const float zoomOpacity = static_cast<float>(
            std::clamp( ( context.mPresentation.mCamera.mZoom - fadeStart ) / fadeLength, 0.0, 1.0 ) );
            // They appear together with the ground they stand on.
            const float buildingOpacity = zoomOpacity * landscapeOpacity( planet, planetMap );
            if( buildingOpacity <= 0.0F )
                continue;
            const float buildingScreenSize = static_cast<float>( ( planet.mRadius * 2.0 / planetMap.mSize )
                                                                 * context.mPresentation.mCamera.mZoom );
            // Marks the building that a click would demolish or repair.
            const std::optional<DemolitionTarget>& target = context.mInterface.mDemolitionTarget;
            const std::optional<RepairTarget>&     repair = context.mInterface.mRepairTarget;
            const auto targetTint = [ & ]( const BuildingInstance& building ) -> std::optional<std::array<float, 3>> {
                if( repair && repair->mBuildingId == building.mId && repair->mDamage > 0.0 )
                    return std::array<float, 3>{ 0.6F, 0.9F, 1.0F };
                if( !target || target->mBuildingId != building.mId || building.mType == BuildingType::CommandCenter )
                    return std::nullopt;
                return std::array<float, 3>{ 1.0F, 0.3F, 0.3F };
            };
            drawRuins( context, planet, planetMap, buildingOpacity );
            drawForeignConstructions( context, planet, planetMap );

            const Camera&               camera    = context.mPresentation.mCamera;
            const PlacementPreview*     preview   = context.mPlacementPreview ? &*context.mPlacementPreview : nullptr;
            const std::vector<Standing> standings = fromBackToFront( context.mWorld, planet.mId, preview );
            const auto                  queueIt   = context.mWorld.mConstructionQueues.find( planet.mId );
            // Only the first order is being built.
            const ConstructionOrder* const current = queueIt != context.mWorld.mConstructionQueues.end() && !queueIt->second.empty()
                                                     ? &queueIt->second.front()
                                                     : nullptr;
            for( const Standing& standing : standings )
            {
                if( standing.mBuilding && !standing.mOrder )
                {
                    drawBuildingShadow( spritesOf( context.mWorld, planet ), standing.mType,
                                        buildingArea( planet, planetMap, *standing.mPlace, camera ), buildingScreenSize, buildingOpacity );
                }
            }
            std::vector<float> upperEdges;
            for( const Standing& standing : standings )
            {
                const SDL_FRect       area    = buildingArea( planet, planetMap, *standing.mPlace, camera );
                const SpeciesSprites* sprites = &spritesOf( context.mWorld, planet );
                auto                  tint    = standing.mBuilding ? targetTint( *standing.mBuilding ) : std::nullopt;
                float                 opacity = buildingOpacity;
                if( !standing.mBuilding )
                {
                    sprites = &spritesOf( context.mWorld, context.mWorld.mLocalFactionId );
                }
                else if( standing.mOrder )
                {
                    // Waiting orders are fainter than the one being built.
                    sprites = &spritesOf( context.mWorld, standing.mOrder->mFactionId );
                    tint    = tint.value_or( std::array<float, 3>{ 0.55F, 0.55F, 0.55F } );
                    opacity *= standing.mOrder == current ? 0.72F : 0.45F;
                }
                upperEdges.push_back( drawBuilding( *sprites, standing.mType, area, buildingScreenSize, opacity, tint ) );
                // Lights show that a building is at work. Drawn with it, so that whatever stands
                // in front covers them, too.
                if( standing.mBuilding && !standing.mOrder && planet.mOwnerFactionId != 0 )
                {
                    // Only the own Starports give away that they build, like their progress bar.
                    const bool isBuildingShip = standing.mBuilding->mFactionId == context.mWorld.mLocalFactionId
                                                && context.mWorld.mShipQueues.contains( standing.mBuilding->mId );
                    drawBuildingLights( *sprites, *standing.mBuilding, pictureArea( *sprites, standing.mType, area, buildingScreenSize ),
                                        context.mWorld.mElapsedSeconds, isBuildingShip, opacity );
                }
                // Together with the shadow, which falls to the right.
                SDL_FRect covered = pictureArea( *sprites, standing.mType, area, buildingScreenSize );
                covered.w += covered.h * 0.5F;
                drawMountainsBefore( planet, planetMap, *standing.mPlace, camera, covered, buildingOpacity );
            }

            drawSmoke( context, planet, planetMap, buildingOpacity );

            // Nothing covers the bars.
            for( std::size_t i = 0; i < standings.size(); ++i )
            {
                if( !standings[ i ].mBuilding )
                    continue;
                const BuildingInstance& building = *standings[ i ].mBuilding;
                if( const ConstructionOrder* const order = standings[ i ].mOrder )
                {
                    if( order == current )
                    {
                        drawConstructionProgress( planet, planetMap, order->mAccumulatedIndustry / order->mRequiredIndustry, building,
                                                  camera, buildingScreenSize, buildingOpacity );
                    }
                    continue;
                }
                // Intact buildings need no bar.
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                if( definition && building.mDamage > 0.0 )
                {
                    // Close above the picture, but inside the building's own area, so that it is
                    // clear whose bar it is.
                    const SDL_FRect area = buildingArea( planet, planetMap, building, camera );
                    drawHitPoints( definition->mHitPoints - building.mDamage, definition->mHitPoints, area.x + area.w * 0.1F,
                                   std::max( area.y + 2.0F, upperEdges[ i ] - 8.0F ), area.w * 0.8F, buildingOpacity, building.mIsRepaired );
                }
                // The progress of a ship shows on the Starport building it.
                const auto shipsIt = context.mWorld.mShipQueues.find( building.mId );
                if( building.mFactionId == context.mWorld.mLocalFactionId && shipsIt != context.mWorld.mShipQueues.end() )
                {
                    const ShipOrder& order = shipsIt->second.front();
                    drawConstructionProgress( planet, planetMap, order.mAccumulatedIndustry / order.mRequiredIndustry, building, camera,
                                              buildingScreenSize, buildingOpacity );
                }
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
        const SDL_FRect area    = buildingArea( planet, planetMap, building, camera );
        const float     centerX = area.x + area.w * 0.5F;
        const float     centerY = area.y + area.h * 0.6F;
        const float     width   = building.mVisualWidthTiles * tileScreenSize * 0.8F;
        const float     height  = std::clamp( tileScreenSize * 0.25F, 5.0F, 12.0F );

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

    void Renderer::drawEngineTrail( const Ship& ship, const SDL_FPoint& centre, float size, double seconds )
    {
        for( const EngineGlow& glow : engineTrail( ship.mHeading, ship.mId, seconds ) )
        {
            const SDL_FPoint position{ centre.x + static_cast<float>( glow.mX ) * size, centre.y + static_cast<float>( glow.mY ) * size };
            const float      radius  = static_cast<float>( glow.mRadius ) * size;
            const float      opacity = static_cast<float>( glow.mOpacity );
            // A blue flame with a white core.
            drawGlow( position, radius, { 0.25F, 0.6F, 1.0F, opacity }, SDL_BLENDMODE_ADD );
            drawGlow( position, radius * 0.5F, { 0.9F, 0.97F, 1.0F, opacity }, SDL_BLENDMODE_ADD );
        }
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

    void Renderer::drawForeignConstructions( const GameContext& context, const Planet& planet, const PlanetMap& planetMap )
    {
        const auto orders = context.mWorld.mConstructionQueues.find( planet.mId );
        if( orders == context.mWorld.mConstructionQueues.end() )
            return;
        for( const ConstructionOrder& order : orders->second )
        {
            if( order.mFactionId == context.mWorld.mLocalFactionId )
                continue;
            for( const TileOffset& offset : order.mBuilding.mFootprint )
            {
                drawTile( planet, planetMap, context.mPresentation.mCamera, order.mBuilding.mTileX + offset.mX,
                          order.mBuilding.mTileY + offset.mY, { 120, 120, 120, 90 } );
            }
        }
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

            // The image and the surface crossfade. Until the surface is computed, the image
            // stays; then it fades in.
            const double fadeStart = surfaceFadeStart( camera );
            const double share     = std::clamp( ( camera.mZoom - fadeStart ) / ( camera.mZoomLevels[ 1 ] - fadeStart ), 0.0, 1.0 );
            const float  surface   = planetMap ? static_cast<float>( share ) * landscapeOpacity( planet, *planetMap ) : 0.0F;
            if( surface < 1.0F )
            {
                SDL_SetTextureAlphaModFloat( planetImage, 1.0F - surface );
                SDL_RenderTexture( mRenderer, planetImage, nullptr, &imageRect );
                SDL_SetTextureAlphaModFloat( planetImage, 1.0F );
            }
            if( surface > 0.0F )
                drawPlanetSurface( planet, *planetMap, camera, surface );
        }
    }

    // Shows how damaged a ship is; an undamaged one needs no bar.
    void Renderer::drawHitPoints( double hitPoints, double maximum, float x, float y, float width, float opacity, bool isRepaired )
    {
        // Nothing can destroy a building without hit points.
        if( maximum <= 0.0 )
            return;
        const float     share = static_cast<float>( std::clamp( hitPoints / maximum, 0.0, 1.0 ) );
        const Uint8     alpha = static_cast<Uint8>( 255.0F * opacity );
        const SDL_FRect back{ x, y, width, 6.0F };
        const SDL_FRect bar{ back.x + 1.0F, back.y + 1.0F, ( back.w - 2.0F ) * share, back.h - 2.0F };
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_SetRenderDrawColor( mRenderer, 10, 12, 30, alpha );
        SDL_RenderFillRect( mRenderer, &back );
        if( isRepaired )
            SDL_SetRenderDrawColor( mRenderer, 90, 190, 255, alpha );
        else if( share > 0.5F )
            SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, alpha );
        else
            SDL_SetRenderDrawColor( mRenderer, 255, 95, 80, alpha );
        SDL_RenderFillRect( mRenderer, &bar );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

    void Renderer::drawLine( const Vec2& a, const Vec2& b )
    {
        SDL_RenderLine( mRenderer, static_cast<float>( a.mX ), static_cast<float>( a.mY ), static_cast<float>( b.mX ),
                        static_cast<float>( b.mY ) );
    }

    void Renderer::drawLiquids( const Landscape& landscape, PlanetType type, const SDL_FRect& area, float opacity )
    {
        const LiquidTextures& liquid = mLiquidTextures[ static_cast<std::size_t>( type ) ];
        const LiquidGrid&     grid   = landscape.mLiquids;
        if( liquid.mTextures.empty() || grid.mStrength.empty() )
            return;
        // From far away it would only flicker.
        constexpr float kFaintScale  = 0.2F;
        constexpr float kStrongScale = 0.45F;
        const float     scale        = area.w / static_cast<float>( grid.mPictureWidth );
        const float     visible = std::clamp( ( scale * mScale - kFaintScale ) / ( kStrongScale - kFaintScale ), 0.0F, 1.0F ) * opacity;
        if( visible <= 0.0F )
            return;

        // Only what is on the screen.
        int screenWidth  = 0;
        int screenHeight = 0;
        SDL_GetCurrentRenderOutputSize( mRenderer, &screenWidth, &screenHeight );
        const float cellWidth  = LiquidGrid::kCellWidth * scale;
        const float cellHeight = LiquidGrid::kCellHeight * scale;
        const auto  cellAt     = []( float distance, float size, int count ) {
            return static_cast<int>( std::clamp( distance / size, 0.0F, static_cast<float>( count - 1 ) ) );
        };
        const int  firstColumn = cellAt( -area.x, cellWidth, grid.mColumns );
        const int  lastColumn  = cellAt( static_cast<float>( screenWidth ) / mScale - area.x + cellWidth, cellWidth, grid.mColumns );
        const int  firstRow    = cellAt( -area.y, cellHeight, grid.mRows );
        const int  lastRow     = cellAt( static_cast<float>( screenHeight ) / mScale - area.y + cellHeight, cellHeight, grid.mRows );
        const int  columns     = lastColumn - firstColumn + 1;
        const auto strengthAt  = [ & ]( int column, int row ) {
            return grid.mStrength[ static_cast<std::size_t>( ( firstRow + row ) * grid.mColumns + firstColumn + column ) ];
        };
        std::vector<int> indices;
        for( int row = 0; row < lastRow - firstRow; ++row )
        {
            for( int column = 0; column < columns - 1; ++column )
            {
                if( strengthAt( column, row ) == 0 && strengthAt( column + 1, row ) == 0 && strengthAt( column, row + 1 ) == 0
                    && strengthAt( column + 1, row + 1 ) == 0 )
                    continue;
                const int corner = row * columns + column;
                for( const int index : { corner, corner + 1, corner + columns, corner + 1, corner + columns + 1, corner + columns } )
                    indices.push_back( index );
            }
        }
        if( indices.empty() )
            return;

        // Two layers that do not match hide that the pictures repeat. Each one fades from one
        // picture to the next.
        struct Layer
        {
            float         mAngle{ 0.0F };
            float         mSize{ 1.0F };
            float         mDelay{ 0.0F }; // As a share of the series.
            SDL_FColor    mColor{};
            SDL_BlendMode mBlendMode{ SDL_BLENDMODE_ADD };
        };
        constexpr SDL_FColor kCrust{ 0.10F, 0.03F, 0.02F, 1.0F };
        constexpr SDL_FColor kGlow{ 1.0F, 0.45F, 0.08F, 1.0F };
        constexpr SDL_FColor kShine{ 0.62F, 0.9F, 1.0F, 1.0F };
        // Dark crust drifts over glowing lava; water only shines.
        const bool                 isLava = type == PlanetType::Vulcanic;
        const std::array<Layer, 2> layers{ Layer{ 0.35F, 1.0F, 0.0F, isLava ? kGlow : kShine, SDL_BLENDMODE_ADD },
                                           Layer{ 0.95F, 1.37F, 0.43F, isLava ? kCrust : kShine,
                                                  isLava ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_ADD } };
        const double               turns = static_cast<double>( SDL_GetTicks() ) / 1000.0 / liquid.mSeconds;
        std::vector<SDL_Vertex>    vertices( static_cast<std::size_t>( columns ) * static_cast<std::size_t>( lastRow - firstRow + 1 ) );
        for( const Layer& layer : layers )
        {
            const double frames   = std::fmod( turns / layer.mSize + layer.mDelay, 1.0 ) * LiquidMotion::kFrames;
            const int    frame    = static_cast<int>( frames ) % LiquidMotion::kFrames;
            const float  progress = static_cast<float>( frames - std::floor( frames ) );
            const float  cosine   = std::cos( layer.mAngle ) / ( liquid.mExtent * layer.mSize );
            // Along the picture, so that the layers drift in different directions.
            const auto drift = static_cast<float>(
            std::fmod( static_cast<double>( SDL_GetTicks() ) / 1000.0 * liquid.mDrift / ( liquid.mExtent * layer.mSize ), 1.0 ) );
            const float sine = std::sin( layer.mAngle ) / ( liquid.mExtent * layer.mSize );
            for( const auto& [ picture, share ] :
                 { std::pair{ frame, 1.0F - progress }, std::pair{ ( frame + 1 ) % LiquidMotion::kFrames, progress } } )
            {
                for( std::size_t i = 0; i < vertices.size(); ++i )
                {
                    const int  column = static_cast<int>( i ) % columns;
                    const int  row    = static_cast<int>( i ) / columns;
                    const Vec2 position{ static_cast<double>( ( firstColumn + column ) * LiquidGrid::kCellWidth ),
                                         static_cast<double>( ( firstRow + row ) * LiquidGrid::kCellHeight ) };
                    // The ground is turned and half as high, see gridToGalaxy.
                    const Vec2 ground = galaxyToGrid( position - Vec2{ grid.mPictureWidth * 0.5, grid.mPictureHeight * 0.5 } );
                    const auto u      = static_cast<float>( ground.mX );
                    const auto v      = static_cast<float>( ground.mY );
                    SDL_FColor light  = layer.mColor;
                    light.a           = static_cast<float>( strengthAt( column, row ) ) / 255.0F * share * visible * liquid.mStrength;
                    vertices[ i ]     = { { area.x + static_cast<float>( position.mX ) * scale,
                                            area.y + static_cast<float>( position.mY ) * scale },
                                          light,
                                          { u * cosine - v * sine - drift, u * sine + v * cosine } };
                }
                SDL_SetTextureBlendMode( liquid.mTextures[ static_cast<std::size_t>( picture ) ], layer.mBlendMode );
                SDL_RenderGeometry( mRenderer, liquid.mTextures[ static_cast<std::size_t>( picture ) ], vertices.data(),
                                    static_cast<int>( vertices.size() ), indices.data(), static_cast<int>( indices.size() ) );
            }
        }
    }

    void Renderer::drawMountainsBefore( const Planet& planet, const PlanetMap& map, const SurfaceBuilding& building, const Camera& camera,
                                        const SDL_FRect& area, float opacity )
    {
        const auto entry = mLandscapes.find( surfaceKey( planet.mType, map ) );
        if( entry == mLandscapes.end() )
            return;
        // At the same place and in the same size as the surface.
        const Landscape&   landscape = entry->second;
        const float        scale     = static_cast<float>( planet.mRadius * 2.0 / map.mSize * camera.mZoom ) / kPlanetTileGraphicSize;
        const bool         usesFull  = usesFullPicture( landscape, scale );
        const float        reduction = usesFull ? 1.0F : kPictureReduction;
        SDL_Texture* const surface   = usesFull ? landscape.mFull : landscape.mReduced;
        SDL_Texture* const mountains = usesFull ? landscape.mFullMountains : landscape.mReducedMountains;
        if( !surface || !mountains )
            return;
        float width  = 0.0F;
        float height = 0.0F;
        SDL_GetTextureSize( surface, &width, &height );
        const Vec2  centre = camera.worldToScreen( planet.mPosition );
        const float left   = static_cast<float>( centre.mX ) - width * reduction * scale * 0.5F;
        const float top    = static_cast<float>( centre.mY ) - height * reduction * scale * 0.5F;
        SDL_SetTextureAlphaModFloat( mountains, opacity );
        SDL_SetTextureColorModFloat( mountains, opacity, opacity, opacity );
        for( const MountainPiece& piece : landscape.mMountains )
        {
            const auto      pixels = []( int value ) { return static_cast<float>( value ); };
            const SDL_FRect target{ left + pixels( piece.mX ) * scale, top + pixels( piece.mY ) * scale, pixels( piece.mWidth ) * scale,
                                    pixels( piece.mHeight ) * scale };
            if( !SDL_HasRectIntersectionFloat( &target, &area ) || !isInFrontOf( piece, building ) )
                continue;
            const SDL_FRect source{ pixels( piece.mSheetX ) / reduction, pixels( piece.mSheetY ) / reduction,
                                    pixels( piece.mWidth ) / reduction, pixels( piece.mHeight ) / reduction };
            SDL_RenderTexture( mRenderer, mountains, &source, &target );
        }
    }

    void Renderer::drawOnGround( const Planet& planet, const PlanetMap& map, const Camera& camera, const SpecialSite& site,
                                 const Sprite& sprite )
    {
        const double tile   = planet.mRadius * 2.0 / map.mSize;
        const Vec2   centre = planetMapTileCenter( planet, map, site.mTileX, site.mTileY );
        const float  lift   = static_cast<float>( tile * camera.mZoom ) * 0.11F;
        float        alpha  = 1.0F;
        SDL_GetTextureAlphaModFloat( sprite.mTexture, &alpha );
        float textureHeight = sprite.mHeight;
        SDL_GetTextureSize( sprite.mTexture, nullptr, &textureHeight );
        const float                     lowest = sprite.mHeight / textureHeight;
        std::array<SDL_Vertex, 4>       corners;
        const std::array<Vec2, 4>       offsets{ Vec2{ -1.5, -1.5 }, { 1.5, -1.5 }, { 1.5, 1.5 }, { -1.5, 1.5 } };
        const std::array<SDL_FPoint, 4> texture{ SDL_FPoint{ 0.0F, 0.0F }, { 1.0F, 0.0F }, { 1.0F, lowest }, { 0.0F, lowest } };
        for( std::size_t i = 0; i < corners.size(); ++i )
        {
            SDL_FPoint point = screenPoint( camera, centre + gridToGalaxy( offsets[ i ] * tile ) );
            point.y -= lift;
            corners[ i ] = { point, { 1.0F, 1.0F, 1.0F, alpha }, texture[ i ] };
        }
        constexpr std::array<int, 6> kIndices{ 0, 1, 2, 0, 2, 3 };
        SDL_SetTextureScaleMode( sprite.mTexture, SDL_SCALEMODE_LINEAR );
        SDL_RenderGeometry( mRenderer, sprite.mTexture, corners.data(), 4, kIndices.data(), 6 );
    }

    void Renderer::drawTile( const Planet& planet, const PlanetMap& map, const Camera& camera, int tileX, int tileY, const SDL_Color& color )
    {
        const double              tile = planet.mRadius * 2.0 / map.mSize;
        const Vec2                left{ tileX * tile - planet.mRadius, tileY * tile - planet.mRadius };
        const float               lift = static_cast<float>( tile * camera.mZoom ) * 0.11F;
        const SDL_FColor          tint{ color.r / 255.0F, color.g / 255.0F, color.b / 255.0F, color.a / 255.0F };
        std::array<SDL_Vertex, 4> corners;
        const std::array<Vec2, 4> offsets{ Vec2{ 0.0, 0.0 }, { tile, 0.0 }, { tile, tile }, { 0.0, tile } };
        for( std::size_t i = 0; i < corners.size(); ++i )
        {
            SDL_FPoint point = screenPoint( camera, planet.mPosition + gridToGalaxy( left + offsets[ i ] ) );
            point.y -= lift;
            corners[ i ] = { point, tint, {} };
        }
        constexpr std::array<int, 6> kIndices{ 0, 1, 2, 0, 2, 3 };
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_RenderGeometry( mRenderer, nullptr, corners.data(), 4, kIndices.data(), 6 );
    }

    void Renderer::drawPlacementRange( const GameContext& context )
    {
        if( !context.mPlacementPreview )
            return;
        const PlacementPreview& preview = *context.mPlacementPreview;
        if( const Planet* const planet = context.mWorld.findPlanet( preview.mPlanetId ) )
            drawWeaponRange( context, *planet, preview.mBuilding, preview.mType );
    }

    void Renderer::drawPlacementTiles( const GameContext& context )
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

        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        const SDL_Color placementColor = placementPreview.mCanPlace ? SDL_Color{ 45, 230, 90, 112 } : SDL_Color{ 245, 45, 45, 140 };
        SDL_SetRenderDrawColor( mRenderer, placementColor.r, placementColor.g, placementColor.b, placementColor.a );
        for( const TileOffset& offset : placementPreview.mBuilding.mFootprint )
        {
            const int tileX = placementPreview.mBuilding.mTileX + offset.mX;
            const int tileY = placementPreview.mBuilding.mTileY + offset.mY;
            drawTile( *previewPlanet, previewMap, context.mPresentation.mCamera, tileX, tileY, placementColor );
        }
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

    void Renderer::drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity )
    {
        const auto entry = mLandscapes.find( surfaceKey( planet.mType, map ) );
        if( entry == mLandscapes.end() || map.mSize < 1 )
            return;
        Landscape&  landscape = entry->second;
        const float fullScale = static_cast<float>( planet.mRadius * 2.0 / map.mSize * camera.mZoom ) / kPlanetTileGraphicSize;
        landscape.mNeedsFull  = fullScale * mScale >= kReducedPictureScale;
        if( landscape.mNeedsFull )
            landscape.mLastUse = SDL_GetTicks();
        const bool         usesFull = usesFullPicture( landscape, fullScale );
        SDL_Texture* const texture  = usesFull ? landscape.mFull : landscape.mReduced;
        const float        scale    = usesFull ? fullScale : fullScale * kPictureReduction;
        const Vec2         centre   = camera.worldToScreen( planet.mPosition );
        float              width    = 0.0F;
        float              height   = 0.0F;
        SDL_GetTextureSize( texture, &width, &height );
        const SDL_FRect target{ static_cast<float>( centre.mX ) - width * scale * 0.5F,
                                static_cast<float>( centre.mY ) - height * scale * 0.5F, width * scale, height * scale };
        SDL_SetTextureAlphaModFloat( texture, opacity );
        SDL_RenderTexture( mRenderer, texture, nullptr, &target );
        drawLiquids( landscape, planet.mType, target, opacity );
    }

    void Renderer::dropLandscapes( const std::unordered_set<std::uint64_t>& kept )
    {
        std::erase_if( mLandscapes, [ &kept ]( const auto& entry ) {
            if( kept.contains( entry.first ) )
                return false;
            SDL_DestroyTexture( entry.second.mFull );
            SDL_DestroyTexture( entry.second.mFullMountains );
            SDL_DestroyTexture( entry.second.mReduced );
            SDL_DestroyTexture( entry.second.mReducedMountains );
            return true;
        } );
    }

    void Renderer::drawRange( const Vec2& centre, double radius, const SDL_Color& color )
    {
        constexpr int   kSegments      = 96;
        constexpr float kFillOpacity   = 0.14F;
        constexpr float kLineOpacity   = 0.9F;
        constexpr float kLineThickness = 2.0F;
        const float     x              = static_cast<float>( centre.mX );
        const float     y              = static_cast<float>( centre.mY );
        const float     outer          = static_cast<float>( radius );
        const float     inner          = std::max( outer - kLineThickness, 0.0F );
        const auto      tinted         = [ &color ]( float opacity ) {
            return SDL_FColor{ color.r / 255.0F, color.g / 255.0F, color.b / 255.0F, opacity };
        };
        const auto rim = [ x, y ]( int segment, float distance ) {
            const float angle = static_cast<float>( segment ) * 6.28318530718F / static_cast<float>( kSegments );
            const Vec2  point = gridToGalaxy( Vec2{ std::cos( angle ), std::sin( angle ) } * distance );
            return SDL_FPoint{ x + static_cast<float>( point.mX ), y + static_cast<float>( point.mY ) };
        };

        std::vector<SDL_Vertex> triangles;
        triangles.reserve( kSegments * 9 );
        for( int i = 0; i < kSegments; ++i )
        {
            for( const SDL_FPoint& corner : { SDL_FPoint{ x, y }, rim( i, inner ), rim( i + 1, inner ) } )
                triangles.push_back( { corner, tinted( kFillOpacity ), {} } );
            for( const SDL_FPoint& corner :
                 { rim( i, inner ), rim( i, outer ), rim( i + 1, outer ), rim( i, inner ), rim( i + 1, outer ), rim( i + 1, inner ) } )
                triangles.push_back( { corner, tinted( kLineOpacity ), {} } );
        }
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
        SDL_RenderGeometry( mRenderer, nullptr, triangles.data(), static_cast<int>( triangles.size() ), nullptr, 0 );
        SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );
    }

    void Renderer::drawRuins( const GameContext& context, const Planet& planet, const PlanetMap& planetMap, float opacity )
    {
        const auto ruinsIt = context.mWorld.mRuins.find( planet.mId );
        if( ruinsIt == context.mWorld.mRuins.end() )
            return;
        const Camera& camera   = context.mPresentation.mCamera;
        const float   tileSize = static_cast<float>( planet.mRadius * 2.0 / planetMap.mSize * camera.mZoom );
        for( const Ruin& ruin : ruinsIt->second )
        {
            const SpeciesSprites& sprites = mSpeciesSprites[ static_cast<std::size_t>( ruin.mSpecies ) ];
            const auto            it      = sprites.mRuins.find( ruin.mType );
            if( it == sprites.mRuins.end() )
                continue;
            SDL_SetTextureAlphaModFloat( it->second.mTexture, opacity );
            const SDL_FRect area = pictureArea( sprites, ruin.mType, buildingArea( planet, planetMap, ruin, camera ), tileSize );
            drawSprite( it->second, 0, area );
            SDL_SetTextureAlphaModFloat( it->second.mTexture, 1.0F );
            drawMountainsBefore( planet, planetMap, ruin, camera, area, opacity );
        }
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
        for( const ShipGroup& group : shipGroups( world, camera ) )
        {
            const Ship&           ship    = *group.mShips.front();
            const bool            own     = ship.mFactionId == world.mLocalFactionId;
            const SpeciesSprites& sprites = spritesOf( world, ship.mFactionId );
            const auto            sprite  = sprites.mShips.find( ship.mType );
            if( sprite == sprites.mShips.end() )
                continue;
            const Vec2  screen = camera.worldToScreen( ship.mPosition );
            const float x      = static_cast<float>( screen.mX );
            const float y      = static_cast<float>( screen.mY );
            const float size   = static_cast<float>( camera.shipScreenSize( ship ) );
            if( !own )
            {
                const SDL_Color color = standingColor( world, ship.mFactionId );
                SDL_SetRenderDrawColor( mRenderer, color.r, color.g, color.b, 255 );
                drawCircle( x, y, size * 0.6F );
            }
            bool isSelected = false;
            for( const Ship* member : group.mShips )
            {
                if( std::find( selected.begin(), selected.end(), member->mId ) == selected.end() )
                    continue;
                isSelected = true;
                if( !member->mHasDestination )
                    continue;
                const Vec2 destination = camera.worldToScreen( member->mDestination );
                SDL_SetRenderDrawColor( mRenderer, 100, 190, 240, 255 );
                drawLine( camera.worldToScreen( member->mPosition ), destination );
                drawCircle( static_cast<float>( destination.mX ), static_cast<float>( destination.mY ), 5.0F );
            }
            if( isSelected )
            {
                SDL_SetRenderDrawColor( mRenderer, 90, 230, 110, 255 );
                drawCircle( x, y, size * 0.6F );
            }

            const ShipPicture picture = shipPicture( ship.mHeading, sprite->second.mPictures );
            const SDL_FRect   target{ x - size * 0.5F, y - size * 0.5F, size, size };
            if( isAbovePlanet( world, ship.mPosition ) && camera.mZoom >= camera.mZoomLevels[ 1 ] )
            {
                const SDL_FRect shadow{ target.x + size * 0.28F, target.y + size * 0.4F, size, size };
                SDL_SetTextureColorModFloat( sprite->second.mTexture, 0.0F, 0.0F, 0.0F );
                SDL_SetTextureAlphaModFloat( sprite->second.mTexture, 0.35F );
                drawSprite( sprite->second, picture.mPicture, shadow, picture.mTurnDegrees );
                SDL_SetTextureColorModFloat( sprite->second.mTexture, 1.0F, 1.0F, 1.0F );
                SDL_SetTextureAlphaModFloat( sprite->second.mTexture, 1.0F );
            }
            // Below the ship, so that only what sticks out behind it can be seen.
            if( ship.mHasDestination )
                drawEngineTrail( ship, { x, y }, size, world.mElapsedSeconds );
            drawSprite( sprite->second, picture.mPicture, target, picture.mTurnDegrees );
            // A group shows the hull of all its ships together, and whether any is under repair.
            double hitPoints  = 0.0;
            double maximum    = 0.0;
            bool   isRepaired = false;
            for( const Ship* member : group.mShips )
            {
                const ShipDefinition* definition = shipDefinition( member->mType );
                hitPoints += member->mHitPoints;
                maximum += definition ? definition->mHitPoints : 0.0;
                isRepaired = isRepaired || WorldRules::isUnderRepair( context.mWorld, *member );
            }
            drawHitPoints( hitPoints, maximum, target.x, target.y - 8.0F, target.w, 1.0F, isRepaired );
            if( group.mShips.size() > 1 )
            {
                drawOutlinedText( std::round( target.x + target.w ), std::round( y ), std::to_string( group.mShips.size() ), kTextColor );
            }
            const std::string label = context.mStoredGroups.label( group.mShips );
            if( !label.empty() )
            {
                drawOutlinedText( std::round( target.x - textWidth( label ) ),
                                  std::round( target.y + target.h - textHeight( TextSize::Normal ) ), label, kNoticeColor );
            }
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

    void Renderer::drawSmoke( const GameContext& context, const Planet& planet, const PlanetMap& planetMap, float opacity )
    {
        const Camera& camera  = context.mPresentation.mCamera;
        const double  seconds = context.mWorld.mElapsedSeconds;
        // The source is where the smoke comes out, the width that of the building's ground.
        const auto column = [ & ]( const SDL_FPoint& source, float width, std::uint32_t seed, double strength ) {
            for( const SmokePuff& puff : smokePuffs( seed, seconds, strength ) )
            {
                const SDL_FPoint centre{ source.x + static_cast<float>( puff.mX ) * width,
                                         source.y + static_cast<float>( puff.mY ) * width };
                const float      grey   = 0.08F + 0.24F * static_cast<float>( -puff.mY ); // Lighter as it thins out.
                const float      radius = static_cast<float>( puff.mRadius ) * width;
                const SDL_FColor color{ grey, grey, grey * 1.05F, static_cast<float>( puff.mOpacity ) * opacity };
                // The second, smaller disc gives the cloud a body; one alone only looks like haze.
                drawGlow( centre, radius * 1.5F, color, SDL_BLENDMODE_BLEND );
                drawGlow( centre, radius, color, SDL_BLENDMODE_BLEND );
            }
        };

        if( const auto ruinsIt = context.mWorld.mRuins.find( planet.mId ); ruinsIt != context.mWorld.mRuins.end() )
        {
            constexpr double kRuinSmoke = 0.45;
            for( const Ruin& ruin : ruinsIt->second )
            {
                const SpeciesSprites& sprites  = mSpeciesSprites[ static_cast<std::size_t>( ruin.mSpecies ) ];
                const float           tileSize = static_cast<float>( planet.mRadius * 2.0 / planetMap.mSize * camera.mZoom );
                const SDL_FRect       ground   = buildingArea( planet, planetMap, ruin, camera );
                const SDL_FRect       area     = pictureArea( sprites, ruin.mType, ground, tileSize );
                const auto            seed     = static_cast<std::uint32_t>( ruin.mTileX * 73856093 + ruin.mTileY * 19349663 );
                column( { area.x + area.w * 0.5F, area.y + area.h * 0.5F }, ground.w, seed, kRuinSmoke );
            }
        }

        const auto buildingsIt = context.mWorld.mBuildings.find( planet.mId );
        if( buildingsIt == context.mWorld.mBuildings.end() )
            return;
        for( const BuildingInstance& building : buildingsIt->second )
        {
            const BuildingDefinition* definition = buildingDefinition( building.mType );
            if( !definition || definition->mHitPoints <= 0.0 )
                continue;
            const double strength = damageSmoke( building.mDamage / definition->mHitPoints );
            if( strength <= 0.0 )
                continue;
            const SDL_FRect  ground   = buildingArea( planet, planetMap, building, camera );
            const float      tileSize = static_cast<float>( planet.mRadius * 2.0 / planetMap.mSize * camera.mZoom );
            const SDL_FRect  area     = pictureArea( spritesOf( context.mWorld, planet ), building.mType, ground, tileSize );
            const SDL_FPoint source{ area.x + area.w * 0.5F, area.y + area.h * 0.4F };
            column( source, ground.w, building.mId, strength );
            // Heavy damage also glows, in front of its smoke.
            constexpr double kBurning = 0.6;
            if( strength >= kBurning )
            {
                const float flicker = 0.75F + 0.25F * static_cast<float>( std::sin( seconds * 9.0 + building.mId ) );
                drawGlow( source, ground.w * 0.22F * flicker, { 1.0F, 0.45F, 0.1F, 0.8F * opacity }, SDL_BLENDMODE_ADD );
            }
        }
    }

    void Renderer::drawSpecialSites( const GameContext& context )
    {
        const Camera& camera    = context.mPresentation.mCamera;
        const double  fadeStart = surfaceFadeStart( camera );
        if( camera.mZoom <= fadeStart )
            return;
        // They appear together with the surface.
        const float               zoomOpacity = camera.mZoom >= camera.mZoomLevels[ 1 ]
                                                ? 1.0F
                                                : static_cast<float>( ( camera.mZoom - fadeStart ) / ( camera.mZoomLevels[ 1 ] - fadeStart ) );
        const WorldState&         world       = context.mWorld;
        const BuildingDefinition* placed      = context.mInterface.mBuildingPlacementType
                                                ? buildingDefinition( *context.mInterface.mBuildingPlacementType )
                                                : nullptr;
        const Faction&            faction     = world.localFaction();
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() || !hasDiscovered( faction, planet.mId ) )
                continue;
            const float opacity = zoomOpacity * landscapeOpacity( planet, mapIt->second );
            if( opacity <= 0.0F )
                continue;
            for( const SpecialSite& site : mapIt->second.mSites )
            {
                const SDL_FRect area   = buildingArea( planet, mapIt->second, siteArea( site ), camera );
                const Sprite&   sprite = siteSprite( site.mKind, planet.mType );
                SDL_SetTextureAlphaModFloat( sprite.mTexture, opacity );
                drawOnGround( planet, mapIt->second, camera, site, sprite );
                SDL_SetTextureAlphaModFloat( sprite.mTexture, 1.0F );
                const float     tile = area.w / 3.0F;
                const SDL_FRect ground{ area.x - tile, area.y - tile, area.w + 2.0F * tile, area.h + 2.0F * tile };
                drawMountainsBefore( planet, mapIt->second, siteArea( site ), camera, ground, opacity );
                if( !placed || placed->mSurface.mMatchingSite != site.mKind || planet.mOwnerFactionId != faction.mId )
                    continue;
                // Only the corners, so that the preview stays visible.
                const float length = area.w * 0.2F;
                SDL_SetRenderDrawColor( mRenderer, 255, 255, 255, 255 );
                for( const float inset : { 0.0F, 1.0F } )
                {
                    const float left   = area.x + inset;
                    const float top    = area.y + inset;
                    const float right  = area.x + area.w - 1.0F - inset;
                    const float bottom = area.y + area.h - 1.0F - inset;
                    for( const auto& [ x, y ] : { SDL_FPoint{ left, top }, { right, top }, { left, bottom }, { right, bottom } } )
                    {
                        SDL_RenderLine( mRenderer, x, y, x == left ? x + length : x - length, y );
                        SDL_RenderLine( mRenderer, x, y, x, y == top ? y + length : y - length );
                    }
                }
            }
        }
    }

    void Renderer::drawSprite( const Sprite& sprite, int picture, const SDL_FRect& target, double turnDegrees )
    {
        // The smallest copy that still has a pixel for each one on the screen.
        SDL_FRect source{ 0.0F, 0.0F, sprite.mWidth, sprite.mHeight };
        for( int level = 1; level < kSpriteLevels && source.w * 0.5F >= target.w * mScale; ++level )
        {
            source.y += source.h;
            source.w *= 0.5F;
            source.h *= 0.5F;
        }
        source.x = static_cast<float>( picture ) * source.w;
        SDL_SetTextureScaleMode( sprite.mTexture, target.w * mScale > source.w ? SDL_SCALEMODE_NEAREST : SDL_SCALEMODE_LINEAR );
        SDL_RenderTextureRotated( mRenderer, sprite.mTexture, &source, &target, turnDegrees, nullptr, SDL_FLIP_NONE );
    }

    void Renderer::drawSpriteIcon( const Sprite& sprite, int picture, const SDL_FRect& button, float brightness )
    {
        const float     scale  = ( button.w - 14.0F ) / std::max( sprite.mWidth, sprite.mHeight );
        const float     width  = sprite.mWidth * scale;
        const float     height = sprite.mHeight * scale;
        const SDL_FRect target{ button.x + ( button.w - width ) * 0.5F, button.y + ( button.h - height ) * 0.5F, width, height };
        SDL_SetTextureColorModFloat( sprite.mTexture, brightness, brightness, brightness );
        drawSprite( sprite, picture, target );
        SDL_SetTextureColorModFloat( sprite.mTexture, 1.0F, 1.0F, 1.0F );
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

    void Renderer::drawTradeRoute( const GameContext& context, const Planet& seller, const Planet& receiver, bool isRunning,
                                   SDL_FColor color, double offset )
    {
        constexpr double kShipSpeed = 20.0; // World units per second.
        constexpr double kShipSize  = 6.0;  // Pixels from its centre to the tip.

        // From rim to rim.
        const Camera& camera   = context.mPresentation.mCamera;
        const Vec2    between  = receiver.mPosition - seller.mPosition;
        const double  distance = std::hypot( between.mX, between.mY );
        const double  length   = distance - seller.mRadius - receiver.mRadius;
        if( length <= 0.0 )
            return;
        const Vec2 direction  = between * ( 1.0 / distance );
        const Vec2 sideways   = Vec2{ -direction.mY, direction.mX } * offset;
        const Vec2 start      = seller.mPosition + direction * seller.mRadius;
        const auto toPosition = [ & ]( double travelled ) { return camera.worldToScreen( start + direction * travelled ) + sideways; };
        const auto toByte     = []( float value ) { return static_cast<Uint8>( std::lround( value * 170.0F ) ); };
        if( isRunning )
            SDL_SetRenderDrawColor( mRenderer, toByte( color.r ), toByte( color.g ), toByte( color.b ), 255 );
        else
            SDL_SetRenderDrawColor( mRenderer, 70, 72, 90, 255 );
        drawLine( toPosition( 0.0 ), toPosition( length ) );
        if( !isRunning )
            return;

        const double travelled = std::fmod( context.mWorld.mElapsedSeconds * kShipSpeed, 2.0 * length );
        const bool   returns   = travelled > length;
        const Vec2   centre    = toPosition( returns ? 2.0 * length - travelled : travelled );
        const Vec2   ahead     = direction * ( returns ? -kShipSize : kShipSize );
        const Vec2   aside     = Vec2{ -ahead.mY, ahead.mX } * 0.6;
        const auto   corner    = [ &color ]( const Vec2& position ) {
            return SDL_Vertex{ { static_cast<float>( position.mX ), static_cast<float>( position.mY ) }, color, {} };
        };
        const std::array<SDL_Vertex, 3> ship{ corner( centre + ahead ), corner( centre - ahead + aside ), corner( centre - ahead - aside ) };
        SDL_RenderGeometry( mRenderer, nullptr, ship.data(), static_cast<int>( ship.size() ), nullptr, 0 );
    }

    void Renderer::drawTradeRoutes( const GameContext& context )
    {
        constexpr SDL_FColor kIndustryColor{ 1.0F, 0.9F, 0.55F, 1.0F };
        constexpr SDL_FColor kResearchColor{ 0.5F, 0.85F, 1.0F, 1.0F };
        constexpr double     kResearchOffset = 5.0; // Pixels.

        const WorldState& world = context.mWorld;
        // Closer up they would only cross the view.
        if( !context.mPresentation.mCamera.showsGalaxy() )
            return;
        const auto isInvolved = [ &world ]( const auto& route ) {
            return route.mBuyerFactionId == world.mLocalFactionId || route.mSellerFactionId == world.mLocalFactionId;
        };
        // A partner's planet may still be unknown.
        const auto isKnown = [ &world ]( const Planet* planet ) { return planet && hasDiscovered( world.localFaction(), planet->mId ); };

        const std::vector<trade::RouteState> states = trade::routeStates( world );
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            const TradeRoute& route    = world.mTradeRoutes[ i ];
            const Planet*     seller   = world.findPlanet( route.mSellerPlanetId );
            const Planet*     receiver = world.findPlanet( route.mReceiverPlanetId );
            if( isInvolved( route ) && isKnown( seller ) && isKnown( receiver ) )
                drawTradeRoute( context, *seller, *receiver, states[ i ].mAmount > 0.0, kIndustryColor, 0.0 );
        }
        const std::vector<trade::RouteState> researchStates = trade::researchRouteStates( world );
        for( std::size_t i = 0; i < researchStates.size(); ++i )
        {
            const ResearchRoute& route    = world.mResearchRoutes[ i ];
            const Planet*        seller   = trade::seatOf( world, route.mSellerFactionId );
            const Planet*        receiver = trade::seatOf( world, route.mBuyerFactionId );
            if( isInvolved( route ) && isKnown( seller ) && isKnown( receiver ) )
                drawTradeRoute( context, *seller, *receiver, researchStates[ i ].mAmount > 0.0, kResearchColor, kResearchOffset );
        }
    }

    void Renderer::drawWeaponRange( const GameContext& context, const Planet& planet, const SurfaceBuilding& building, BuildingType type )
    {
        const Camera&             camera     = context.mPresentation.mCamera;
        const BuildingDefinition* definition = buildingDefinition( type );
        if( !definition || definition->mWeaponRange <= 0.0 )
            return;
        const Vec2 centre = camera.worldToScreen( WorldRules::buildingPosition( context.mWorld, planet, building ) );
        drawRange( centre, definition->mWeaponRange * camera.mZoom, { 255, 110, 90, 255 } );
    }

    bool Renderer::initialize( SDL_Window* window )
    {
        mRenderer = SDL_CreateRenderer( window, nullptr );
        if( !mRenderer )
        {
            SDL_Log( "SDL_CreateRenderer failed: %s", SDL_GetError() );
            return false;
        }
        return loadLiquids() && loadPlanetImages() && loadSprites() && loadInterface();
    }

    float Renderer::landscapeOpacity( const Planet& planet, const PlanetMap& map ) const
    {
        constexpr float kFadeMilliseconds = 400.0F;
        const auto      entry             = mLandscapes.find( surfaceKey( planet.mType, map ) );
        if( entry == mLandscapes.end() )
            return 0.0F;
        return entry->second.mFadesIn ? std::min( static_cast<float>( SDL_GetTicks() - entry->second.mReadyAt ) / kFadeMilliseconds, 1.0F )
                                      : 1.0F;
    }

    void Renderer::prepareLandscapes( const GameContext& context )
    {
        const WorldState& world     = context.mWorld;
        const Camera&     camera    = context.mPresentation.mCamera;
        const Faction&    faction   = world.localFaction();
        const Planet*     homeworld = world.findPlanet( faction.mHomeworldId );

        std::unordered_set<std::uint64_t> current;
        std::optional<std::uint64_t>      nearest;
        double                            nearestDistance = 0.0;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() )
                continue;
            const std::uint64_t key = surfaceKey( planet.mType, mapIt->second );
            current.insert( key );
            const Vec2   offset   = planet.mPosition - camera.mCenter;
            const double distance = std::hypot( offset.mX, offset.mY );
            if( !nearest || distance < nearestDistance )
            {
                nearest         = key;
                nearestDistance = distance;
            }
        }
        // Loading the same match again changes nothing.
        const bool isKnownMatch = current == mSurfaceKeys;
        if( !isKnownMatch )
            mLandscapeQueue.clear();
        mSurfaceKeys = current;
        dropLandscapes( current );

        // What the player sees comes first, then the planets that are already discovered, then
        // the others by their distance from home.
        constexpr double kUndiscovered = 1e6;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            const auto mapIt = world.mPlanetMaps.find( planet.mId );
            if( mapIt == world.mPlanetMaps.end() )
                continue;
            const std::uint64_t key       = surfaceKey( planet.mType, mapIt->second );
            const auto          landscape = mLandscapes.find( key );
            const bool          isMissing = landscape == mLandscapes.end();
            const bool          needsFull = !isMissing && landscape->second.mNeedsFull && !landscape->second.mFull;
            if( !isMissing )
                landscape->second.mNeedsFull = false;
            if( !isMissing && !needsFull )
                continue;
            const Vec2 offset  = homeworld ? planet.mPosition - homeworld->mPosition : planet.mPosition;
            double     urgency = std::hypot( offset.mX, offset.mY ) + ( hasDiscovered( faction, planet.mId ) ? 0.0 : kUndiscovered );
            if( needsFull || ( key == nearest && camera.mZoom > surfaceFadeStart( camera ) ) )
                urgency = -1.0;
            mLandscapeQueue.add( { key, mapIt->second, planet.mType, urgency } );
        }

        // Only at the start of a match the player waits, and only for the planet in view.
        if( !isKnownMatch && nearest && camera.mZoom > surfaceFadeStart( camera ) )
        {
            // The system would call the program unresponsive otherwise. Input stays queued.
            mLandscapeQueue.waitFor( *nearest, [] { SDL_PumpEvents(); } );
        }
        while( std::optional<LandscapeQueue::Result> result = mLandscapeQueue.take() )
        {
            storeLandscape( *result, result->mKey == nearest, isKnownMatch );
            if( isKnownMatch )
                break;
        }
        limitLandscapes();
    }

    void Renderer::limitLandscapes()
    {
        std::size_t             bytes = 0;
        std::vector<Landscape*> full;
        for( auto& [ key, landscape ] : mLandscapes )
        {
            if( !landscape.mFull )
                continue;
            bytes += landscape.mFullBytes;
            full.push_back( &landscape );
        }
        std::ranges::sort( full, {}, &Landscape::mLastUse );
        for( Landscape* const landscape : full )
        {
            // Never one that was just on the screen.
            if( bytes <= kFullPictureBytes || SDL_GetTicks() - landscape->mLastUse < 1000 )
                return;
            SDL_DestroyTexture( landscape->mFull );
            SDL_DestroyTexture( landscape->mFullMountains );
            landscape->mFull          = nullptr;
            landscape->mFullMountains = nullptr;
            bytes -= landscape->mFullBytes;
        }
    }

    SDL_Texture* Renderer::mountainTexture( const LandscapePicture& picture )
    {
        SDL_Texture* const texture = picture.mPixels.empty() ? nullptr : pictureTexture( picture );
        if( texture )
            SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED );
        return texture;
    }

    void Renderer::storeLandscape( const LandscapeQueue::Result& result, bool isInView, bool fadesIn )
    {
        const auto [ entry, isNew ] = mLandscapes.try_emplace( result.mKey );
        Landscape& landscape        = entry->second;
        if( isNew )
        {
            landscape.mLiquids          = result.mLiquids;
            landscape.mMountains        = result.mMountains.mPieces;
            landscape.mReduced          = pictureTexture( result.mReduced );
            landscape.mReducedMountains = mountainTexture( result.mReducedMountains );
            landscape.mReadyAt          = SDL_GetTicks();
            landscape.mFadesIn          = fadesIn;
        }
        landscape.mFullBytes = result.mFull.mPixels.size() + result.mMountains.mPicture.mPixels.size();
        std::size_t bytes    = landscape.mFullBytes;
        for( const auto& [ key, other ] : mLandscapes )
            bytes += other.mFull ? other.mFullBytes : 0;
        // Large pictures of planets out of view only as long as there is room.
        if( !landscape.mFull && ( isInView || !isNew || bytes <= kFullPictureBytes ) )
        {
            landscape.mFull          = pictureTexture( result.mFull );
            landscape.mFullMountains = mountainTexture( result.mMountains.mPicture );
            landscape.mLastUse       = isInView || !isNew ? SDL_GetTicks() : 0;
        }
    }

    SDL_Texture* Renderer::pictureTexture( const LandscapePicture& picture )
    {
        SDL_Texture* const texture = SDL_CreateTexture( mRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, picture.mWidth,
                                                        picture.mHeight );
        if( !texture )
        {
            SDL_Log( "Could not create a landscape texture: %s", SDL_GetError() );
            return nullptr;
        }
        SDL_UpdateTexture( texture, nullptr, picture.mPixels.data(), picture.mWidth * 4 );
        SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_BLEND );
        return texture;
    }

    bool Renderer::loadBuildingSprite( const std::string& path, Sprite& building, Sprite& ruin )
    {
        SDL_Surface* loaded  = SDL_LoadBMP( path.c_str() );
        SDL_Surface* surface = loaded ? SDL_ConvertSurface( loaded, SDL_PIXELFORMAT_RGBA32 ) : nullptr;
        SDL_DestroySurface( loaded );
        if( !surface )
        {
            SDL_Log( "Could not load sprite %s: %s", path.c_str(), SDL_GetError() );
            return false;
        }
        bool isCreated = createSprite( surface, 1, building );
        if( isCreated )
        {
            const auto pitch = static_cast<std::size_t>( surface->pitch );
            building.mMask   = PictureMask(
            { static_cast<const std::uint8_t*>( surface->pixels ), pitch * static_cast<std::size_t>( surface->h ) }, pitch, surface->w,
            static_cast<int>( std::lround( building.mHeight ) ) );
            ruinPicture( { static_cast<std::uint8_t*>( surface->pixels ), pitch * static_cast<std::size_t>( surface->h ) }, pitch,
                         surface->w, static_cast<int>( std::lround( building.mHeight ) ), kSpriteLevels );
            isCreated = createSprite( surface, 1, ruin );
        }
        SDL_DestroySurface( surface );
        return isCreated;
    }

    bool Renderer::loadLiquids()
    {
        for( const PlanetType type : { PlanetType::Thea, PlanetType::Desert, PlanetType::Vulcanic, PlanetType::Ice } )
        {
            const LiquidMotion motion = liquidMotion( type );
            LiquidTextures&    liquid = mLiquidTextures[ static_cast<std::size_t>( type ) ];
            liquid.mDrift             = motion.mDrift;
            liquid.mExtent            = motion.mExtent;
            liquid.mSeconds           = motion.mSeconds;
            liquid.mStrength          = motion.mStrength;
            for( const std::vector<std::uint8_t>& pixels : motion.mPictures )
            {
                SDL_Texture* const texture = SDL_CreateTexture( mRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                                                                LiquidMotion::kSize, LiquidMotion::kSize );
                if( !texture )
                {
                    SDL_Log( "Could not create a liquid texture: %s", SDL_GetError() );
                    return false;
                }
                liquid.mTextures.push_back( texture );
                SDL_UpdateTexture( texture, nullptr, pixels.data(), LiquidMotion::kSize * 4 );
            }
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

    bool Renderer::loadShipSprite( const std::string& path, Sprite& sprite )
    {
        SDL_Surface* surface = SDL_LoadBMP( path.c_str() );
        if( !surface )
        {
            SDL_Log( "Could not load sprite %s: %s", path.c_str(), SDL_GetError() );
            return false;
        }
        // Each picture is a square, so the width of the sheet tells how many there are.
        const int  side      = static_cast<int>( std::lround( static_cast<float>( surface->h ) / kSpriteSheetRows ) );
        const int  pictures  = side > 0 ? surface->w / side : 0;
        const bool isCreated = isShipPictureCount( pictures ) && createSprite( surface, pictures, sprite );
        if( !isShipPictureCount( pictures ) )
            SDL_Log( "Sprite %s does not have 8 or 16 directions.", path.c_str() );
        SDL_DestroySurface( surface );
        return isCreated;
    }

    bool Renderer::loadSprite( const std::string& path, int pictures, Sprite& sprite )
    {
        SDL_Surface* surface = SDL_LoadBMP( path.c_str() );
        if( !surface )
        {
            SDL_Log( "Could not load sprite %s: %s", path.c_str(), SDL_GetError() );
            return false;
        }
        const bool isCreated = createSprite( surface, pictures, sprite );
        SDL_DestroySurface( surface );
        return isCreated;
    }

    bool Renderer::loadSprites()
    {
        // Barracks have no picture, because they cannot be built yet.
        const std::array<std::pair<BuildingType, std::string>, 15> buildings{ {
        { BuildingType::CommandCenter, "commandcentre" },
        { BuildingType::DrillingTower, "drillingtower" },
        { BuildingType::IronMine, "ironmine" },
        { BuildingType::Repair, "repairstation" },
        { BuildingType::Starport, "starport" },
        { BuildingType::Windtrap, "windtrap" },
        { BuildingType::Laboratory, "laboratory" },
        { BuildingType::TradingPost, "tradingpost" },
        { BuildingType::RocketTower, "rockettower" },
        { BuildingType::Refinery, "refinery" },
        { BuildingType::FusionReactor, "fusionreactor" },
        { BuildingType::ResearchCentre, "researchcentre" },
        { BuildingType::LargeStarport, "largestarport" },
        { BuildingType::CannonTower, "cannontower" },
        { BuildingType::ShieldGenerator, "shieldgenerator" },
        } };
        const std::array<std::pair<ShipType, std::string>, 6>      ships{ {
        { ShipType::Scout, "scout" },
        { ShipType::ColonyShip, "colonyship" },
        { ShipType::Fighter, "fighter" },
        { ShipType::Bomber, "bomber" },
        { ShipType::Destroyer, "destroyer" },
        { ShipType::Battleship, "battleship" },
        } };
        // In the order of SiteKind.
        const std::array<std::string, 3> sites{ "orevein", "powersource", "crystalfield" };
        for( std::size_t i = 0; i < sites.size(); ++i )
        {
            if( !loadSprite( "data/Sprites/Sites/" + sites[ i ] + ".bmp", 1, mSiteSprites[ i ] ) )
                return false;
        }
        if( !loadSprite( "data/Sprites/Sites/powersource_lava.bmp", 1, mLavaPowerSource ) )
            return false;
        // In the order of PlanetType, the home biome of the species.
        const std::array<std::string, 4> folders{ "Thea", "Desert", "Vulcanic", "Ice" };
        for( std::size_t i = 0; i < folders.size(); ++i )
        {
            const std::string folder      = "data/Sprites/" + folders[ i ] + "/";
            mSpeciesSprites[ i ].mSpecies = static_cast<PlanetType>( i );
            for( const auto& [ type, name ] : buildings )
            {
                SpeciesSprites& sprites = mSpeciesSprites[ i ];
                if( !loadBuildingSprite( folder + name + ".bmp", sprites.mBuildings[ type ], sprites.mRuins[ type ] ) )
                    return false;
            }
            for( const auto& [ type, name ] : ships )
            {
                if( !loadShipSprite( folder + name + ".bmp", mSpeciesSprites[ i ].mShips[ type ] ) )
                    return false;
            }
        }
        return true;
    }

    SDL_FRect Renderer::pictureArea( const SpeciesSprites& sprites, BuildingType type, const SDL_FRect& area, float tileScreenSize )
    {
        constexpr float           kExtraHeightTiles = 0.75F;
        const auto                it                = sprites.mBuildings.find( type );
        const BuildingDefinition* definition        = buildingDefinition( type );
        if( it == sprites.mBuildings.end() || !definition )
            return area;
        const Sprite& sprite = it->second;
        const float   fitted = std::min( area.w / sprite.mWidth, ( area.h + kExtraHeightTiles * tileScreenSize ) / sprite.mHeight );
        const float   scale  = fitted * pictureScale( *definition, sprites.mSpecies );
        const float   width  = sprite.mWidth * scale;
        const float   height = sprite.mHeight * scale;
        return { area.x + ( area.w - width ) * 0.5F, area.y + area.h - height, width, height };
    }

    void Renderer::setScale( int scale )
    {
        mScale = static_cast<float>( scale );
    }

    void Renderer::setVerticalSync( bool isOn )
    {
        SDL_SetRenderVSync( mRenderer, isOn ? 1 : 0 );
    }

    void Renderer::shutdown()
    {
        mLandscapeQueue.clear();
        dropLandscapes( {} );
        for( LiquidTextures& liquid : mLiquidTextures )
        {
            for( SDL_Texture* const texture : liquid.mTextures )
                SDL_DestroyTexture( texture );
            liquid.mTextures.clear();
        }
        for( SDL_Texture*& image : mPlanetImages )
        {
            if( image )
                SDL_DestroyTexture( image );
            image = nullptr;
        }
        for( Sprite* sprite : { &mSiteSprites[ 0 ], &mSiteSprites[ 1 ], &mSiteSprites[ 2 ], &mLavaPowerSource } )
        {
            SDL_DestroyTexture( sprite->mTexture );
            sprite->mTexture = nullptr;
        }
        for( SpeciesSprites& sprites : mSpeciesSprites )
        {
            for( const auto* buildings : { &sprites.mBuildings, &sprites.mRuins } )
            {
                for( const auto& [ type, sprite ] : *buildings )
                {
                    (void)type;
                    SDL_DestroyTexture( sprite.mTexture );
                }
            }
            for( const auto& [ type, sprite ] : sprites.mShips )
            {
                (void)type;
                SDL_DestroyTexture( sprite.mTexture );
            }
            sprites = {};
        }
        if( mFog )
            SDL_DestroyTexture( mFog );
        mFog = nullptr;
        unloadInterface();
        if( mRenderer )
            SDL_DestroyRenderer( mRenderer );
        mRenderer = nullptr;
    }

    const Renderer::Sprite& Renderer::siteSprite( SiteKind kind, PlanetType type ) const
    {
        return kind == SiteKind::PowerSource && type == PlanetType::Vulcanic ? mLavaPowerSource
                                                                             : mSiteSprites[ static_cast<std::size_t>( kind ) ];
    }

    const Renderer::SpeciesSprites& Renderer::spritesOf( const WorldState& world, const Planet& planet ) const
    {
        return spritesOf( world, planet.mOwnerFactionId != 0 ? planet.mOwnerFactionId : planet.mLastOwnerFactionId );
    }

    const Renderer::SpeciesSprites& Renderer::spritesOf( const WorldState& world, std::uint32_t factionId ) const
    {
        const Faction* faction = world.findFaction( factionId );
        return mSpeciesSprites[ static_cast<std::size_t>( faction ? faction->mSpecies.mHomeworldType : PlanetType::Thea ) ];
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

    bool Renderer::usesFullPicture( const Landscape& landscape, float fullScale ) const
    {
        return landscape.mFull && fullScale * mScale >= kReducedPictureScale;
    }

} // namespace gm
