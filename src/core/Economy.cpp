// library includes
#include <algorithm>

// project includes
#include "core/Economy.hpp"
#include "world/Buildings.hpp"

namespace gm::economy
{

    Suitability suitability( const Species& species, PlanetType type )
    {
        if( species.homeworldType == type )
            return Suitability::Ideal;
        const auto isPair = [ & ]( PlanetType a, PlanetType b ) {
            return ( species.homeworldType == a && type == b ) || ( species.homeworldType == b && type == a );
        };
        if( isPair( PlanetType::Thea, PlanetType::Desert ) || isPair( PlanetType::Thea, PlanetType::Ice )
            || isPair( PlanetType::Desert, PlanetType::Vulcanic ) )
        {
            return Suitability::Suitable;
        }
        return Suitability::Harsh;
    }

    const char* suitabilityName( Suitability value )
    {
        switch( value )
        {
            case Suitability::Ideal: return "ideal";
            case Suitability::Suitable: return "suitable";
            case Suitability::Harsh: return "harsh";
        }
        return "unknown";
    }

    PlanetYield planetYield( const Species& species, const Planet& planet )
    {
        double share = 1.0;
        switch( suitability( species, planet.type ) )
        {
            case Suitability::Ideal: share = 1.0; break;
            case Suitability::Suitable: share = 0.8; break;
            case Suitability::Harsh: share = 0.6; break;
        }
        return { share * planet.industryRichness, share * planet.researchRichness, share };
    }

    ColonyOutput colonyOutput( const WorldState& world, const Planet& planet )
    {
        ColonyOutput output;
        output.energySupply = planet.baseEnergy;

        const auto buildingsIt = world.buildings.find( planet.id );
        if( buildingsIt != world.buildings.end() )
        {
            for( const BuildingInstance& building : buildingsIt->second )
            {
                const BuildingDefinition* definition = buildingDefinition( building.type );
                if( !definition )
                    continue;
                output.industry += definition->output.industry;
                output.research += definition->output.research;
                output.credits += definition->output.credits;
                output.energySupply += definition->energySupply;
                output.energyDemand += definition->energyDemand;
                output.upkeep += definition->upkeep;
            }
        }

        if( output.energyDemand > output.energySupply )
        {
            output.efficiency = static_cast<double>( std::max( output.energySupply, 0 ) ) / output.energyDemand;
        }
        const Faction*    owner = world.findFaction( planet.ownerFactionId );
        const PlanetYield yield = owner ? planetYield( owner->species, planet ) : PlanetYield{};
        output.industry *= yield.industry * output.efficiency;
        output.research *= yield.research * output.efficiency;
        output.credits *= yield.credits * output.efficiency;
        return output;
    }

    BuildingOutput buildingOutput( const WorldState& world, const Planet& planet, const BuildingDefinition& definition )
    {
        const Faction*    owner      = world.findFaction( planet.ownerFactionId );
        const PlanetYield yield      = owner ? planetYield( owner->species, planet ) : PlanetYield{};
        const double      efficiency = colonyOutput( world, planet ).efficiency;
        return { definition.output.industry * yield.industry * efficiency, definition.output.research * yield.research * efficiency,
                 definition.output.credits * yield.credits * efficiency };
    }

    EmpireOutput empireOutput( const WorldState& world, std::uint32_t factionId )
    {
        EmpireOutput total;
        for( const Planet& planet : world.galaxy.planets() )
        {
            if( planet.ownerFactionId != factionId )
                continue;
            const ColonyOutput output = colonyOutput( world, planet );
            total.credits += output.credits - output.upkeep;
            total.research += output.research;
        }
        return total;
    }

} // namespace gm::economy
