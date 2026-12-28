#include "render/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <unordered_set>

namespace gm {
namespace {

constexpr double kBuildingFadeStartDiameter = 360.0;
constexpr double kBuildingFadeStartZoom =
    kBuildingFadeStartDiameter / kHomeworldDiameterWorldUnits;
constexpr double kBuildingFullZoom =
    480.0 / kHomeworldDiameterWorldUnits;
constexpr double kSurfaceTransitionStartZoom =
    kBuildingFadeStartDiameter / kHomeworldDiameterWorldUnits;
constexpr int kPlanetSurfaceAtlasGridSize = 12;

} // namespace

bool Renderer::initialize(SDL_Window* window) {
    renderer_ = SDL_CreateRenderer(window, nullptr);
    if (!renderer_) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer_, 1);
    return loadPlanetSurfaceAtlas() && loadPlanetImages() &&
           loadBuildingImage() && loadInterface();
}

bool Renderer::loadPlanetSurfaceAtlas() {
    constexpr std::string_view assetPath = "data/Images/Surfaces/PlanetSurfaceAtlas.bmp";
    SDL_Surface* surface = SDL_LoadBMP(assetPath.data());
    if (!surface) {
        SDL_Log("Could not load planet surface atlas %s: %s", assetPath.data(), SDL_GetError());
        return false;
    }
    constexpr int kAtlasSide = kPlanetSurfaceAtlasGridSize * kPlanetTileGraphicSize;
    if (surface->w != kAtlasSide || surface->h != kAtlasSide) {
        SDL_Log("Planet surface atlas has wrong dimensions");
        SDL_DestroySurface(surface);
        return false;
    }
    const Uint32 transparent = SDL_MapSurfaceRGB(surface, 255, 0, 255);
    SDL_SetSurfaceColorKey(surface, true, transparent);
    planetSurfaceAtlas_ = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_DestroySurface(surface);
    if (!planetSurfaceAtlas_) {
        SDL_Log("Could not create planet surface atlas texture: %s", SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(planetSurfaceAtlas_, SDL_SCALEMODE_NEAREST);
    return true;
}

bool Renderer::loadPlanetImages() {
    constexpr std::array<std::string_view, 4> filenames{
        "thea.bmp", "desert.bmp", "vulcan.bmp", "ice.bmp"};

    for (std::size_t index = 0; index < filenames.size(); ++index) {
        const std::string assetPath = "data/Planets/" + std::string(filenames[index]);
        SDL_Surface* surface = SDL_LoadBMP(assetPath.c_str());
        if (!surface) {
            SDL_Log("Could not load planet image %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        planetImageAspect_[index] = static_cast<float>(surface->w) / static_cast<float>(surface->h);
        const Uint32 transparent = SDL_MapSurfaceRGB(surface, 255, 0, 255);
        SDL_SetSurfaceColorKey(surface, true, transparent);
        planetImages_[index] = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!planetImages_[index]) {
            SDL_Log("Could not create texture for %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(planetImages_[index], SDL_SCALEMODE_NEAREST);
    }
    return true;
}

bool Renderer::loadBuildingImage() {
    struct BuildingAsset {
        BuildingType type;
        std::string_view path;
        Uint32 keyRed;
        Uint32 keyGreen;
        Uint32 keyBlue;
    };
    const std::array<BuildingAsset, 7> buildingAssets{{
        {BuildingType::CommandCenter,
         "data/Buildings/Kommandozentrale.bmp", 111, 67, 44},
        {BuildingType::DrillingTower,
         "data/Images/Interface/Bohrturm.bmp", 204, 204, 204},
        {BuildingType::IronMine,
         "data/Images/Interface/Erzmine.bmp", 204, 204, 204},
        {BuildingType::Barracks,
         "data/Buildings/BARRACKS.bmp", 125, 117, 94},
        {BuildingType::Repair,
         "data/Buildings/REPAIR.bmp", 124, 118, 94},
        {BuildingType::Starport,
         "data/Buildings/STARPORT.bmp", 255, 255, 255},
        {BuildingType::Windtrap,
         "data/Buildings/WINDTRAP.bmp", 255, 255, 255},
    }};

    for (const BuildingAsset& asset : buildingAssets) {
        SDL_Surface* surface = SDL_LoadBMP(asset.path.data());
        if (!surface) {
            SDL_Log("Could not load building image %s: %s",
                    asset.path.data(), SDL_GetError());
            return false;
        }
        const Uint32 transparent =
            SDL_MapSurfaceRGB(surface, asset.keyRed,
                              asset.keyGreen, asset.keyBlue);
        SDL_SetSurfaceColorKey(surface, true, transparent);
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!texture) {
            SDL_Log("Could not create building texture %s: %s",
                    asset.path.data(), SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        buildingImages_[asset.type] = texture;
    }
    return true;
}

SDL_Texture* Renderer::buildingImage(BuildingType type) const {
    const auto it = buildingImages_.find(type);
    return it == buildingImages_.end() ? nullptr : it->second;
}

bool Renderer::loadInterface() {
    const auto loadTexture = [&](const char* path, SDL_Texture*& texture,
                                 bool magentaKey) {
        SDL_Surface* surface = SDL_LoadBMP(path);
        if (!surface) {
            SDL_Log("Could not load interface image %s: %s", path, SDL_GetError());
            return false;
        }
        if (magentaKey) {
            const Uint32 transparent = SDL_MapSurfaceRGB(surface, 255, 0, 255);
            SDL_SetSurfaceColorKey(surface, true, transparent);
        }
        texture = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!texture) {
            SDL_Log("Could not create interface texture %s: %s", path, SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        return true;
    };

    return loadTexture("data/Images/Interface/interface_bottom.bmp",
                       interfaceBottomImage_, false) &&
           loadTexture("data/Images/Interface/Interface_Button.bmp",
                       interfaceButtonImage_, false);
}

void Renderer::drawInterface(const GameContext& context) {
    const UiRect& panel = context.bottomPanel.panelRect();
    const SDL_FRect panelRect{panel.x, panel.y, panel.width, panel.height};
    SDL_RenderTexture(renderer_, interfaceBottomImage_, nullptr, &panelRect);

    const Faction& faction = context.world.localFaction();
    SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
    SDL_RenderDebugTextFormat(
        renderer_, 20.0F, panel.y + 12.0F,
        "Credits: %d",
        faction.resources.credits);

    const auto drawActionButton = [&](const InterfaceButton& button,
                                      SDL_Texture* icon, bool active) {
        const SDL_FRect frame{button.rect.x, button.rect.y,
                              button.rect.width, button.rect.height};
        SDL_RenderTexture(renderer_, interfaceButtonImage_, nullptr, &frame);
        if (active) {
            SDL_SetRenderDrawColor(renderer_, 255, 210, 70, 255);
            const SDL_FRect activeRect{frame.x - 2.0F, frame.y - 2.0F,
                                       frame.w + 4.0F, frame.h + 4.0F};
            SDL_RenderRect(renderer_, &activeRect);
        }
        if (icon) {
            SDL_FRect iconRect{frame.x + 8.0F, frame.y + 8.0F,
                               frame.w - 16.0F, frame.h - 16.0F};
            SDL_RenderTexture(renderer_, icon, nullptr, &iconRect);
        }
    };

    for (const InterfaceButton& button : context.bottomPanel.buttons()) {
        if (button.action == InterfaceAction::Colonize) {
            drawActionButton(button,
                             buildingImage(BuildingType::CommandCenter),
                             context.interface.mode == InterfaceMode::Colonize);
        } else if (button.action == InterfaceAction::PlaceBuilding) {
            SDL_Texture* icon =
                button.buildingType
                    ? buildingImage(*button.buildingType)
                    : nullptr;
            drawActionButton(
                button, icon,
                context.interface.buildingPlacementType == button.buildingType);
        }
    }
}

void Renderer::drawCircle(float x, float y, float radius) {
    constexpr int segments = 48;
    float previousX = x + radius;
    float previousY = y;
    for (int i = 1; i <= segments; ++i) {
        const float angle = static_cast<float>(i) * 6.28318530718F / static_cast<float>(segments);
        const float nextX = x + std::cos(angle) * radius;
        const float nextY = y + std::sin(angle) * radius;
        SDL_RenderLine(renderer_, previousX, previousY, nextX, nextY);
        previousX = nextX;
        previousY = nextY;
    }
}

void Renderer::drawLine(const Vec2& a, const Vec2& b) {
    SDL_RenderLine(renderer_, static_cast<float>(a.x), static_cast<float>(a.y),
                   static_cast<float>(b.x), static_cast<float>(b.y));
}

void Renderer::drawPlanetSurface(const Planet& planet, const PlanetMap& map, const Camera& camera,
                                 float opacity) {
    if (map.size < 1 || map.size > kMaxPlanetMapSize) return;
    float tintRed = 1.0F;
    float tintGreen = 1.0F;
    float tintBlue = 1.0F;
    switch (planet.type) {
        case PlanetType::Thea: break;
        case PlanetType::Desert:
            tintRed = 1.0F;
            tintGreen = 0.88F;
            tintBlue = 0.68F;
            break;
        case PlanetType::Vulcanic:
            tintRed = 1.0F;
            tintGreen = 0.58F;
            tintBlue = 0.43F;
            break;
        case PlanetType::Ice:
            tintRed = 0.70F;
            tintGreen = 0.87F;
            tintBlue = 1.0F;
            break;
    }
    // The source grid fits inside the planet's compact world-space diameter.
    const double tileWorldSize = (planet.radius * 2.0) / static_cast<double>(map.size);
    const float tileScreenSize = static_cast<float>(tileWorldSize * camera.zoom);

    for (int y = 0; y < map.size; ++y) {
        for (int x = 0; x < map.size; ++x) {
            if (!planetMapTileIsWithinPlanet(planet, map, x, y)) continue;

            const PlanetMapTile& tile = map.at(x, y);
            const Vec2 screen = camera.worldToScreen({planet.position.x + (static_cast<double>(x) * tileWorldSize) - planet.radius,
                                                       planet.position.y + (static_cast<double>(y) * tileWorldSize) - planet.radius});
            if (screen.x > camera.screenWidth || screen.y > camera.screenHeight ||
                screen.x + tileScreenSize < 0.0F || screen.y + tileScreenSize < 0.0F) continue;

            const SDL_FRect destination{static_cast<float>(screen.x), static_cast<float>(screen.y),
                                        tileScreenSize, tileScreenSize};
            const std::size_t atlasIndex = tile.surfaceTileIndex <
                                                   kPlanetSurfaceAtlasGridSize * kPlanetSurfaceAtlasGridSize
                                               ? tile.surfaceTileIndex
                                               : 0;
            const SDL_FRect source{
                static_cast<float>((atlasIndex % kPlanetSurfaceAtlasGridSize) * kPlanetTileGraphicSize),
                static_cast<float>((atlasIndex / kPlanetSurfaceAtlasGridSize) * kPlanetTileGraphicSize),
                static_cast<float>(kPlanetTileGraphicSize),
                static_cast<float>(kPlanetTileGraphicSize)};
            SDL_SetTextureColorModFloat(planetSurfaceAtlas_, tintRed, tintGreen, tintBlue);
            SDL_SetTextureAlphaModFloat(planetSurfaceAtlas_, opacity);
            SDL_RenderTexture(renderer_, planetSurfaceAtlas_, &source, &destination);
        }
    }
    SDL_SetTextureAlphaModFloat(planetSurfaceAtlas_, 1.0F);
    SDL_SetTextureColorModFloat(planetSurfaceAtlas_, 1.0F, 1.0F, 1.0F);
}

void Renderer::drawStars(const Camera& camera) {
    SDL_SetRenderDrawColor(renderer_, 45, 54, 75, 255);
    for (int x = 0; x < camera.screenWidth; x += 97) {
        for (int y = 0; y < camera.screenHeight; y += 113) {
            SDL_RenderPoint(renderer_, static_cast<float>((x * 37 + y * 13) % camera.screenWidth),
                            static_cast<float>((y * 19 + x * 7) % camera.screenHeight));
        }
    }
}

void Renderer::drawGalaxyAndPlanets(
    const GameContext& context,
    double& homeworldScreenDiameter,
    const Planet*& homeworldPlanet) {
    const Galaxy& galaxy = context.world.galaxy;
    const Camera& camera = context.presentation.camera;
    const Faction& localFaction = context.world.localFaction();
    const std::unordered_set<std::uint32_t> discovered(
        localFaction.discoveredPlanetIds.begin(),
        localFaction.discoveredPlanetIds.end());
    homeworldScreenDiameter = kHomeworldDiameterWorldUnits * camera.zoom;
    homeworldPlanet = nullptr;
    for (const Planet& planet : galaxy.planets()) {
        if (!discovered.contains(planet.id)) continue;
        const Vec2 screen = camera.worldToScreen(planet.position);
        const double diameter = planet.radius * 2.0 * camera.zoom;
        if (planet.isHomeworld) {
            homeworldScreenDiameter = diameter;
            homeworldPlanet = &planet;
        }
        const auto mapIt = context.world.planetMaps.find(planet.id);
        const PlanetMap* planetMap = mapIt == context.world.planetMaps.end() ? nullptr : &mapIt->second;
        const std::size_t imageIndex = static_cast<std::size_t>(planet.type);
        SDL_Texture* planetImage = planetImages_[imageIndex];
        const double imageAspect = planetImageAspect_[imageIndex];
        const float imageHalfWidth = static_cast<float>(std::max(diameter * imageAspect, 8.0) * 0.5);
        const float imageHalfHeight = static_cast<float>(std::max(diameter, 8.0) * 0.5);
        if (screen.x < -imageHalfWidth - 5 || screen.y < -imageHalfHeight - 5 ||
            screen.x > camera.screenWidth + imageHalfWidth + 5 ||
            screen.y > camera.screenHeight + imageHalfHeight + 5) continue;

        const float imageWidth = std::max(static_cast<float>(diameter * imageAspect), 8.0F);
        const float imageHeight = std::max(static_cast<float>(diameter), 8.0F);
        const SDL_FRect imageRect{static_cast<float>(screen.x) - imageWidth * 0.5F,
                                  static_cast<float>(screen.y) - imageHeight * 0.5F,
                                  imageWidth, imageHeight};

        if (planetMap && camera.zoom < kZoomLevel2) {
            const float tileOpacity = static_cast<float>(std::clamp(
                (camera.zoom - kSurfaceTransitionStartZoom) /
                    (kZoomLevel2 - kSurfaceTransitionStartZoom),
                0.0, 1.0));
            // Fade both representations with the same progress so coast tiles
            // cannot appear ahead of the rest of the planetary surface.
            const float imageOpacity = 1.0F - tileOpacity;
            if (imageOpacity > 0.0F) {
                SDL_SetTextureAlphaModFloat(planetImage, imageOpacity);
                SDL_RenderTexture(renderer_, planetImage, nullptr, &imageRect);
            }
            SDL_SetTextureAlphaModFloat(planetImage, 1.0F);
            // Do not submit surface tiles while fully in the planet-image view.
            // Some backends still show keyed edge pixels when a texture is
            // submitted with zero alpha, which leaks coast fragments in galaxy view.
            if (tileOpacity > 0.0F) {
                drawPlanetSurface(planet, *planetMap, camera, tileOpacity);
            }
            continue;
        }

        if (planetMap) {
            drawPlanetSurface(planet, *planetMap, camera, 1.0F);
            continue;
        }

        SDL_RenderTexture(renderer_, planetImage, nullptr, &imageRect);
    }
}

void Renderer::drawPlacementPreview(
    const GameContext& context,
    const Planet* homeworldPlanet) {
    if (!context.placementPreview) return;
    const PlacementPreview& placementPreview = *context.placementPreview;
    const Planet* previewPlanet = placementPreview.planetId
                                      ? context.world.galaxy.findPlanet(*placementPreview.planetId)
                                      : homeworldPlanet;
    if (!previewPlanet) return;
    const auto previewMapIt = context.world.planetMaps.find(previewPlanet->id);
    if (previewMapIt == context.world.planetMaps.end()) return;
    const PlanetMap& previewMap = previewMapIt->second;
    if (previewMap.size < 1 || previewMap.size > kMaxPlanetMapSize) return;

    const double tileWorldSize =
        (previewPlanet->radius * 2.0) / previewMap.size;
    const float tileScreenSize =
        static_cast<float>(tileWorldSize * context.presentation.camera.zoom);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    const SDL_Color placementColor = placementPreview.canPlace
                                         ? SDL_Color{45, 230, 90, 112}
                                         : SDL_Color{245, 45, 45, 140};
    SDL_SetRenderDrawColor(renderer_, placementColor.r, placementColor.g,
                           placementColor.b, placementColor.a);
    for (const TileOffset& offset : placementPreview.building.footprint) {
        const int tileX = placementPreview.building.tileX + offset.x;
        const int tileY = placementPreview.building.tileY + offset.y;
        const Vec2 screen = context.presentation.camera.worldToScreen(
            {previewPlanet->position.x - previewPlanet->radius +
                 tileX * tileWorldSize,
             previewPlanet->position.y - previewPlanet->radius +
                 tileY * tileWorldSize});
        const SDL_FRect tileRect{static_cast<float>(screen.x),
                                 static_cast<float>(screen.y),
                                 tileScreenSize, tileScreenSize};
        SDL_RenderFillRect(renderer_, &tileRect);
    }
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
}

void Renderer::drawBuildings(const GameContext& context) {
    const Faction& localFaction = context.world.localFaction();
    const std::unordered_set<std::uint32_t> discovered(
        localFaction.discoveredPlanetIds.begin(),
        localFaction.discoveredPlanetIds.end());
    for (const Planet& planet : context.world.galaxy.planets()) {
        if (!discovered.contains(planet.id)) continue;
        const auto mapIt = context.world.planetMaps.find(planet.id);
        const auto buildingsIt = context.world.buildings.find(planet.id);
        if (mapIt == context.world.planetMaps.end() ||
            buildingsIt == context.world.buildings.end()) continue;
        const PlanetMap& planetMap = mapIt->second;
        if (planetMap.size < 1 || planetMap.size > kMaxPlanetMapSize) continue;

        if (context.presentation.camera.zoom <= kBuildingFadeStartZoom) continue;
        const float buildingOpacity = static_cast<float>(std::clamp(
            (context.presentation.camera.zoom - kBuildingFadeStartZoom) /
                (kBuildingFullZoom - kBuildingFadeStartZoom),
            0.0, 1.0));
        const float buildingScreenSize = static_cast<float>(
            (planet.radius * 2.0 / planetMap.size) * context.presentation.camera.zoom);
        for (const BuildingInstance& building : buildingsIt->second) {
            if (building.visualWidthTiles <= 0.0F ||
                building.visualHeightTiles <= 0.0F) continue;
            const double buildingWorldX =
                planetMapTileCenter(planet, planetMap,
                                    building.tileX, building.tileY).x +
                building.visualPivotOffsetXTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const double buildingWorldY =
                planetMapTileCenter(planet, planetMap,
                                    building.tileX, building.tileY).y +
                building.visualPivotOffsetYTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const Vec2 screen = context.presentation.camera.worldToScreen(
                {buildingWorldX, buildingWorldY});
            const float buildingWidth =
                buildingScreenSize * building.visualWidthTiles;
            const float buildingHeight =
                buildingScreenSize * building.visualHeightTiles;
            const SDL_FRect destination{
                static_cast<float>(screen.x) - buildingWidth * 0.5F,
                static_cast<float>(screen.y) - buildingHeight * 0.5F,
                buildingWidth, buildingHeight};
            SDL_Texture* texture = buildingImage(building.type);
            if (!texture) continue;
            SDL_SetTextureAlphaModFloat(texture, buildingOpacity);
            SDL_RenderTexture(renderer_, texture,
                              nullptr, &destination);
        }

        const auto constructionIt =
            context.world.constructionQueues.find(planet.id);
        if (constructionIt != context.world.constructionQueues.end()) {
            const ConstructionOrder& order = constructionIt->second;
            const BuildingInstance& building = order.building;
            if (order.factionId != context.world.localFactionId) {
                SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer_, 120, 120, 120, 90);
                for (const TileOffset& offset : building.footprint) {
                    const int tileX = building.tileX + offset.x;
                    const int tileY = building.tileY + offset.y;
                    const Vec2 tileScreen =
                        context.presentation.camera.worldToScreen(
                            planetMapTileCenter(
                                planet, planetMap, tileX, tileY));
                    const float tileScreenSize = static_cast<float>(
                        (planet.radius * 2.0 / planetMap.size) *
                        context.presentation.camera.zoom);
                    const SDL_FRect tileRect{
                        static_cast<float>(tileScreen.x -
                                            tileScreenSize * 0.5F),
                        static_cast<float>(tileScreen.y -
                                            tileScreenSize * 0.5F),
                        tileScreenSize, tileScreenSize};
                    SDL_RenderFillRect(renderer_, &tileRect);
                }
                SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
                continue;
            }
            const double buildingWorldX =
                planetMapTileCenter(planet, planetMap,
                                    building.tileX, building.tileY).x +
                building.visualPivotOffsetXTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const double buildingWorldY =
                planetMapTileCenter(planet, planetMap,
                                    building.tileX, building.tileY).y +
                building.visualPivotOffsetYTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const Vec2 screen =
                context.presentation.camera.worldToScreen(
                    {buildingWorldX, buildingWorldY});
            const float buildingWidth =
                buildingScreenSize * building.visualWidthTiles;
            const float buildingHeight =
                buildingScreenSize * building.visualHeightTiles;
            const SDL_FRect destination{
                static_cast<float>(screen.x) - buildingWidth * 0.5F,
                static_cast<float>(screen.y) - buildingHeight * 0.5F,
                buildingWidth, buildingHeight};
            SDL_Texture* texture = buildingImage(building.type);
            if (!texture) continue;
            SDL_SetTextureColorModFloat(
                texture, 0.55F, 0.55F, 0.55F);
            SDL_SetTextureAlphaModFloat(
                texture, buildingOpacity * 0.72F);
            SDL_RenderTexture(
                renderer_, texture, nullptr, &destination);
            SDL_SetTextureColorModFloat(texture, 1.0F, 1.0F, 1.0F);
            SDL_SetTextureAlphaModFloat(texture, 1.0F);
        }
        if (context.placementPreview &&
            context.placementPreview->canPlace &&
            ((!context.placementPreview->planetId && planet.isHomeworld) ||
             (context.placementPreview->planetId &&
              *context.placementPreview->planetId == planet.id))) {
            const SurfaceBuilding& previewBuilding =
                context.placementPreview->building;
            const double previewWorldX =
                planetMapTileCenter(planet, planetMap,
                                    previewBuilding.tileX,
                                    previewBuilding.tileY).x +
                previewBuilding.visualPivotOffsetXTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const double previewWorldY =
                planetMapTileCenter(planet, planetMap,
                                    previewBuilding.tileX,
                                    previewBuilding.tileY).y +
                previewBuilding.visualPivotOffsetYTiles *
                    (planet.radius * 2.0 / planetMap.size);
            const Vec2 screen = context.presentation.camera.worldToScreen(
                {previewWorldX, previewWorldY});
            const float buildingWidth =
                buildingScreenSize * previewBuilding.visualWidthTiles;
            const float buildingHeight =
                buildingScreenSize * previewBuilding.visualHeightTiles;
            const SDL_FRect destination{
                static_cast<float>(screen.x) - buildingWidth * 0.5F,
                static_cast<float>(screen.y) - buildingHeight * 0.5F,
                buildingWidth, buildingHeight};
            SDL_Texture* texture =
                buildingImage(context.placementPreview->type);
            if (!texture) continue;
            SDL_SetTextureAlphaModFloat(texture, buildingOpacity);
            SDL_RenderTexture(renderer_, texture,
                              nullptr, &destination);
        }
    }
    for (const auto& [type, texture] : buildingImages_) {
        (void)type;
        SDL_SetTextureAlphaModFloat(texture, 1.0F);
    }
}

void Renderer::drawShips(const GameContext& context) {
    const Camera& camera = context.presentation.camera;
    for (const auto& [shipId, ship] : context.world.ships) {
        (void)shipId;
        const Vec2 screen = camera.worldToScreen(ship.position);
        if (screen.x < -20.0F || screen.y < -20.0F ||
            screen.x > camera.screenWidth + 20.0F ||
            screen.y > camera.screenHeight + 20.0F) continue;

        if (ship.hasDestination) {
            const Vec2 destinationScreen =
                camera.worldToScreen(ship.destination);
            SDL_SetRenderDrawColor(renderer_, 100, 190, 240, 255);
            drawLine(screen, destinationScreen);
            drawCircle(static_cast<float>(destinationScreen.x),
                       static_cast<float>(destinationScreen.y), 5.0F);
        }

        SDL_SetRenderDrawColor(renderer_, 240, 240, 245, 255);
        const float sx = static_cast<float>(screen.x);
        const float sy = static_cast<float>(screen.y);
        const float r = std::max(
            7.0F, static_cast<float>(ship.radius * camera.zoom));
        SDL_RenderLine(renderer_, sx, sy - r, sx - r * 0.72F, sy + r * 0.75F);
        SDL_RenderLine(renderer_, sx - r * 0.72F, sy + r * 0.75F,
                       sx + r * 0.72F, sy + r * 0.75F);
        SDL_RenderLine(renderer_, sx + r * 0.72F, sy + r * 0.75F, sx, sy - r);
    }
}

void Renderer::draw(const GameContext& context) {
    SDL_SetRenderDrawColor(renderer_, 5, 8, 20, 255);
    SDL_RenderClear(renderer_);

    drawStars(context.presentation.camera);
    double homeworldScreenDiameter = kHomeworldDiameterWorldUnits *
                                     context.presentation.camera.zoom;
    const Planet* homeworldPlanet = nullptr;
    drawGalaxyAndPlanets(context, homeworldScreenDiameter, homeworldPlanet);
    drawPlacementPreview(context, homeworldPlanet);
    drawBuildings(context);
    drawShips(context);
    drawInterface(context);
    SDL_RenderPresent(renderer_);
}
void Renderer::shutdown() {
    if (planetSurfaceAtlas_) SDL_DestroyTexture(planetSurfaceAtlas_);
    planetSurfaceAtlas_ = nullptr;
    for (SDL_Texture*& image : planetImages_) {
        if (image) SDL_DestroyTexture(image);
        image = nullptr;
    }
    for (const auto& [type, texture] : buildingImages_) {
        (void)type;
        if (texture) SDL_DestroyTexture(texture);
    }
    buildingImages_.clear();
    if (interfaceBottomImage_) SDL_DestroyTexture(interfaceBottomImage_);
    interfaceBottomImage_ = nullptr;
    if (interfaceButtonImage_) SDL_DestroyTexture(interfaceButtonImage_);
    interfaceButtonImage_ = nullptr;
    if (renderer_) SDL_DestroyRenderer(renderer_);
    renderer_ = nullptr;
}

} // namespace gm
