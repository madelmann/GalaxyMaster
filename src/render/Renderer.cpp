#include "render/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <unordered_set>

namespace gm {
namespace {

constexpr double kSurfaceMapMinDiameter = 32.0;
constexpr double kShipMinZoom = 0.65;

} // namespace

bool Renderer::initialize(SDL_Window* window) {
    renderer_ = SDL_CreateRenderer(window, nullptr);
    if (!renderer_) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer_, 1);
    return loadPlanetTiles();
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

void Renderer::drawDisc(float x, float y, float radius) {
    const int top = static_cast<int>(std::ceil(y - radius));
    const int bottom = static_cast<int>(std::floor(y + radius));
    for (int scanY = top; scanY <= bottom; ++scanY) {
        const float dy = static_cast<float>(scanY) - y;
        const float halfWidth = std::sqrt(std::max(0.0F, radius * radius - dy * dy));
        SDL_RenderLine(renderer_, x - halfWidth, static_cast<float>(scanY), x + halfWidth, static_cast<float>(scanY));
    }
}

void Renderer::drawPlanetSurface(const Planet& planet, const PlanetMap& map, const Camera& camera) {
    // The source grid fits inside the planet's compact world-space diameter.
    const double tileWorldSize = (planet.radius * 2.0) / static_cast<double>(kPlanetMapSize);
    const double edgeInset = tileWorldSize * 0.70710678118;
    const double radiusSquared = (planet.radius - edgeInset) * (planet.radius - edgeInset);
    const float tileScreenSize = static_cast<float>(tileWorldSize * camera.zoom);

    for (int y = 0; y < kPlanetMapSize; ++y) {
        for (int x = 0; x < kPlanetMapSize; ++x) {
            const double localX = (static_cast<double>(x) + 0.5) * tileWorldSize - planet.radius;
            const double localY = (static_cast<double>(y) + 0.5) * tileWorldSize - planet.radius;
            if (localX * localX + localY * localY > radiusSquared) continue;

            const PlanetMapTile& tile = map.at(x, y);
            const Vec2 screen = camera.worldToScreen({planet.position.x + (static_cast<double>(x) * tileWorldSize) - planet.radius,
                                                       planet.position.y + (static_cast<double>(y) * tileWorldSize) - planet.radius});
            if (screen.x > camera.screenWidth || screen.y > camera.screenHeight ||
                screen.x + tileScreenSize < 0.0F || screen.y + tileScreenSize < 0.0F) continue;

            const SDL_FRect destination{static_cast<float>(screen.x), static_cast<float>(screen.y),
                                        tileScreenSize, tileScreenSize};
            SDL_RenderTexture(renderer_, planetTiles_[0], nullptr, &destination);
            if (tile.baseImage > 0 && tile.baseImage < planetTiles_.size()) {
                SDL_RenderTexture(renderer_, planetTiles_[tile.baseImage], nullptr, &destination);
            }
            if (tile.extendedImage > 0 && tile.extendedImage < planetTiles_.size()) {
                SDL_RenderTexture(renderer_, planetTiles_[tile.extendedImage], nullptr, &destination);
            }
        }
    }
}

void Renderer::draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout,
                    const PlanetMap& homeworldMap, const Camera& camera) {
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
    for (const Planet& planet : galaxy.planets()) {
        if (!discovered.contains(planet.id)) continue;
        const Vec2 screen = camera.worldToScreen(planet.position);
        const float radius = static_cast<float>(planet.radius * camera.zoom);
        if (screen.x < -radius - 5 || screen.y < -radius - 5 ||
            screen.x > camera.screenWidth + radius + 5 || screen.y > camera.screenHeight + radius + 5) continue;

        const double diameter = planet.radius * 2.0 * camera.zoom;
        if (planet.isHomeworld && diameter >= kSurfaceMapMinDiameter) {
            drawPlanetSurface(planet, homeworldMap, camera);
            SDL_SetRenderDrawColor(renderer_, 220, 230, 205, 255);
            drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius);
            continue;
        }

        switch (planet.type) {
            case PlanetType::Terran: SDL_SetRenderDrawColor(renderer_, 65, 155, 110, 255); break;
            case PlanetType::Desert: SDL_SetRenderDrawColor(renderer_, 194, 139, 73, 255); break;
            case PlanetType::Volcanic: SDL_SetRenderDrawColor(renderer_, 210, 77, 48, 255); break;
            case PlanetType::Ice: SDL_SetRenderDrawColor(renderer_, 130, 190, 220, 255); break;
            case PlanetType::GasGiant: SDL_SetRenderDrawColor(renderer_, 174, 143, 190, 255); break;
        }
        drawDisc(static_cast<float>(screen.x), static_cast<float>(screen.y), radius);
        if (planet.isHomeworld) {
            SDL_SetRenderDrawColor(renderer_, 245, 220, 120, 255);
            drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius + 5.0F);
        }
    }

    // Ships are a closer zoom detail; at galaxy overview only planet bodies remain.
    const Vec2 shipScreen = camera.worldToScreen(scout.position);
    if (camera.zoom >= kShipMinZoom) {
        if (camera.zoom < 1.5) {
            SDL_SetRenderDrawColor(renderer_, 45, 110, 160, 90);
            drawCircle(static_cast<float>(shipScreen.x), static_cast<float>(shipScreen.y),
                       static_cast<float>(scout.sensorRange * camera.zoom));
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
    if (renderer_) SDL_DestroyRenderer(renderer_);
    renderer_ = nullptr;
}

} // namespace gm
