// library includes
#include <algorithm>

// project includes
#include "world/Technologies.hpp"

namespace gm
{

    const std::vector<TechnologyDefinition>& technologyDefinitions()
    {
        static const std::vector<TechnologyDefinition> definitions{
            { Technology::Mining, "Mining", 300, std::nullopt, "Unlocks the Iron Mine" },
            { Technology::Rocketry, "Rocketry", 900, Technology::Mining, "Leads to Spaceflight" },
            { Technology::Spaceflight, "Spaceflight", 1800, Technology::Rocketry, "Unlocks the Starport" },
        };
        return definitions;
    }

    const TechnologyDefinition* technologyDefinition( Technology technology )
    {
        for( const TechnologyDefinition& definition : technologyDefinitions() )
        {
            if( definition.technology == technology )
                return &definition;
        }
        return nullptr;
    }

    bool hasTechnology( const Faction& faction, Technology technology )
    {
        return std::find( faction.technologies.begin(), faction.technologies.end(), technology ) != faction.technologies.end();
    }

    bool canResearch( const Faction& faction, Technology technology )
    {
        const TechnologyDefinition* definition = technologyDefinition( technology );
        return definition && !hasTechnology( faction, technology )
               && ( !definition->prerequisite || hasTechnology( faction, *definition->prerequisite ) );
    }

    bool isUnlocked( const Faction& faction, const BuildingDefinition& building )
    {
        return !building.requiredTechnology || hasTechnology( faction, *building.requiredTechnology );
    }

} // namespace gm
