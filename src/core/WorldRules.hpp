#pragma once

// library includes
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/GameCommand.hpp"
#include "core/MatchSetup.hpp"
#include "core/WorldState.hpp"
#include "world/Placement.hpp"
#include "world/PlacementPreview.hpp"
#include "world/Types.hpp"

namespace gm
{

    class WorldRules
    {
     public:
        static constexpr std::size_t kMaxBuildQueueLength      = 5;
        static constexpr double      kOrderedRepairRate        = 2.0; // Hit points per second for each building.
        static constexpr double      kRepairCreditsPerHitPoint = 2.0;

        // --- Colonies ---
        // Whether the faction has discovered the planet and could place a command centre
        // there: nobody owns it, or it is the faction's own and has lost its centre.
        bool canColonize( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId ) const;
        bool colonizePlanet( WorldState& world, std::uint32_t planetId, std::uint32_t factionId );
        bool placeCommandCenter( WorldState& world, std::uint32_t planetId );
        // Sends one of the faction's colony ships to found a colony.
        bool sendColonyShip( WorldState& world, std::uint32_t factionId, std::uint32_t shipId, std::uint32_t planetId );

        // --- Commands ---
        // Applies a player's or AI's command. Returns false, changing nothing, if the
        // rules do not allow it.
        bool execute( WorldState& world, const GameCommand& command );

