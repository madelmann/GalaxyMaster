#pragma once

// library includes
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

// project includes
#include "ai/AIProfile.hpp"
#include "ai/Difficulty.hpp"
#include "core/GameCommand.hpp"
#include "core/WorldRules.hpp"

namespace gm
{

    // A rival warship that an AI has seen.
    struct Sighting
    {
        ShipType mType{ ShipType::Fighter };
        double   mSeconds{ 0.0 }; // Since it was last in sight.
    };

    class NeutralAI
    {
     public:
        void configure( std::uint32_t factionIdValue, std::uint32_t homeworldIdValue, AIProfile profileValue = AIProfile::Conqueror,
                        double aggressionValue = 1.0, double developmentSecondsValue = 0.0,
                        Difficulty difficultyValue = Difficulty::Normal );
        std::vector<GameCommand> update( const WorldState& world, const WorldRules& worldRules, double deltaSeconds );

        std::uint32_t                     mFactionId{ 0 };
        std::uint32_t                     mHomeworldId{ 0 };
        AIProfile                         mProfile{ AIProfile::Conqueror };
        double                            mAggression{ 1.0 };         // From 0 to 1.
        double                            mDevelopmentSeconds{ 0.0 }; // Between the later buildings of a neutral planet; 0 for none.
        Difficulty                        mDifficulty{ Difficulty::Normal };
        double                            mSecondsSinceUpdate{ 0.0 };
        std::map<std::uint32_t, Sighting> mSightings; // By ship.

     private:
        static constexpr double      kFriendlyAggression    = 0.25;   // Below this it offers friendship.
        static constexpr double      kHostileAggression     = 0.5;    // From here on it seeks war.
        static constexpr double      kForgivingSeconds      = 300.0;  // From peace to friendship.
        static constexpr double      kPeacefulSeconds       = 600.0;  // Before an aggressive AI breaks a peace.
        static constexpr double      kWearySeconds          = 180.0;  // Before a peaceful AI offers to end a war.
        static constexpr double      kPeaceAggression       = 0.3;    // Agrees to peace without any credits.
        static constexpr double      kPeacePrice            = 2000.0; // Credits it wants per aggression above that.
        static constexpr double      kPeaceDiscount         = 400.0;  // For every further enemy it has.
        static constexpr double      kDefendedDistance      = 60.0;   // Around its planets.
        static constexpr double      kFleetIncomeShare      = 0.5;    // What a conqueror spends on warships.
        static constexpr double      kMemorySeconds         = 180.0;  // How long it remembers a rival ship.
        static constexpr double      kGuardDistance         = 15.0;
        static constexpr std::size_t kGuardShare            = 3; // One part in this many does not raid.
        static constexpr std::size_t kMaxGuards             = 6; // Warships in peace.
        static constexpr std::size_t kMixedFleetSize        = 4; // From here on half of it are larger ships.
        static constexpr std::size_t kPlanetsPerWarship     = 4;
        static constexpr std::size_t kRaidFleetSize         = 3;
        static constexpr double      kRepairReserveSeconds  = 60.0;  // Set aside for each repair.
        static constexpr double      kReserveSeconds        = 300.0; // Its credits have to last this long.
        static constexpr double      kSpareCredits          = 500.0; // Left for ships after paying for a large building.
        static constexpr double      kBusyOfferShare        = 0.25;  // Of its industry while a planet builds something.
        static constexpr double      kNeutralOfferShare     = 0.5;
        static constexpr double      kFoundingSeconds       = 900.0; // For the first plan of a neutral planet.
        static constexpr double      kUpdateIntervalSeconds = 2.0;

