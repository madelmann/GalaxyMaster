#include "core/WorldState.hpp"

namespace gm {

Planet* WorldState::findPlanet(std::uint32_t planetId) {
    return galaxy.findPlanet(planetId);
}

const Planet* WorldState::findPlanet(std::uint32_t planetId) const {
    return galaxy.findPlanet(planetId);
}

} // namespace gm
