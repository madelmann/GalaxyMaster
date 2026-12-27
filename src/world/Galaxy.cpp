#include "world/Galaxy.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace gm {

void Galaxy::generate(std::uint32_t seed, std::size_t planetCount) {
    planets_.clear();
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> xDist(-2600.0, 2600.0);
    std::uniform_real_distribution<double> yDist(-1800.0, 1800.0);
    std::uniform_real_distribution<double> radiusDist(13.0, 34.0);
    std::uniform_int_distribution<int> typeDist(0, 4);
    std::uniform_int_distribution<int> resourceDist(10, 100);

    planets_.reserve(planetCount);
    for (std::size_t i = 0; i < planetCount; ++i) {
        Planet planet;
        planet.id = static_cast<std::uint32_t>(i + 1);
        planet.position = {xDist(rng), yDist(rng)};
        planet.radius = radiusDist(rng);
        planet.type = static_cast<PlanetType>(typeDist(rng));
        planet.resources = {resourceDist(rng), resourceDist(rng), resourceDist(rng)};
        planets_.push_back(planet);
    }

    // Place the player's homeworld at the origin and make its type match the starting species.
    if (!planets_.empty()) {
        planets_[0].position = {0.0, 0.0};
        planets_[0].type = PlanetType::Terran;
        planets_[0].radius = 29.0;
        planets_[0].isHomeworld = true;
        planets_[0].resources = {75, 65, 30};
    }

    // Keep generated planets from spawning almost on top of the homeworld.
    for (std::size_t i = 1; i < planets_.size(); ++i) {
        auto& p = planets_[i];
        if (std::hypot(p.position.x, p.position.y) < 420.0) {
            const double angle = std::atan2(p.position.y, p.position.x);
            p.position = {std::cos(angle) * 520.0, std::sin(angle) * 520.0};
        }
    }
}

Planet* Galaxy::findPlanet(std::uint32_t id) {
    const auto it = std::find_if(planets_.begin(), planets_.end(), [id](const Planet& p) { return p.id == id; });
    return it == planets_.end() ? nullptr : &*it;
}

const Planet* Galaxy::findPlanet(std::uint32_t id) const {
    const auto it = std::find_if(planets_.begin(), planets_.end(), [id](const Planet& p) { return p.id == id; });
    return it == planets_.end() ? nullptr : &*it;
}

} // namespace gm
