#include "core/MatchSetup.hpp"

namespace gm {

MatchSetup prototypeMatchSetup() {
    MatchSetup setup;
    setup.galaxy.seed = 20261227U;
    setup.galaxy.additionalPlanetsByBiome = {8, 8, 8, 8};
    setup.galaxy.halfWidth = 600.0;
    setup.galaxy.halfHeight = 350.0;
    setup.galaxy.homeworldExclusionRadius = 0.0;
    setup.localFactionId = 1;
    setup.revealGalaxyToLocalFaction = true;
    setup.factions.push_back({
        1,
        "Thea Union",
        {"Thea", PlanetType::Thea},
        1,
        {1000}});
    return setup;
}

} // namespace gm
