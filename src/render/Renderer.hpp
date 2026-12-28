#pragma once

// library includes
#include <SDL3/SDL.h>
#include <array>
#include <optional>
#include <string>
#include <unordered_map>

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
            SDL_Texture* mColonizeIcon{ nullptr };
            SDL_Texture* mPlanetSelection{ nullptr };
            SDL_Texture* mBuildingSelection{ nullptr };
            SDL_Texture* mArrowLeft{ nullptr };
            SDL_Texture* mArrowLeftHover{ nullptr };
            SDL_Texture* mArrowRight{ nullptr };
            SDL_Texture* mArrowRightHover{ nullptr };
            SDL_Texture* mSmallText{ nullptr }; // Render target for drawSmallText.
        };

        // --- Buildings ---
        SDL_Texture* buildingImage( BuildingType type ) const;
        void drawBuildingInstance( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building, const Camera& camera,
                                   float buildingScreenSize, float opacity, SDL_Texture* texture,
                                   std::optional<std::array<float, 3>> colorMod ) const;
        void drawBuildings( const GameContext& context );
        void drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, const ConstructionOrder& order,
                                       const Camera& camera, float tileScreenSize, float opacity );
        void drawPlacementPreview( const GameContext& context );
        bool loadBuildingImage();

        // --- Galaxy and planets ---
        void drawGalaxyAndPlanets( const GameContext& context );
        void drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity );
        void drawStars( const Camera& camera );
        bool loadPlanetImages();
        bool loadPlanetSurfaceAtlas();

        // --- Interface: construction ---
        void drawActionHint( const GameContext& context );
        void drawBuildMenu( const GameContext& context );
        void drawDetails( const GameContext& context, const std::string& text );

        // --- Interface: frame ---
        void drawInterface( const GameContext& context );
        void drawTopBar( const GameContext& context );
        bool loadInterface();
        void unloadInterface();

        // --- Interface: info box ---
        void drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                               const ConstructionOrder* order );
        void drawBuildQueue( const GameContext& context, const Planet& planet );
        void drawInfoBox( const GameContext& context );
        void drawPlanetInfo( const GameContext& context, const Planet& planet );

        // --- Interface: map overlays ---
        void drawBuildingSelection( const GameContext& context );
        void drawPlanetOverviews( const GameContext& context );
        void drawPlanetSelection( const GameContext& context );

        // --- Interface: research ---
        void drawResearchButton( const GameContext& context );
        void drawResearchWindow( const GameContext& context );

        // --- Interface: text ---
        void drawOutlinedText( float x, float y, const std::string& text, SDL_Color color );
        void drawSmallText( float x, float y, const std::string& text, SDL_Color color );
        void drawText( float x, float y, const std::string& text, SDL_Color color );
        void drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color );

        // --- Shapes ---
        void drawCircle( float x, float y, float radius );
        void drawLine( const Vec2& a, const Vec2& b );

        // --- Ships ---
        void drawShips( const GameContext& context );

        // --- Start screen ---
        void drawScaledText( float centerX, float y, int scale, const std::string& text, SDL_Color color );

        std::unordered_map<BuildingType, SDL_Texture*> mBuildingImages;
        InterfaceTextures                              mInterface;
        std::array<float, 4>                           mPlanetImageAspect{};
        std::array<SDL_Texture*, 4>                    mPlanetImages{};
        SDL_Texture*                                   mPlanetSurfaceAtlas{ nullptr };
        SDL_Renderer*                                  mRenderer{ nullptr };
        float                                          mScale{ 1.0F };
    };

} // namespace gm