        // --- Construction ---
        // The centre of the building, from which its weapon range counts.
        static Vec2 buildingPosition( const WorldState& world, const Planet& planet, const SurfaceBuilding& building );
        // Adds a ship to the queue of a completed Starport and takes its price.
        bool buildShip( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t starportId, ShipType type );
        // Removes an unfinished building or ship from its queue; its progress is lost,
        // but the price of a ship is refunded.
        bool cancelOrder( WorldState& world, std::uint32_t factionId, std::uint32_t planetId, std::uint32_t orderId );
        bool cancelOrderAt( WorldState& world, std::uint32_t factionId, const Vec2& position );
        // Removes a completed or unfinished building without any refund, except for the
        // ships that a Starport has not completed. The command
        // centre holds the colony and cannot be demolished.
        bool                           demolishAt( WorldState& world, std::uint32_t factionId, const Vec2& position );
        static const BuildingInstance* findBuildingAt( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        // A free special site if there is a matching one, otherwise the free site nearest
        // the command centre that keeps special sites free, if the faction can order
        // this building there now.
        std::optional<Vec2> findBuildingSite( const WorldState& world, std::uint32_t factionId, std::uint32_t planetId,
                                              BuildingType type ) const;
        // Finds an unfinished building, whether waiting or under construction.
        static const ConstructionOrder* findOrderAt( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        static bool                     isBuildQueueFull( const WorldState& world, std::uint32_t planetId );
        static bool                     isShipQueueFull( const WorldState& world, std::uint32_t starportId );
        // What the faction pays for a building or ship; nothing with the debug shortcut.
        static double orderPrice( const Faction& faction, double listPrice );
        bool          placeBuildingAtWorldPosition( WorldState& world, std::uint32_t factionId, const Vec2& position, BuildingType type );
        std::optional<PlacementPreview> previewBuilding( const WorldState& world, std::uint32_t factionId, const Vec2& position,
                                                         BuildingType type ) const;
        // Removes one of the faction's ships without any refund.
        bool scrapShip( WorldState& world, std::uint32_t factionId, std::uint32_t shipId );

        // Share of the damage that the planet's best shield keeps from its buildings. It
        // weakens without enough energy or credits.
        static double shieldStrength( const WorldState& world, const Planet& planet );

        // --- Match ---
        bool initializeMatch( WorldState& world, const MatchSetup& setup, std::string& error );
        // Spends the industry of every planet, including what trade routes move, on its
        // queues. Buyers pay for their routes in the same step.
        void updateConstruction( WorldState& world, double deltaSeconds );
        void updateEconomy( WorldState& world, double deltaSeconds );
        // Advances the match clock. A faction without planets and colony ships is
        // defeated and loses its other ships; the last one left wins. A match without
        // opponents never ends.
        void updateOutcome( WorldState& world, double deltaSeconds );

        // --- Research ---
        // Research flows into one technology at a time; switching keeps the
        // progress. While none is chosen, research is lost.
        bool selectResearch( WorldState& world, std::uint32_t factionId, Technology technology );

        // --- Ships ---
        // Sends the faction's armed ships among these to destroy one building of a rival
        // planet. They stop there until they get a new order.
        bool attackBuilding( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds, std::uint32_t planetId,
                             std::uint32_t buildingId );
        // Sends the faction's armed ships among these to a rival planet. Once its command
        // centre and all defences are destroyed, nobody owns it any more; whoever founds
        // a colony there also gets the buildings that are left.
        bool attackPlanet( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds, std::uint32_t planetId );
        // Sends the faction's armed ships among these after a rival ship in sight.
        bool attackShip( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds, std::uint32_t targetShipId );
        // Ships are only repaired while they are over a planet.
        static bool isInRepairRange( const Planet& planet, const Vec2& position );
        // Whether one of the faction's ships or planets currently sees this position.
        static bool isInSight( const WorldState& world, std::uint32_t factionId, const Vec2& position );
        // Whether a Repair Station or a command centre is working on this ship now.
        static bool isUnderRepair( const WorldState& world, const Ship& ship );
        // Sends the faction's own ships among these to the destination. Each gets a free
        // place of its own there, the nearest one if the destination is taken.
        bool moveShips( WorldState& world, std::uint32_t factionId, const std::vector<std::uint32_t>& shipIds, const Vec2& destination );
        // Armed ships fire at what is in range: at their target ship, otherwise at the
        // nearest rival ship or defence, and last at the command centre of a planet they
        // were sent to attack. Defences fire at the nearest rival ship. All shots of a
        // step hit at the same time. Destroyed buildings leave ruins. Returns what was
        // destroyed in this step, and the shots.
        CombatEvents updateCombat( WorldState& world, double deltaSeconds );
        // Starts or stops the repair of the faction's own building here. It goes on by
        // itself until the building is intact, and pauses while there are no credits.
        bool repairAt( WorldState& world, std::uint32_t factionId, const Vec2& position, bool starts );
        // Repair Stations restore the owner's ships over their planet and the buildings
        // on it. They share their rate evenly among all that are damaged, suffer from
        // energy shortages and stop when the owner has no credits left. Command centres
        // repair ships only, slowly and at a fixed rate. Buildings that their owner has
        // chosen are repaired as well, everywhere and for the same price.
        void updateRepairs( WorldState& world, double deltaSeconds );
        // Moves all ships, uncovers what they see on the way and founds the colonies
        // of colony ships that have arrived.
        void updateShips( WorldState& world, double deltaSeconds );

        // --- Trade ---
        // Creates, changes or, with an amount of 0, ends the purchase of research from a
        // friendly faction. It pauses while the seller asks more than the price given here.
        bool setResearchRoute( WorldState& world, std::uint32_t factionId, std::uint32_t sellerId, double amount, double price );
        // Creates, changes or, with an amount of 0, ends the faction's route from a planet
        // it can buy from. Routes also end when a partner loses its planet or at war.
        bool setTradeRoute( WorldState& world, std::uint32_t factionId, std::uint32_t sellerPlanetId, std::uint32_t receiverPlanetId,
                            double amount, double price );

     private:
        // --- Commands ---
        bool apply( WorldState& world, const AnswerPeace& command );
        bool apply( WorldState& world, const AttackBuilding& command );
        bool apply( WorldState& world, const AttackPlanet& command );
        bool apply( WorldState& world, const AttackShip& command );
        bool apply( WorldState& world, const BuildShip& command );
        bool apply( WorldState& world, const CancelConstruction& command );
        bool apply( WorldState& world, const ColonizePlanet& command );
        bool apply( WorldState& world, const DemolishBuilding& command );
        bool apply( WorldState& world, const MoveShips& command );
        bool apply( WorldState& world, const OfferPeace& command );
        bool apply( WorldState& world, const PlaceBuilding& command );
        bool apply( WorldState& world, const RepairBuilding& command );
        bool apply( WorldState& world, const ScrapShip& command );
        bool apply( WorldState& world, const SelectResearch& command );
        bool apply( WorldState& world, const SetAttitude& command );
        bool apply( WorldState& world, const SetResearchOffer& command );
        bool apply( WorldState& world, const SetResearchRoute& command );
        bool apply( WorldState& world, const SetTradeOffer& command );
        bool apply( WorldState& world, const SetTradeRoute& command );

        PlacementService mPlacementService;
    };

} // namespace gm
