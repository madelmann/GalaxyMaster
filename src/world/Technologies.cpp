// library includes
#include <algorithm>

// project includes
#include "world/Technologies.hpp"

namespace gm
{

    bool canResearch( const Faction& faction, Technology technology )
    {
        const TechnologyDefinition* definition = technologyDefinition( technology );
        return definition && !hasTechnology( faction, technology )
               && ( !definition->mPrerequisite || hasTechnology( faction, *definition->mPrerequisite ) );
    }

    bool hasTechnology( const Faction& faction, Technology technology )
    {
        return std::find( faction.mTechnologies.begin(), faction.mTechnologies.end(), technology ) != faction.mTechnologies.end();
    }

    bool isUnlocked( const Faction& faction, const BuildingDefinition& building )
    {
        return !building.mRequiredTechnology || hasTechnology( faction, *building.mRequiredTechnology );
    }

    bool isUnlocked( const Faction& faction, const ShipDefinition& ship )
    {
        return !ship.mRequiredTechnology || hasTechnology( faction, *ship.mRequiredTechnology );
    }

    const TechnologyDefinition* technologyDefinition( Technology technology )
    {
        for( const TechnologyDefinition& definition : technologyDefinitions() )
        {
            if( definition.mTechnology == technology )
                return &definition;
        }
        return nullptr;
    }

    const std::vector<TechnologyDefinition>& technologyDefinitions()
    {
        static const std::vector<TechnologyDefinition> definitions{
            { Technology::Mining, "Mining", 300, std::nullopt, "Unlocks the Iron Mine" },
            { Technology::Rocketry, "Rocketry", 900, Technology::Mining, "First defence: unlocks the Rocket Tower" },
            { Technology::Spaceflight, "Spaceflight", 1800, Technology::Rocketry, "Unlocks the Starport" },
            { Technology::AdvancedScience, "Advanced Science", 1200, std::nullopt, "Unlocks the Research Centre" },
            { Technology::Warships, "Warships", 3000, Technology::Spaceflight, "Unlocks the Fighter and the Repair Station" },
            { Technology::HeavyIndustry, "Heavy Industry", 1500, Technology::Mining, "Unlocks the Refinery and the Fusion Reactor" },
            { Technology::HeavyWeapons, "Heavy Weapons", 5000, Technology::Warships, "Large Starport and ships, Cannon Tower, Shield" },
            { Technology::EnhancedRadar, "Enhanced Radar", 1500, Technology::Spaceflight, "Your planets see ships 33% farther away" },
            // Only concerns the player's view, so computer players take it last.
            { Technology::DeepSpaceReconnaissance, "Deep Space Reconnaissance", 1200, Technology::Spaceflight,
              "Opens the galaxy view, once you have a Starport" },
        };
        return definitions;
    }

} // namespace gm
