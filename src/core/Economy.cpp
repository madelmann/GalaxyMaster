// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "core/Economy.hpp"
#include "world/Buildings.hpp"
#include "world/Ships.hpp"
#include "world/SpecialSites.hpp"

namespace gm::economy
{
    namespace
    {

        // Credits per second.
        struct Budget
        {
            double mIncome{ 0.0 };
            double mCosts{ 0.0 };
        };

        ColonyOutput fundedOutput( const WorldState& world, const Planet& planet );

        Budget budget( const WorldState& world, std::uint32_t factionId )
        {
            Budget total;
            for( const Planet& planet : world.mGalaxy.planets() )
            {
                if( planet.mOwnerFactionId != factionId )
                    continue;
                const ColonyOutput output = fundedOutput( world, planet );
                total.mIncome += output.mCredits;
                total.mCosts += output.mUpkeep;
            }
            for( const auto& [ shipId, ship ] : world.mShips )
            {
                (void)shipId;
                const ShipDefinition* definition = ship.mFactionId == factionId ? shipDefinition( ship.mType ) : nullptr;
                total.mCosts += definition ? definition->mUpkeep : 0.0;
            }
            return total;
        }

        // Share of the output that the faction can pay for.
        double fundedShare( const WorldState& world, std::uint32_t factionId )
        {
            const Faction* faction = world.findFaction( factionId );
            if( !faction || !faction->mResources.isExhausted() )
                return 1.0;
            const Budget total = budget( world, factionId );
            return total.mCosts > total.mIncome ? total.mIncome / total.mCosts : 1.0;
        }

        // The colony's output as if there were enough credits.
        ColonyOutput fundedOutput( const WorldState& world, const Planet& planet )
        {
            ColonyOutput output;
            output.mEnergySupply = planet.mBaseEnergy;

            const auto buildingsIt = world.mBuildings.find( planet.mId );
            const auto mapIt       = world.mPlanetMaps.find( planet.mId );
            if( buildingsIt != world.mBuildings.end() && mapIt != world.mPlanetMaps.end() )
            {
                for( const BuildingInstance& building : buildingsIt->second )
                {
                    const BuildingDefinition* definition = buildingDefinition( building.mType );
                    if( !definition )
                        continue;
                    const double factor = siteFactor( mapIt->second, building, definition->mSurface.mMatchingSite );
                    output.mIndustry += factor * definition->mOutput.mIndustry;
                    output.mResearch += factor * definition->mOutput.mResearch;
                    output.mCredits += factor * definition->mOutput.mCredits;
                    output.mEnergySupply += energySupply( world, planet, building );
                    output.mEnergyDemand += definition->mEnergyDemand;
                    output.mUpkeep += definition->mUpkeep;
                }
            }

            if( output.mEnergyDemand > output.mEnergySupply )
            {
                output.mEnergyShare = static_cast<double>( std::max( output.mEnergySupply, 0 ) ) / output.mEnergyDemand;
            }
            const Faction*    owner = world.findFaction( planet.mOwnerFactionId );
            const PlanetYield yield = owner ? planetYield( owner->mSpecies, planet ) : PlanetYield{};
            output.mIndustry *= yield.mIndustry * output.mEnergyShare;
            output.mResearch *= yield.mResearch * output.mEnergyShare;
            output.mCredits *= yield.mCredits * output.mEnergyShare;
            output.mEfficiency = output.mEnergyShare;
            return output;
        }

    } // namespace

    BuildingOutput buildingOutput( const WorldState& world, const Planet& planet, const BuildingInstance& building )
    {
        const BuildingDefinition* definition = buildingDefinition( building.mType );
        const auto                mapIt      = world.mPlanetMaps.find( planet.mId );
        if( !definition || mapIt == world.mPlanetMaps.end() )
            return {};
        const double       factor = siteFactor( mapIt->second, building, definition->mSurface.mMatchingSite );
        const Faction*     owner  = world.findFaction( planet.mOwnerFactionId );
        const PlanetYield  yield  = owner ? planetYield( owner->mSpecies, planet ) : PlanetYield{};
        const ColonyOutput colony = colonyOutput( world, planet );
        return { factor * definition->mOutput.mIndustry * yield.mIndustry * colony.mEfficiency,
                 factor * definition->mOutput.mResearch * yield.mResearch * colony.mEfficiency,
                 factor * definition->mOutput.mCredits * yield.mCredits * colony.mEnergyShare };
    }

    ColonyOutput colonyOutput( const WorldState& world, const Planet& planet )
    {
        ColonyOutput output = fundedOutput( world, planet );
        const double share  = fundedShare( world, planet.mOwnerFactionId );
        output.mIndustry *= share;
        output.mResearch *= share;
        output.mEfficiency *= share;
        return output;
    }

    EmpireOutput empireOutput( const WorldState& world, std::uint32_t factionId )
    {
        const Budget total = budget( world, factionId );
        const double share = fundedShare( world, factionId );
        EmpireOutput output;
        output.mCredits = total.mIncome - total.mCosts;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == factionId )
                output.mResearch += fundedOutput( world, planet ).mResearch * share;
        }
        return output;
    }

    int energySupply( const WorldState& world, const Planet& planet, const BuildingInstance& building )
    {
        const BuildingDefinition* definition = buildingDefinition( building.mType );
        const auto                mapIt      = world.mPlanetMaps.find( planet.mId );
        if( !definition || mapIt == world.mPlanetMaps.end() )
            return 0;
        return static_cast<int>(
        std::lround( siteFactor( mapIt->second, building, definition->mSurface.mMatchingSite ) * definition->mEnergySupply ) );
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
        const PlanetYield traits = speciesTraits( species );
        return { share * traits.mIndustry * planet.mIndustryRichness, share * traits.mResearch * planet.mResearchRichness,
                 share * traits.mCredits };
    }

    PlanetYield speciesTraits( const Species& species )
    {
        // Industry, research, credits.
        switch( species.mHomeworldType )
        {
            case PlanetType::Thea: return { 1.0, 0.95, 1.1 };
            case PlanetType::Desert: return { 0.9, 1.0, 1.0 };   // Its crystal fields are the advantage.
            case PlanetType::Vulcanic: return { 1.1, 1.0, 1.0 }; // The missing ones are the disadvantage.
            case PlanetType::Ice: return { 0.95, 1.1, 1.0 };
        }
        return {};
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
