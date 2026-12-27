#include "render/Renderer.hpp"

#include <cmath>
#include <unordered_set>

namespace gm {

bool Renderer::initialize(SDL_Window* window) {
    renderer_ = SDL_CreateRenderer(window, nullptr);
    if (!renderer_) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer_, 1);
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

void Renderer::draw(const Galaxy& galaxy, const Faction& faction, const Ship& scout, const Camera& camera) {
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

        switch (planet.type) {
            case PlanetType::Terran: SDL_SetRenderDrawColor(renderer_, 65, 155, 110, 255); break;
            case PlanetType::Desert: SDL_SetRenderDrawColor(renderer_, 194, 139, 73, 255); break;
            case PlanetType::Volcanic: SDL_SetRenderDrawColor(renderer_, 210, 77, 48, 255); break;
            case PlanetType::Ice: SDL_SetRenderDrawColor(renderer_, 130, 190, 220, 255); break;
            case PlanetType::GasGiant: SDL_SetRenderDrawColor(renderer_, 174, 143, 190, 255); break;
        }
        drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius);
        if (planet.isHomeworld) {
            SDL_SetRenderDrawColor(renderer_, 245, 220, 120, 255);
            drawCircle(static_cast<float>(screen.x), static_cast<float>(screen.y), radius + 5.0F);
        }
    }

    // Sensor range is shown around the scout.
    const Vec2 shipScreen = camera.worldToScreen(scout.position);
    SDL_SetRenderDrawColor(renderer_, 45, 110, 160, 90);
    drawCircle(static_cast<float>(shipScreen.x), static_cast<float>(shipScreen.y),
               static_cast<float>(scout.sensorRange * camera.zoom));

    // Destination indicator and route-to-destination guide.
    if (scout.hasDestination) {
        const Vec2 destinationScreen = camera.worldToScreen(scout.destination);
        SDL_SetRenderDrawColor(renderer_, 100, 190, 240, 255);
        drawLine(shipScreen, destinationScreen);
        drawCircle(static_cast<float>(destinationScreen.x), static_cast<float>(destinationScreen.y), 5.0F);
    }

    // Simple triangular ship marker.
    SDL_SetRenderDrawColor(renderer_, 240, 240, 245, 255);
    const float sx = static_cast<float>(shipScreen.x);
    const float sy = static_cast<float>(shipScreen.y);
    const float r = std::max(7.0F, static_cast<float>(scout.radius * camera.zoom));
    SDL_RenderLine(renderer_, sx, sy - r, sx - r * 0.72F, sy + r * 0.75F);
    SDL_RenderLine(renderer_, sx - r * 0.72F, sy + r * 0.75F, sx + r * 0.72F, sy + r * 0.75F);
    SDL_RenderLine(renderer_, sx + r * 0.72F, sy + r * 0.75F, sx, sy - r);

    SDL_RenderPresent(renderer_);
}

void Renderer::shutdown() {
    if (renderer_) SDL_DestroyRenderer(renderer_);
    renderer_ = nullptr;
}

} // namespace gm
