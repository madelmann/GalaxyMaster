#pragma once

// library includes
#include <cstdint>
#include <string>
#include <vector>

// project includes
#include "world/Galaxy.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct MatchFactionSetup
    {
        std::uint32_t id{ 0 };
        std::string   name;
        Species       species;
        std::uint32_t homeworldId{ 0 };
        ResourceStock startingResources;
        bool          controlledByAI{ false };
    };

    struct MatchSetup
    {
        GalaxyGenerationConfig         galaxy;
        std::vector<MatchFactionSetup> factions;
        std::uint32_t                  localFactionId{ 0 };
        bool                           revealGalaxyToLocalFaction{ true };
    };

    MatchSetup prototypeMatchSetup();

} // namespace gm
