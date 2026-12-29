#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    struct TechnologyDefinition
    {
        Technology                mTechnology{ Technology::Mining };
        std::string               mName;
        int                       mResearchRequired{ 0 };
        std::optional<Technology> mPrerequisite;
        std::string               mDescription;
    };

    const std::vector<TechnologyDefinition>& technologyDefinitions();
    const TechnologyDefinition*              technologyDefinition( Technology technology );

    bool hasTechnology( const Faction& faction, Technology technology );
    // Not researched yet, and its prerequisite is met.
    bool canResearch( const Faction& faction, Technology technology );
    bool isUnlocked( const Faction& faction, const BuildingDefinition& building );
    bool isUnlocked( const Faction& faction, const ShipDefinition& ship );

} // namespace gm
