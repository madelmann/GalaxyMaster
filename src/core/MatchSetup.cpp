// project includes
#include "core/MatchSetup.hpp"

namespace gm
{

    MatchSetup prototypeMatchSetup()
    {
        MatchSetup setup;
        setup.galaxy.seed                     = 20261227U;
        setup.galaxy.additionalPlanetsByBiome = { 8, 8, 8, 8 };
        setup.galaxy.halfWidth                = 600.0;
        setup.galaxy.halfHeight               = 350.0;
        setup.galaxy.homeworldExclusionRadius = 0.0;
        setup.localFactionId                  = 1;
        setup.revealGalaxyToLocalFaction      = true;
        setup.factions.push_back( { 1, "Thea Union", { "Thea", PlanetType::Thea }, 1, { 1000 }, false } );
        setup.factions.push_back( { 2, "Neutral Collective", { "Thea", PlanetType::Thea }, 2, { 1000 }, true } );
        return setup;
    }

} // namespace gm
