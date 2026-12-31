// library includes
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// project includes
#include "core/Diplomacy.hpp"
#include "core/WorldRules.hpp"
#include "world/Exploration.hpp"

namespace gm::diplomacy
{
    namespace
    {

        constexpr double kContactCheckSeconds = 1.0;

        // The faction's own place in the relation.
        std::size_t indexOf( const Relation& relation, std::uint32_t factionId )
        {
            return relation.mFactionIds[ 0 ] == factionId ? 0 : 1;
        }

        Relation* mutableRelation( WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
        {
            return const_cast<Relation*>( findRelation( world, factionId, otherId ) );
        }

        // Whether the faction knows a planet of the other one or sees one of its ships.
        bool sees( const WorldState& world, const Faction& faction, std::uint32_t otherId )
        {
            return knowsPlanetOf( world, faction, otherId )
                   || std::any_of( world.mShips.begin(), world.mShips.end(), [ & ]( const auto& entry ) {
                          return entry.second.mFactionId == otherId && WorldRules::isInSight( world, faction.mId, entry.second.mPosition );
                      } );
        }

        Standing standingOf( const Relation& relation )
        {
            if( relation.mWarningSeconds > 0.0 )
                return Standing::WarDeclared;
            const auto& [ first, second ] = relation.mAttitudes;
            if( first == Attitude::Hostile || second == Attitude::Hostile )
                return Standing::War;
            if( !first || !second )
                return Standing::Unsettled;
            return first == Attitude::Friendly && second == Attitude::Friendly ? Standing::Friendly : Standing::Neutral;
        }

        void makeContact( WorldState& world )
        {
            std::vector<const Faction*> factions;
            for( const auto& [ factionId, faction ] : world.mFactions )
            {
                (void)factionId;
                if( !faction.mIsDefeated )
                    factions.push_back( &faction );
            }
            // The map has no fixed order, but the order of the relations should be.
            std::sort( factions.begin(), factions.end(), []( const Faction* a, const Faction* b ) { return a->mId < b->mId; } );
            for( std::size_t i = 0; i < factions.size(); ++i )
            {
                for( std::size_t j = i + 1; j < factions.size(); ++j )
                {
                    const Faction& first  = *factions[ i ];
                    const Faction& second = *factions[ j ];
                    if( !findRelation( world, first.mId, second.mId )
                        && ( sees( world, first, second.mId ) || sees( world, second, first.mId ) ) )
                    {
                        world.mRelations.push_back( { .mFactionIds = { first.mId, second.mId } } );
                    }
                }
            }
        }

        // Removes an offer that did not lead to peace and returns its credits.
        void withdrawOffer( WorldState& world, Relation& relation )
        {
            Faction* faction = relation.mPeaceOffer ? world.findFaction( relation.mPeaceOffer->mFactionId ) : nullptr;
            if( faction )
                faction->mResources.mCredits += std::max( relation.mPeaceOffer->mCredits, 0.0 );
            relation.mPeaceOffer = std::nullopt;
        }

    } // namespace

    bool answerPeace( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, bool accepts, std::optional<double> price )
    {
        Relation* relation = mutableRelation( world, factionId, otherId );
        Faction*  faction  = world.findFaction( factionId );
        Faction*  other    = world.findFaction( otherId );
        if( !relation || !faction || !other || !relation->mPeaceOffer || relation->mPeaceOffer->mFactionId != otherId )
            return false;
        if( !accepts )
        {
            withdrawOffer( world, *relation );
            const std::uint32_t refusals = relation->mPeaceRefusal ? relation->mPeaceRefusal->mCount : 0;
            relation->mPeaceRefusal      = PeaceRefusal{ factionId, price, refusals + 1 };
            relation->mSeconds           = 0.0;
            return true;
        }
        // A gift was already taken from the other side; a demand is paid now.
        const double credits = relation->mPeaceOffer->mCredits;
        if( faction->mResources.mCredits < -credits )
            return false;
        faction->mResources.mCredits += credits;
        other->mResources.mCredits += std::max( -credits, 0.0 );
        relation->mAttitudes    = { Attitude::Neutral, Attitude::Neutral };
        relation->mPeaceOffer   = std::nullopt;
        relation->mPeaceRefusal = std::nullopt;
        relation->mSeconds      = 0.0;
        return true;
    }

    std::optional<Attitude> attitude( const WorldState& world, std::uint32_t factionId, std::uint32_t towardsId )
    {
        const Relation* relation = findRelation( world, factionId, towardsId );
        return relation ? relation->mAttitudes[ indexOf( *relation, factionId ) ] : std::nullopt;
    }

