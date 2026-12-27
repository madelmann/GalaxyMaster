#include "render/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <unordered_set>

namespace gm {
namespace {

constexpr double kFarPlanetImageMaxDiameter = kZoomLevel3 * kHomeworldDiameterWorldUnits;
constexpr double kSurfaceTransitionStartDiameter = kFarPlanetImageMaxDiameter;
constexpr double kSurfaceTransitionEndDiameter = kZoomLevel2 * kHomeworldDiameterWorldUnits;
constexpr double kShipMinPlanetDiameter = 480.0;
constexpr double kBuildingFadeStartDiameter = 360.0;

} // namespace

bool Renderer::initialize(SDL_Window* window) {
    renderer_ = SDL_CreateRenderer(window, nullptr);
    if (!renderer_) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer_, 1);
    return loadPlanetTiles() && loadPlanetImages() && loadBuildingImage();
}

bool Renderer::loadPlanetTiles() {
    constexpr std::array<std::string_view, 42> filenames{
        "00_Terrain.bmp", "01_Diag_Gras_1.bmp", "02_Diag_Gras_2.bmp", "03_Diag_Gras_3.bmp",
        "04_Diag_Gras_4.bmp", "05_Diag_Gras_5.bmp", "06_Diag_Gras_6.bmp", "07_Diag_Gras_7.bmp",
        "08_Diag_Gras_8.bmp", "09_Plain_Gras_1.bmp", "10_Plain_Gras_2.bmp", "11_Plain_Gras_3.bmp",
        "12_Plain_Gras_4.bmp", "13_Plain_Gras_5.bmp", "14_Plain_Gras_6.bmp", "15_Plain_Gras_7.bmp",
        "16_Plain_Gras_8.bmp", "17_Gras.bmp", "18_Plain_Gras_9.bmp", "19_Plain_Gras_10.bmp",
        "20_Plain_Gras_11.bmp", "21_Plain_Gras_12.bmp", "22_Plain_Gras_13.bmp", "23_Plain_Gras_14.bmp",
        "24_Plain_Gras_15.bmp", "25_Plain_Gras_16.bmp", "26_Wasser.bmp", "27_Sand.bmp",
        "28_Sand_1.bmp", "29_Sand_2.bmp", "30_Sand_3.bmp", "31_Sand_4.bmp", "32_Sand_5.bmp",
        "33_Sand_6.bmp", "34_Sand_7.bmp", "35_Sand_8.bmp", "36_test.bmp", "37_test2.bmp",
        "38_test3.bmp", "39_itest.bmp", "40_itest2.bmp", "41_itest3.bmp"};
    for (std::size_t index = 0; index < planetTiles_.size(); ++index) {
        const std::string assetPath = "data/Images/Surfaces/LegacyEarthTiles/" + std::string(filenames[index]);
        SDL_Surface* surface = SDL_LoadBMP(assetPath.c_str());
        if (!surface) {
            SDL_Log("Could not load planet tile %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        const Uint32 transparent = SDL_MapSurfaceRGB(surface, 255, 0, 255);
        SDL_SetSurfaceColorKey(surface, true, transparent);
        planetTiles_[index] = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!planetTiles_[index]) {
            SDL_Log("Could not create texture for %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        // These legacy tiles use a magenta color key; linear filtering blends that key
        // back into visible pixels around transparent edges at fractional zoom levels.
        SDL_SetTextureScaleMode(planetTiles_[index], SDL_SCALEMODE_NEAREST);
    }
    return true;
}

bool Renderer::loadPlanetImages() {
    struct PlanetImageAsset {
        const char* filename;
        Uint8 keyRed;
        Uint8 keyGreen;
        Uint8 keyBlue;
    };
    constexpr std::array<PlanetImageAsset, 5> assets{{
        {"Earth.bmp", 0, 0, 0},
        {"Mars.bmp", 0, 0, 0},
        {"Planet_red3.bmp", 0, 255, 0},
        {"Uranus.bmp", 0, 0, 0},
        {"Saturn.bmp", 0, 0, 0},
    }};

    for (std::size_t index = 0; index < assets.size(); ++index) {
        const std::string assetPath = std::string("data/Images/Planets/") + assets[index].filename;
        SDL_Surface* surface = SDL_LoadBMP(assetPath.c_str());
        if (!surface) {
            SDL_Log("Could not load planet image %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        planetImageAspect_[index] = static_cast<float>(surface->w) / static_cast<float>(surface->h);
        const Uint32 transparent = SDL_MapSurfaceRGB(surface, assets[index].keyRed,
                                                      assets[index].keyGreen, assets[index].keyBlue);
        SDL_SetSurfaceColorKey(surface, true, transparent);
        planetImages_[index] = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!planetImages_[index]) {
            SDL_Log("Could not create texture for %s: %s", assetPath.c_str(), SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(planetImages_[index], SDL_SCALEMODE_NEAREST);
    }

    SDL_Surface* farSurface = SDL_LoadBMP("data/Planets/dune_far.bmp");
    if (!farSurface) {
        SDL_Log("Could not load far-zoom planet image data/Planets/dune_far.bmp: %s", SDL_GetError());
        return false;
    }
    const Uint32 farTransparency = SDL_MapSurfaceRGB(farSurface, 255, 0, 255);
    SDL_SetSurfaceColorKey(farSurface, true, farTransparency);
    farPlanetImage_ = SDL_CreateTextureFromSurface(renderer_, farSurface);
    SDL_DestroySurface(farSurface);
    if (!farPlanetImage_) {
        SDL_Log("Could not create texture for data/Planets/dune_far.bmp: %s", SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(farPlanetImage_, SDL_SCALEMODE_NEAREST);
    return true;
}

bool Renderer::loadBuildingImage() {
    constexpr std::string_view assetPath = "data/Buildings/Kommandozentrale.bmp";
    SDL_Surface* surface = SDL_LoadBMP(assetPath.data());
    if (!surface) {
        SDL_Log("Could not load building image %s: %s", assetPath.data(), SDL_GetError());
        return false;
    }
    const Uint32 transparent = SDL_MapSurfaceRGB(surface, 111, 67, 44);
    SDL_SetSurfaceColorKey(surface, true, transparent);
    commandCenterImage_ = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_DestroySurface(surface);
    if (!commandCenterImage_) {
        SDL_Log("Could not create texture for %s: %s", assetPath.data(), SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(commandCenterImage_, SDL_SCALEMODE_NEAREST);
    return true;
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
            const bool hasBaseImage = tile.baseImage > 0 && tile.baseImage < planetTiles_.size();
            const bool hasExtendedImage = tile.extendedImage > 0 && tile.extendedImage < planetTiles_.size();
            const int layerCount = 1 + static_cast<int>(hasBaseImage) + static_cast<int>(hasExtendedImage);
            const float layerOpacity = static_cast<float>(
                1.0 - std::pow(1.0 - static_cast<double>(opacity), 1.0 / layerCount));
            SDL_SetTextureAlphaModFloat(planetTiles_[0], layerOpacity);
            SDL_RenderTexture(renderer_, planetTiles_[0], nullptr, &destination);
            if (hasBaseImage) {
                SDL_SetTextureAlphaModFloat(planetTiles_[tile.baseImage], layerOpacity);
                SDL_RenderTexture(renderer_, planetTiles_[tile.baseImage], nullptr, &destination);
            }
            if (hasExtendedImage) {
                SDL_SetTextureAlphaModFloat(planetTiles_[tile.extendedImage], layerOpacity);
                SDL_RenderTexture(renderer_, planetTiles_[tile.extendedImage], nullptr, &destination);
            }
        }
    }
    for (SDL_Texture* tile : planetTiles_) SDL_SetTextureAlphaModFloat(tile, 1.0F);
}

void Renderer::draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout,
                    const PlanetMap& homeworldMap, const std::vector<SurfaceBuilding>& buildings,
                    const BuildingPlacementPreview* placementPreview, const Camera& camera) {
    SDL_SetRenderDrawColor(renderer_, 5, 8, 20, 255);
    SDL_RenderClear(renderer_);

    // Sparse background stars, fixed in world coordinates.
    SDL_SetRenderDrawColor(renderer_, 45, 54, 75, 255);
    for (int x = 0; x < camera.screenWidth; x += 97) {
        for (int y = 0; y < camera.screenHeight; y += 113) {
            SDL_RenderPoint(renderer_, static_cast<float>((x * 37 + y * 13) % camera.screenWidth),
                            static_cast<float>((y * 19 + x * 7) % camera.screenHeight));
        }
    }

    const std::unordered_set<std::uint32_t> discovered(faction.discoveredPlanetIds.begin(), faction.discoveredPlanetIds.end());
    double homeworldScreenDiameter = kHomeworldDiameterWorldUnits * camera.zoom;
    const Planet* homeworldPlanet = nullptr;
    for (const Planet& planet : galaxy.planets()) {
        if (!discovered.contains(planet.id)) continue;
        const Vec2 screen = camera.worldToScreen(planet.position);
        const double diameter = planet.radius * 2.0 * camera.zoom;
        if (planet.isHomeworld) {
            homeworldScreenDiameter = diameter;
            homeworldPlanet = &planet;
        }
        const std::size_t imageIndex = static_cast<std::size_t>(planet.type);
        const bool isHomeworldTransition = planet.isHomeworld && diameter <= kSurfaceTransitionEndDiameter;
        const bool useFarImage = diameter <= kFarPlanetImageMaxDiameter || isHomeworldTransition;
        SDL_Texture* planetImage = useFarImage ? farPlanetImage_ : planetImages_[imageIndex];
        const double imageAspect = useFarImage ? 1.0 : planetImageAspect_[imageIndex];
        const float radius = static_cast<float>(diameter * 0.5);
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

        if (planet.isHomeworld && diameter <= kSurfaceTransitionEndDiameter) {
            const float tileOpacity = static_cast<float>(std::clamp(
                (diameter - kSurfaceTransitionStartDiameter) /
                    (kSurfaceTransitionEndDiameter - kSurfaceTransitionStartDiameter),
                0.0, 1.0));
            constexpr float kPlanetImageFadeOutStart = 0.95F;
            const float imageOpacity = tileOpacity <= kPlanetImageFadeOutStart
                                           ? 1.0F
                                           : (1.0F - tileOpacity) / (1.0F - kPlanetImageFadeOutStart);
            if (imageOpacity > 0.0F) {
                SDL_SetTextureAlphaModFloat(planetImage, imageOpacity);
                SDL_RenderTexture(renderer_, planetImage, nullptr, &imageRect);
            }
            SDL_SetTextureAlphaModFloat(planetImage, 1.0F);
            drawPlanetSurface(planet, homeworldMap, camera, tileOpacity);
            SDL_SetRenderDrawColor(renderer_, 220, 230, 205, 255);
            drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius);
            continue;
        }

        if (planet.isHomeworld) {
            drawPlanetSurface(planet, homeworldMap, camera, 1.0F);
            SDL_SetRenderDrawColor(renderer_, 220, 230, 205, 255);
            drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius);
            continue;
        }

        SDL_RenderTexture(renderer_, planetImage, nullptr, &imageRect);
    }

    if (homeworldPlanet && placementPreview && homeworldMap.size >= 1 &&
        homeworldMap.size <= kMaxPlanetMapSize) {
        const double tileWorldSize = (homeworldPlanet->radius * 2.0) / homeworldMap.size;
        const float tileScreenSize = static_cast<float>(tileWorldSize * camera.zoom);
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
        const SDL_Color placementColor = placementPreview->canPlace
                                             ? SDL_Color{45, 230, 90, 112}
                                             : SDL_Color{245, 45, 45, 140};
        SDL_SetRenderDrawColor(renderer_, placementColor.r, placementColor.g,
                               placementColor.b, placementColor.a);
        for (const TileOffset& offset : placementPreview->building.footprint) {
            const int tileX = placementPreview->building.tileX + offset.x;
            const int tileY = placementPreview->building.tileY + offset.y;
            const Vec2 screen = camera.worldToScreen(
                {homeworldPlanet->position.x - homeworldPlanet->radius + tileX * tileWorldSize,
                 homeworldPlanet->position.y - homeworldPlanet->radius + tileY * tileWorldSize});
            const SDL_FRect tileRect{static_cast<float>(screen.x), static_cast<float>(screen.y),
                                     tileScreenSize, tileScreenSize};
            SDL_RenderFillRect(renderer_, &tileRect);
        }
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
    }

    if (homeworldPlanet && homeworldMap.size >= 1 && homeworldMap.size <= kMaxPlanetMapSize &&
        homeworldScreenDiameter > kBuildingFadeStartDiameter) {
        const float buildingOpacity = static_cast<float>(std::clamp(
            (homeworldScreenDiameter - kBuildingFadeStartDiameter) /
                (kShipMinPlanetDiameter - kBuildingFadeStartDiameter),
            0.0, 1.0));
        const float buildingScreenSize = static_cast<float>(
            (homeworldPlanet->radius * 2.0 / homeworldMap.size) * camera.zoom);
        const auto drawBuilding = [&](const SurfaceBuilding& building, float opacity) {
            if (opacity <= 0.0F || building.visualWidthTiles <= 0.0F ||
                building.visualHeightTiles <= 0.0F) return;
            const Vec2 screen = camera.worldToScreen(
                planetMapTileCenter(*homeworldPlanet, homeworldMap, building.tileX, building.tileY));
            const float buildingWidth = buildingScreenSize * building.visualWidthTiles;
            const float buildingHeight = buildingScreenSize * building.visualHeightTiles;
            const SDL_FRect destination{static_cast<float>(screen.x) - buildingWidth * 0.5F,
                                        static_cast<float>(screen.y) - buildingHeight * 0.5F,
                                        buildingWidth, buildingHeight};
            SDL_SetTextureAlphaModFloat(commandCenterImage_, opacity);
            SDL_RenderTexture(renderer_, commandCenterImage_, nullptr, &destination);
        };
        for (const SurfaceBuilding& building : buildings) drawBuilding(building, buildingOpacity);
        if (placementPreview && placementPreview->canPlace) {
            drawBuilding(placementPreview->building, buildingOpacity * 0.65F);
        }
        SDL_SetTextureAlphaModFloat(commandCenterImage_, 1.0F);
    }

    // Ships are a closer zoom detail; at galaxy overview only planet bodies remain.
    const Vec2 shipScreen = camera.worldToScreen(scout.position);
    if (homeworldScreenDiameter >= kShipMinPlanetDiameter) {
        const double sensorRadius = scout.sensorRange * camera.zoom;
        const double screenDiagonal = std::hypot(static_cast<double>(camera.screenWidth),
                                                 static_cast<double>(camera.screenHeight));
        if (sensorRadius < screenDiagonal * 1.5) {
            SDL_SetRenderDrawColor(renderer_, 45, 110, 160, 90);
            drawCircle(static_cast<float>(shipScreen.x), static_cast<float>(shipScreen.y), static_cast<float>(sensorRadius));
        }

        if (scout.hasDestination) {
            const Vec2 destinationScreen = camera.worldToScreen(scout.destination);
            SDL_SetRenderDrawColor(renderer_, 100, 190, 240, 255);
            drawLine(shipScreen, destinationScreen);
            drawCircle(static_cast<float>(destinationScreen.x), static_cast<float>(destinationScreen.y), 5.0F);
        }

        SDL_SetRenderDrawColor(renderer_, 240, 240, 245, 255);
        const float sx = static_cast<float>(shipScreen.x);
        const float sy = static_cast<float>(shipScreen.y);
        const float r = std::max(7.0F, static_cast<float>(scout.radius * camera.zoom));
        SDL_RenderLine(renderer_, sx, sy - r, sx - r * 0.72F, sy + r * 0.75F);
        SDL_RenderLine(renderer_, sx - r * 0.72F, sy + r * 0.75F, sx + r * 0.72F, sy + r * 0.75F);
        SDL_RenderLine(renderer_, sx + r * 0.72F, sy + r * 0.75F, sx, sy - r);
    }

    SDL_RenderPresent(renderer_);
}

void Renderer::shutdown() {
    for (SDL_Texture*& texture : planetTiles_) {
        if (texture) SDL_DestroyTexture(texture);
        texture = nullptr;
    }
    for (SDL_Texture*& image : planetImages_) {
        if (image) SDL_DestroyTexture(image);
        image = nullptr;
    }
    if (farPlanetImage_) SDL_DestroyTexture(farPlanetImage_);
    farPlanetImage_ = nullptr;
    if (commandCenterImage_) SDL_DestroyTexture(commandCenterImage_);
    commandCenterImage_ = nullptr;
    if (renderer_) SDL_DestroyRenderer(renderer_);
    renderer_ = nullptr;
}

} // namespace gm
