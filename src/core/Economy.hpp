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

    enum class Suitability
    {
        Ideal,
        Suitable,
        Harsh,
    };

    // Multipliers for building output, from biome suitability, natural richness and the
    // strengths of the species.
    struct PlanetYield
    {
        double mIndustry{ 1.0 };
        double mResearch{ 1.0 };
        double mCredits{ 1.0 };
    };

    // All values are per second and include the effect of an energy shortage. Without
    // credits left, industry and research also drop to the share of the running costs
    // that the income covers. The income itself does not, or it could never recover.
    struct ColonyOutput
    {
        double mIndustry{ 0.0 };
        double mResearch{ 0.0 };
        double mCredits{ 0.0 };
        double mUpkeep{ 0.0 }; // Credits; not reduced by a shortage.
        int    mEnergySupply{ 0 };
        int    mEnergyDemand{ 0 };
        double mEnergyShare{ 1.0 }; // Share of output the available energy allows.
        double mEfficiency{ 1.0 };  // The same, after the effect of missing credits.
    };

    struct EmpireOutput
    {
        double mCredits{ 0.0 }; // After the upkeep of buildings and ships.
        double mResearch{ 0.0 };
    };

    Suitability suitability( const Species& species, PlanetType type );
    const char* suitabilityName( Suitability value );
    PlanetYield planetYield( const Species& species, const Planet& planet );
    // What a species is better and worse at on all of its planets. Its special sites are the
    // other half of the balance, see GAME_DESIGN.md, section 5.
    PlanetYield speciesTraits( const Species& species );

    // What this building yields right now, or would yield if it is not completed yet. A
    // special site counts.
    BuildingOutput buildingOutput( const WorldState& world, const Planet& planet, const BuildingInstance& building );
    ColonyOutput   colonyOutput( const WorldState& world, const Planet& planet );
    EmpireOutput   empireOutput( const WorldState& world, std::uint32_t factionId );
    int            energySupply( const WorldState& world, const Planet& planet, const BuildingInstance& building );

} // namespace gm::economy