    bool canAttack( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
    {
        if( factionId == otherId || otherId == 0 )
            return false;
        const Standing value = standing( world, factionId, otherId );
        return value == Standing::NoContact || value == Standing::Unsettled || value == Standing::War;
    }

    bool canOfferPeace( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId, double credits )
    {
        const Relation* relation = findRelation( world, factionId, otherId );
        const Faction*  faction  = world.findFaction( factionId );
        if( !relation || !faction || !isAtWar( world, factionId, otherId ) || !std::isfinite( credits ) )
            return false;
        // The credits of an earlier offer come back when it is replaced.
        const std::optional<PeaceOffer>& earlier  = relation->mPeaceOffer;
        const double                     returned = earlier && earlier->mFactionId == factionId ? std::max( earlier->mCredits, 0.0 ) : 0.0;
        return credits <= std::max( faction->mResources.mCredits + returned, 0.0 );
    }

    const Relation* findRelation( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
    {
        const auto it = std::find_if( world.mRelations.begin(), world.mRelations.end(), [ & ]( const Relation& relation ) {
            const auto& [ first, second ] = relation.mFactionIds;
            return ( first == factionId && second == otherId ) || ( first == otherId && second == factionId );
        } );
        return it == world.mRelations.end() ? nullptr : &*it;
    }

    bool isAtWar( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
    {
        return standing( world, factionId, otherId ) == Standing::War;
    }

    bool knowsPlanetOf( const WorldState& world, const Faction& faction, std::uint32_t otherId )
    {
        const std::vector<Planet>& planets = world.mGalaxy.planets();
        return std::any_of( planets.begin(), planets.end(), [ & ]( const Planet& planet ) {
            return planet.mOwnerFactionId == otherId && hasDiscovered( faction, planet.mId );
        } );
    }

    bool offerPeace( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, double credits )
    {
        if( !canOfferPeace( world, factionId, otherId, credits ) )
            return false;
        Relation& relation = *mutableRelation( world, factionId, otherId );
        withdrawOffer( world, relation );
        world.findFaction( factionId )->mResources.mCredits -= std::max( credits, 0.0 );
        relation.mPeaceOffer = PeaceOffer{ factionId, credits };
        return true;
    }

    bool setAttitude( WorldState& world, std::uint32_t factionId, std::uint32_t otherId, Attitude value )
    {
        Relation* relation = mutableRelation( world, factionId, otherId );
        if( !relation )
            return false;
        const Standing           before = standingOf( *relation );
        std::optional<Attitude>& own    = relation->mAttitudes[ indexOf( *relation, factionId ) ];
        if( before == Standing::War || before == Standing::WarDeclared || own == value )
            return false;
        if( value == Attitude::Hostile && before == Standing::Unsettled )
        {
            startWar( world, factionId, otherId );
            return true;
        }
        own = value;
        if( value == Attitude::Hostile )
            relation->mWarningSeconds = kWarWarningSeconds;
        if( standingOf( *relation ) != before )
            relation->mSeconds = 0.0;
        return true;
    }

    Standing standing( const WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
    {
        const Relation* relation = findRelation( world, factionId, otherId );
        return relation ? standingOf( *relation ) : Standing::NoContact;
    }

    void startWar( WorldState& world, std::uint32_t factionId, std::uint32_t otherId )
    {
        Relation* relation = mutableRelation( world, factionId, otherId );
        if( !relation )
            relation = &world.mRelations.emplace_back(
            Relation{ .mFactionIds = { std::min( factionId, otherId ), std::max( factionId, otherId ) } } );
        withdrawOffer( world, *relation );
        relation->mAttitudes      = { Attitude::Hostile, Attitude::Hostile };
        relation->mWarningSeconds = 0.0;
        relation->mSeconds        = 0.0;
        relation->mPeaceRefusal   = std::nullopt;
    }

    void update( WorldState& world, double deltaSeconds )
    {
        std::erase_if( world.mRelations, [ &world ]( Relation& relation ) {
            const bool isOver = std::any_of( relation.mFactionIds.begin(), relation.mFactionIds.end(), [ &world ]( std::uint32_t factionId ) {
                const Faction* faction = world.findFaction( factionId );
                return !faction || faction->mIsDefeated;
            } );
            if( isOver )
                withdrawOffer( world, relation );
            return isOver;
        } );
        for( Relation& relation : world.mRelations )
        {
            relation.mSeconds += deltaSeconds;
            if( relation.mWarningSeconds <= 0.0 )
                continue;
            relation.mWarningSeconds -= deltaSeconds;
            if( relation.mWarningSeconds <= 0.0 )
                startWar( world, relation.mFactionIds[ 0 ], relation.mFactionIds[ 1 ] );
        }

        world.mContactCheckSeconds += deltaSeconds;
        if( world.mContactCheckSeconds < kContactCheckSeconds )
            return;
        world.mContactCheckSeconds = 0.0;
        makeContact( world );
    }

} // namespace gm::diplomacy