        // Whether these credits cover the price and then the upkeep for a while.
        bool canAfford( const WorldState& world, double credits, double price, double upkeep ) const;
        // Orders the next missing building of each planet's plan, but a Windtrap first
        // where energy runs short. Destroyed buildings are replaced that way too.
        // Pays with the credits left for this update.
        void commandBuildings( const WorldState& world, const WorldRules& worldRules, const Faction& faction, double& credits,
                               std::vector<GameCommand>& commands ) const;
        // Chooses an attitude towards everyone it meets, answers peace offers, and ends or
        // starts wars, all depending on its aggression. It starts one war at a time,
        // on the easy difficulty only later in the match. With
        // several enemies it seeks peace with all but the main one, even for credits.
        void commandDiplomacy( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const;
        // Has damaged buildings repaired, those with weapons first. Sets aside what the
        // repairs cost for a while, so that they do not wait for new ships and buildings.
        void commandRepairs( const WorldState& world, double& credits, std::vector<GameCommand>& commands ) const;
        // Offers research it can spare and buys from its cheapest friends as long as its credits
        // last.
        void commandResearchTrade( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const;
        // Sends idle ships off and orders new ones: one scout until the galaxy is
        // explored, warships in proportion to its planets, and a colony ship whenever
        // there is a free planet left for it. Scraps warships it can no longer pay.
        // Pays with the credits left for this update.
        void commandShips( const WorldState& world, const WorldRules& worldRules, const Faction& faction, double& credits,
                           std::vector<GameCommand>& commands ) const;
        // Offers what its planets can spare, and buys industry for busy planets from its
        // cheapest friends as long as its credits last. Leaves sellers that become too dear.
        void commandTrade( const WorldState& world, const Faction& faction, std::vector<GameCommand>& commands ) const;
        // Attacks a rival ship in sight, first of all near its own planets, otherwise the raided planet, if there
        // is one. Without either it returns to the homeworld.
        // Damaged ships go there for repairs, badly damaged ones even from a fight.
        void commandWarship( const WorldState& world, const Ship& warship, std::uint32_t raidedPlanetId,
                             std::vector<GameCommand>& commands ) const;
        // How many buildings beyond its first plan a neutral planet should have by now.
        std::size_t developedBuildings( const WorldState& world ) const;
        // The factions it is at war with or has a declared war with, except neutral planets.
        std::size_t enemyCount( const WorldState& world ) const;
        // The best purchase for one of its planets, or none. The budget is in credits per
        // second.
        std::optional<SetTradeRoute> findPurchase( const WorldState& world, const Planet& receiver, double budget ) const;
        // The best purchase of research, or none. The budget is in credits per second.
        std::optional<SetResearchRoute> findResearchPurchase( const WorldState& world, double budget ) const;
        // Whether it may found another colony now, given those on their way. Only easy
        // opponents have to wait.
        bool hasTimeForColony( const WorldState& world, std::size_t underway ) const;
        // Whether all its planets have the defences of their plans.
        bool isFortified( const WorldState& world, const Faction& faction ) const;
        bool isNearOwnPlanet( const WorldState& world, const Vec2& position ) const;
        // Whether its warships should go for this ship. Defenders stay near their planets.
        bool isWorthAttacking( const WorldState& world, const Ship& ship ) const;
        // The one it goes on fighting if it has several: the owner of the planet it raids.
        std::uint32_t mainEnemy( const WorldState& world, const Faction& faction ) const;
        // Goes on from another planet if the homeworld was lost.
        void moveBase( const WorldState& world );
        // The closest enemy planet it has discovered; 0 for none.
        std::uint32_t nearestRivalPlanet( const WorldState& world, const Faction& faction ) const;
        // The credits for which it agrees to peace, less with several enemies; if negative, what it would pay itself,
        // without spending its last credits.
        double peacePrice( const Faction& faction, std::size_t enemies ) const;

        // The share of each type in the fleet it wants: half fighters and an even mix of the
        // larger ships, shifted in part towards what beats the rival warships it remembers.
        std::map<ShipType, double> wantedFleet() const;
        // Remembers the warships in its sight, except those of friends, and forgets old ones.
        void watchRivals( const WorldState& world );
        // The number of warships it wants to have, or larger ships worth as much, given those it has and whether there
        // is still room to expand.
        std::size_t wantedWarships( const WorldState& world, std::size_t warships, bool expands ) const;
    };

} // namespace gm
