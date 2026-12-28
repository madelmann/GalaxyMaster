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
        bool initialize( SDL_Window* window );
        void draw( const GameContext& context );
        void drawStartScreen( const StartScreen& screen, const StartScreenState& state, int screenWidth, int screenHeight );
        void shutdown();

     private:
        SDL_Renderer*                                  renderer_{ nullptr };
        std::array<SDL_Texture*, 4>                    planetImages_{};
        std::array<float, 4>                           planetImageAspect_{};
        SDL_Texture*                                   planetSurfaceAtlas_{ nullptr };
        std::unordered_map<BuildingType, SDL_Texture*> buildingImages_;
        struct InterfaceTextures
        {
            SDL_Texture* top{ nullptr };
            SDL_Texture* topRight{ nullptr };
            SDL_Texture* bottomLeft{ nullptr };
            SDL_Texture* bottomMiddle{ nullptr };
            SDL_Texture* bottomRight{ nullptr };
            SDL_Texture* buttonFrame{ nullptr };
            SDL_Texture* colonizeIcon{ nullptr };
            SDL_Texture* planetSelection{ nullptr };
            SDL_Texture* buildingSelection{ nullptr };
            SDL_Texture* arrowLeft{ nullptr };
            SDL_Texture* arrowLeftHover{ nullptr };
            SDL_Texture* arrowRight{ nullptr };
            SDL_Texture* arrowRightHover{ nullptr };
            SDL_Texture* smallText{ nullptr }; // Render target for drawSmallText.
        };
        InterfaceTextures interface_;
        void              drawCircle( float x, float y, float radius );
        void              drawLine( const Vec2& a, const Vec2& b );
        void              drawPlanetSurface( const Planet& planet, const PlanetMap& map, const Camera& camera, float opacity );
        bool              loadPlanetSurfaceAtlas();
        bool              loadPlanetImages();
        bool              loadBuildingImage();
        SDL_Texture*      buildingImage( BuildingType type ) const;
        void drawBuildingInstance( const Planet& planet, const PlanetMap& planetMap, const SurfaceBuilding& building, const Camera& camera,
                                   float buildingScreenSize, float opacity, SDL_Texture* texture,
                                   std::optional<std::array<float, 3>> colorMod ) const;
        void drawConstructionProgress( const Planet& planet, const PlanetMap& planetMap, const ConstructionOrder& order,
                                       const Camera& camera, float tileScreenSize, float opacity );
        void drawStars( const Camera& camera );
        void drawGalaxyAndPlanets( const GameContext& context );
        void drawPlacementPreview( const GameContext& context );
        void drawBuildings( const GameContext& context );
        void drawShips( const GameContext& context );

        // Implemented in RendererInterface.cpp.
        bool loadInterface();
        void unloadInterface();
        void drawText( float x, float y, const std::string& text, SDL_Color color );
        void drawSmallText( float x, float y, const std::string& text, SDL_Color color );
        void drawOutlinedText( float x, float y, const std::string& text, SDL_Color color );
        void drawPlanetSelection( const GameContext& context );
        void drawBuildingSelection( const GameContext& context );
        void drawPlanetOverviews( const GameContext& context );
        void drawInterface( const GameContext& context );
        void drawResearchButton( const GameContext& context );
        void drawResearchWindow( const GameContext& context );
        void drawActionHint( const GameContext& context );
        void drawTopBar( const GameContext& context );
        void drawInfoBox( const GameContext& context );
        void drawPlanetInfo( const GameContext& context, const Planet& planet );
        void drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                               const ConstructionOrder* order );
        void drawBuildQueue( const GameContext& context, const Planet& planet );
        void drawBuildMenu( const GameContext& context );
        void drawDetails( const GameContext& context, const std::string& text );
        void drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color );

        // Implemented in RendererStartScreen.cpp.
        void drawScaledText( float centerX, float y, int scale, const std::string& text, SDL_Color color );
    };

} // namespace gm
