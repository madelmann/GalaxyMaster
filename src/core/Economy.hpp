#pragma once

// library includes
#include <cstdint>

// project includes
#include "core/WorldState.hpp"
#include "world/Types.hpp"

// Buildings alone decide what a planet produces. Industry and energy stay on
// their planet; credits and research are shared by the whole empire. Outputs are
// derived from the buildings on demand, so there is no cached state to sync.
namespace gm::economy
{

    inline constexpr double kColonyCost = 250.0;

    enum class Suitability
    {
        Ideal,
        Suitable,
        Harsh,
    };

    // Multipliers for building output, from biome suitability and natural richness.
    struct PlanetYield
    {
        double industry{ 1.0 };
        double research{ 1.0 };
        double credits{ 1.0 };
    };

    // All values are per second and include the effect of an energy shortage.
    struct ColonyOutput
    {
        double industry{ 0.0 };
        double research{ 0.0 };
        double credits{ 0.0 };
        double upkeep{ 0.0 }; // Credits; not reduced by a shortage.
        int    energySupply{ 0 };
        int    energyDemand{ 0 };
        double efficiency{ 1.0 }; // Share of output the available energy allows.
    };

    struct EmpireOutput
    {
        double credits{ 0.0 }; // After upkeep.
        double research{ 0.0 };
    };

    Suitability suitability( const Species& species, PlanetType type );
    const char* suitabilityName( Suitability value );
    PlanetYield planetYield( const Species& species, const Planet& planet );

    // What one building of this kind yields on the planet right now.
    BuildingOutput buildingOutput( const WorldState& world, const Planet& planet, const BuildingDefinition& definition );
    ColonyOutput   colonyOutput( const WorldState& world, const Planet& planet );
    EmpireOutput   empireOutput( const WorldState& world, std::uint32_t factionId );

} // namespace gm::economy
