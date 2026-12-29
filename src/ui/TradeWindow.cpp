// library includes
#include <algorithm>
#include <cmath>

// project includes
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "ui/TradeWindow.hpp"

namespace gm
{
    namespace
    {

        constexpr double kAmountStep   = 1.0; // Industry per second.
        constexpr double kResearchStep = 0.5; // Research per second.

    } // namespace

    std::optional<SetTradeOffer> adjustedOffer( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId, int steps )
    {
        const Planet* planet = world.findPlanet( planetId );
        if( !planet || planet->mOwnerFactionId != factionId )
            return std::nullopt;
        // More than the planet produces is pointless, but its output may have shrunk.
        const double current = planet->mIndustryOffer;
        const double useful  = std::ceil( economy::colonyOutput( world, *planet ).mIndustry / kAmountStep ) * kAmountStep;
        const double wanted  = std::max( current + steps * kAmountStep, 0.0 );
        const double next    = steps > 0 ? std::max( current, std::min( wanted, useful ) ) : wanted;
        return next == current ? std::nullopt : std::optional( SetTradeOffer{ factionId, planetId, next } );
    }

    std::optional<SetResearchOffer> adjustedResearchOffer( const WorldState& world, std::uint32_t factionId, int steps )
    {
        const Faction* faction = world.findFaction( factionId );
        if( !faction )
            return std::nullopt;
        // Everything it produces and wants to buy can be sold. A faction that researches
        // nothing only gets what it has offered before.
        double available = economy::empireOutput( world, factionId ).mResearch;
        for( const ResearchRoute& route : world.mResearchRoutes )
            available += route.mBuyerFactionId == factionId ? route.mAmount : 0.0;
        const double current = faction->mResearchOffer;
        const double useful  = std::ceil( available / kResearchStep ) * kResearchStep;
        const double wanted  = std::max( current + steps * kResearchStep, 0.0 );
        const double next    = steps > 0 ? std::max( current, std::min( wanted, useful ) ) : wanted;
        return next == current ? std::nullopt : std::optional( SetResearchOffer{ factionId, next } );
    }

    std::optional<SetResearchRoute> adjustedResearchTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerId,
                                                           int steps )
    {
        const Faction* seller = world.findFaction( sellerId );
        if( !seller || !trade::canBuyResearchFrom( world, factionId, sellerId ) )
            return std::nullopt;
        const ResearchRoute* route   = trade::findResearchRoute( world, factionId, sellerId );
        const double         current = route ? route->mAmount : 0.0;
        // More than the offer is pointless, but an offer that has shrunk may grow again.
        const double useful = std::ceil( trade::offeredResearch( world, *seller ) / kResearchStep ) * kResearchStep;
        const double wanted = std::max( current + steps * kResearchStep, 0.0 );
        const double next   = steps > 0 ? std::max( current, std::min( wanted, useful ) ) : wanted;
        return next == current ? std::nullopt : std::optional( SetResearchRoute{ factionId, sellerId, next } );
    }

    std::optional<SetTradeRoute> adjustedTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId,
                                                int amountSteps, int receiverSteps )
    {
        const SetTradeRoute current = currentTrade( world, factionId, sellerPlanetId );
        const Planet*       seller  = world.findPlanet( sellerPlanetId );
        if( !seller || current.mReceiverPlanetId == 0 )
            return std::nullopt;

        SetTradeRoute next = current;
        if( amountSteps > 0 )
        {
            // More than the offer is pointless, but an offer that has shrunk may grow again.
            const double useful = std::ceil( trade::offeredIndustry( world, *seller ) / kAmountStep ) * kAmountStep;
            next.mAmount        = std::max( current.mAmount, std::min( current.mAmount + amountSteps * kAmountStep, useful ) );
        }
        else
        {
            next.mAmount = std::max( current.mAmount + amountSteps * kAmountStep, 0.0 );
        }

        // Without an amount there is no route yet that could be sent elsewhere.
        if( receiverSteps != 0 && current.mAmount > 0.0 )
        {
            const std::vector<std::uint32_t> planetIds = tradeOffers( world, factionId );
            const auto                       it        = std::find( planetIds.begin(), planetIds.end(), current.mReceiverPlanetId );
            const int                        count     = static_cast<int>( planetIds.size() );
            const int                        index     = static_cast<int>( it - planetIds.begin() ) + receiverSteps;
            next.mReceiverPlanetId                     = planetIds[ static_cast<std::size_t>( ( index % count + count ) % count ) ];
        }
        if( next.mAmount == current.mAmount && next.mReceiverPlanetId == current.mReceiverPlanetId )
            return std::nullopt;
        return next;
    }

    SetTradeRoute currentTrade( const WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId )
    {
        const TradeRoute* route = trade::findRoute( world, factionId, sellerPlanetId );
        if( route && trade::isValid( world, *route ) )
            return { factionId, sellerPlanetId, route->mReceiverPlanetId, route->mAmount };
        const std::vector<std::uint32_t> planetIds = tradeOffers( world, factionId );
        const Faction*                   faction   = world.findFaction( factionId );
        if( !faction || planetIds.empty() )
            return { factionId, sellerPlanetId, 0, 0.0 };
        const bool hasHomeworld = std::find( planetIds.begin(), planetIds.end(), faction->mHomeworldId ) != planetIds.end();
        return { factionId, sellerPlanetId, hasHomeworld ? faction->mHomeworldId : planetIds.front(), 0.0 };
    }

    std::vector<TradeRow> offerRows( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<TradeRow> rows{ { factionId, 0 } };
        for( const std::uint32_t planetId : tradeOffers( world, factionId ) )
            rows.push_back( { factionId, planetId } );
        return rows;
    }

    std::vector<TradeRow> purchaseRows( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<TradeRow> rows;
        for( const auto& [ sellerId, seller ] : world.mFactions )
        {
            // A route stays visible while the seller offers nothing.
            if( trade::canBuyResearchFrom( world, factionId, sellerId )
                && ( seller.mResearchOffer > 0.0 || trade::findResearchRoute( world, factionId, sellerId ) ) )
                rows.push_back( { sellerId, 0 } );
        }
        std::sort( rows.begin(), rows.end(), []( const TradeRow& a, const TradeRow& b ) { return a.mFactionId < b.mFactionId; } );
        for( const std::uint32_t planetId : tradePartners( world, factionId ) )
            rows.push_back( { world.findPlanet( planetId )->mOwnerFactionId, planetId } );
        return rows;
    }

    std::vector<std::uint32_t> tradeOffers( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<std::uint32_t> planetIds;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( planet.mOwnerFactionId == factionId )
                planetIds.push_back( planet.mId );
        }
        std::sort( planetIds.begin(), planetIds.end() );
        return planetIds;
    }

    std::vector<std::uint32_t> tradePartners( const WorldState& world, std::uint32_t factionId )
    {
        std::vector<std::uint32_t> planetIds;
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            // A route stays visible while the seller offers nothing.
            if( trade::canBuyFrom( world, factionId, planet.mId )
                && ( planet.mIndustryOffer > 0.0 || trade::findRoute( world, factionId, planet.mId ) ) )
                planetIds.push_back( planet.mId );
        }
        std::sort( planetIds.begin(), planetIds.end() );
        return planetIds;
    }

} // namespace gm
