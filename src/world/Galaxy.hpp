#pragma once

#include "world/Types.hpp"
#include <vector>

namespace gm {

class Galaxy {
public:
    void generate(std::uint32_t seed, std::size_t planetCount);
    const std::vector<Planet>& planets() const { return planets_; }
    Planet* findPlanet(std::uint32_t id);
    const Planet* findPlanet(std::uint32_t id) const;

private:
    std::vector<Planet> planets_;
};

} // namespace gm
