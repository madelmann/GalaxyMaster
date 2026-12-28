#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    struct TechnologyDefinition
    {
        Technology                technology{ Technology::Mining };
        std::string               name;
        int                       researchRequired{ 0 };
        std::optional<Technology> prerequisite;
        std::string               description;
    };

    const std::vector<TechnologyDefinition>& technologyDefinitions();
    const TechnologyDefinition*              technologyDefinition( Technology technology );

    bool hasTechnology( const Faction& faction, Technology technology );
    // Not researched yet, and its prerequisite is met.
    bool canResearch( const Faction& faction, Technology technology );
    bool isUnlocked( const Faction& faction, const BuildingDefinition& building );

} // namespace gm
