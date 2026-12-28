// library includes
#include <algorithm>

// project includes
#include "core/Economy.hpp"
#include "world/Buildings.hpp"

namespace gm::economy
{

    BuildingOutput buildingOutput( const WorldState& world, const Planet& planet, const BuildingDefinition& definition )
    {
        const Faction*    owner      = world.findFaction( planet.mOwnerFactionId );
        const PlanetYield yield      = owner ? planetYield( owner->mSpecies, planet ) : PlanetYield{};
        const double      efficiency = colonyOutput( world, planet ).mEfficiency;
        return { definition.mOutput.mIndustry * yield.mIndustry * efficiency, definition.mOutput.mResearch * yield.mResearch * efficiency,
                 definition.mOutput.mCredits * yield.mCredits * efficiency };
    }

    ColonyOutput colonyOutput( const WorldState& world, const Planet& planet )
    {
        ColonyOutput output;
        output.mEnergySupply = planet.mBaseEnergy;

        const auto buildingsIt = world.mBuildings.find( planet.mId );
        if( buildingsIt != world.mBuildings.end() )
        {
            for( const BuildingInstance& building : buildingsIt->second )
            {
                const BuildingDefinition* definition = buildingDefinition( building.mType );
                if( !definition )
                    continue;
                output.mIndustry += definition->mOutput.mIndustry;
                output.mResearch += definition->mOutput.mResearch;
                output.mCredits += definition->mOutput.mCredits;
                output.mEnergySupply += definition->mEnergySupply;
                output.mEnergyDemand += definition->mEnergyDemand;
                output.mUpkeep += definition->mUpkeep;
            }
        }

        if( output.mEnergyDemand > output.mEnergySupply )
        {
            output.mEfficiency = static_cast<double>( std::max( output.mEnergySupply, 0 ) ) / output.mEnergyDemand;
        }
        const Faction*    owner = world.findFaction( planet.mOwnerFactionId );
        const PlanetYield yield = owner ? planetYield( owner->mSpecies, planet ) : PlanetYield{};
        output.mIndustry *= yield.mIndustry * output.mEfficiency;
        output.mResearch *= yield.mResearch * output.mEfficiency;
        output.mCredits *= yield.mCredits * output.mEfficiency;
        return output;
    }

    EmpireOutput empireOutput( const WorldState& world, std::uint32_t factionId )
    {
        EmpireOutput total;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId != factionId )
                continue;
            const ColonyOutput output = colonyOutput( world, planet );
            total.mCredits += output.mCredits - output.mUpkeep;
            total.mResearch += output.mResearch;
        }
        return total;
    }

    PlanetYield planetYield( const Species& species, const Planet& planet )
    {
        double share = 1.0;
        switch( suitability( species, planet.mType ) )
        {
            case Suitability::Ideal: share = 1.0; break;
            case Suitability::Suitable: share = 0.8; break;
            case Suitability::Harsh: share = 0.6; break;
        }
        return { share * planet.mIndustryRichness, share * planet.mResearchRichness, share };
    }

    Suitability suitability( const Species& species, PlanetType type )
    {
        if( species.mHomeworldType == type )
            return Suitability::Ideal;
        const auto isPair = [ & ]( PlanetType a, PlanetType b ) {
            return ( species.mHomeworldType == a && type == b ) || ( species.mHomeworldType == b && type == a );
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

} // namespace gm::economy
