#pragma once

#include "core/GameContext.hpp"
#include <SDL3/SDL.h>
#include <array>
#include <optional>
#include <unordered_map>
#include <string>

namespace gm {

class Renderer {
public:
    bool initialize(SDL_Window* window);
    void draw(const GameContext& context);
    void shutdown();

private:
    SDL_Renderer* renderer_{nullptr};
    std::array<SDL_Texture*, 4> planetImages_{};
    std::array<float, 4> planetImageAspect_{};
    SDL_Texture* planetSurfaceAtlas_{nullptr};
    std::unordered_map<BuildingType, SDL_Texture*> buildingImages_;
    struct InterfaceTextures {
        SDL_Texture* top{nullptr};
        SDL_Texture* topRight{nullptr};
        SDL_Texture* bottomLeft{nullptr};
        SDL_Texture* bottomMiddle{nullptr};
        SDL_Texture* bottomRight{nullptr};
        SDL_Texture* buttonFrame{nullptr};
        SDL_Texture* colonizeIcon{nullptr};
        SDL_Texture* planetSelection{nullptr};
    };
    InterfaceTextures interface_;
    void drawCircle(float x, float y, float radius);
    void drawLine(const Vec2& a, const Vec2& b);
    void drawPlanetSurface(const Planet& planet, const PlanetMap& map, const Camera& camera,
                           float opacity);
    bool loadPlanetSurfaceAtlas();
    bool loadPlanetImages();
    bool loadBuildingImage();
    SDL_Texture* buildingImage(BuildingType type) const;
    void drawBuildingInstance(const Planet& planet, const PlanetMap& planetMap,
                              const SurfaceBuilding& building, const Camera& camera,
                              float buildingScreenSize, float opacity,
                              SDL_Texture* texture,
                              std::optional<std::array<float, 3>> colorMod) const;
    void drawStars(const Camera& camera);
    void drawGalaxyAndPlanets(const GameContext& context,
                              double& homeworldScreenDiameter,
                              const Planet*& homeworldPlanet);
    void drawPlacementPreview(const GameContext& context,
                              const Planet* homeworldPlanet);
    void drawBuildings(const GameContext& context);
    void drawShips(const GameContext& context);

    // Implemented in RendererInterface.cpp.
    bool loadInterface();
    void unloadInterface();
    void drawText(float x, float y, const std::string& text, SDL_Color color);
    void drawOutlinedText(float x, float y, const std::string& text, SDL_Color color);
    void drawPlanetSelection(const GameContext& context);
    void drawInterface(const GameContext& context);
    void drawTopBar(const GameContext& context);
    void drawPlanetInfo(const GameContext& context);
    void drawBuildMenu(const GameContext& context);
};

} // namespace gm
