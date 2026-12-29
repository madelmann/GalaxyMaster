#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// project includes
#include "core/GameContext.hpp"
#include "ui/StartScreen.hpp"

namespace gm
{

    class Renderer
    {
     public:
        void draw( const GameContext& context );
        void drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight );
        bool initialize( SDL_Window* window );
        // Enlarges the whole picture by this factor from the next frame on.
        void setScale( int scale );
        void shutdown();

     private:
        struct InterfaceTextures
        {
            SDL_Texture* mTop{ nullptr };
            SDL_Texture* mTopRight{ nullptr };
            SDL_Texture* mBottomLeft{ nullptr };
            SDL_Texture* mBottomMiddle{ nullptr };
            SDL_Texture* mBottomRight{ nullptr };
            SDL_Texture* mButtonFrame{ nullptr };
            SDL_Texture* mPlanetSelection{ nullptr };
            SDL_Texture* mBuildingSelection{ nullptr };
            SDL_Texture* mArrowLeft{ nullptr };
            SDL_Texture* mArrowLeftHover{ nullptr };
            SDL_Texture* mArrowRight{ nullptr };
            SDL_Texture* mArrowRightHover{ nullptr };
            SDL_Texture* mSmallText{ nullptr }; // Render target for drawSmallText.
        };

        struct ShipImage
        {
            SDL_Texture* mTexture{ nullptr };
            float        mFrameSize{ 0.0F }; // Square frames, one column per heading.
        };

        // --- Buildings ---
        SDL_Texture* buildingImage( BuildingType type ) const;
        void drawBuildingInstance( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building, const Camera& camera,
                                   float buildingScreenSize, float opacity, SDL_Texture* texture,
                                   std::optional<std::array<float, 3>> colorMod ) const;
        void drawBuildings( const GameContext& context );
        void drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, double progress, const SurfaceBuilding& building,
                                       const Camera& camera, float tileScreenSize, float opacity );
        void drawPlacementPreview( const GameContext& context );
        bool loadBuildingImage();

        // --- Galaxy and planets ---
        void drawFog( const GameContext& context );
        void drawGalaxyAndPlanets( const GameContext& context );
        void drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity );
        void drawStars( const Camera& camera );
        bool loadPlanetImages();
        bool loadPlanetSurfaceAtlas();
        // Copies what the player has explored into the fog texture.
        void updateFog( const ExploredMap& explored );

        // --- Interface: construction ---
        void drawActionHint( const GameContext& context );
        void drawBuildMenu( const GameContext& context );
        void drawDetails( const GameContext& context, const std::string& text );

        // --- Interface: frame ---
        void drawInterface( const GameContext& context );
        void drawMinimap( const GameContext& context );
        void drawTopBar( const GameContext& context );
        bool loadInterface();
        void unloadInterface();

        // --- Interface: info box ---
        void drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                               const ConstructionOrder* order );
        // Writes the first two names beside their cancel buttons.
        void drawBuildQueue( const GameContext& context, const std::vector<std::string>& names );
        void drawInfoBox( const GameContext& context );
        void drawPlanetInfo( const GameContext& context, const Planet& planet );
        void drawShipInfo( const GameContext& context, const Ship& ship );
        void drawShipsInfo( const GameContext& context );

        // --- Interface: map overlays ---
        void drawBuildingSelection( const GameContext& context );
        void drawPlanetOverviews( const GameContext& context );
        void drawPlanetSelection( const GameContext& context );

        // --- Interface: research ---
        void drawResearchButton( const GameContext& context );
        void drawResearchWindow( const GameContext& context );

        // --- Interface: result ---
        void drawResultWindow( const GameContext& context );

        // --- Interface: text ---
        void drawOutlinedText( float x, float y, const std::string& text, SDL_Color color );
        void drawSmallText( float x, float y, const std::string& text, SDL_Color color );
        void drawText( float x, float y, const std::string& text, SDL_Color color );
        void drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color );

        // --- Shapes ---
        void drawCircle( float x, float y, float radius );
        void drawLine( const Vec2& a, const Vec2& b );

        // --- Ships ---
        void drawHitPoints( double hitPoints, double maximum, const SDL_FRect& area );
        void drawSelectionBox( const GameContext& context );
        void drawShips( const GameContext& context );
        void drawShots( const GameContext& context );
        bool loadShipImages();

        // --- Start screen ---
        void drawScaledText( float centerX, float y, int scale, const std::string& text, SDL_Color color );

        std::unordered_map<BuildingType, SDL_Texture*> mBuildingImages;
        SDL_Texture*                                   mFog{ nullptr }; // One pixel per explored cell.
        InterfaceTextures                              mInterface;
        std::array<float, 4>                           mPlanetImageAspect{};
        std::array<SDL_Texture*, 4>                    mPlanetImages{};
        SDL_Texture*                                   mPlanetSurfaceAtlas{ nullptr };
        SDL_Renderer*                                  mRenderer{ nullptr };
        float                                          mScale{ 1.0F };
        std::unordered_map<ShipType, ShipImage>        mShipImages;
    };

} // namespace gm
