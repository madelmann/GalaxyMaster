#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // Commands that change the match. Human players and AIs issue the same ones, and
    // WorldRules::execute is the only place that applies them. They must not depend
    // on anything local, such as the camera, the zoom level or a selection.

    struct PlaceBuilding
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mPlanetId{ 0 }; // The position must be on this planet.
        Vec2          mWorldPosition;
        BuildingType  mType{ BuildingType::CommandCenter };
    };
    struct BuildShip
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mPlanetId{ 0 };
        std::uint32_t mStarportId{ 0 }; // A completed Starport on this planet.
        ShipType      mType{ ShipType::Scout };
    };
    // Cancels a building or a ship.
    struct CancelConstruction
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mPlanetId{ 0 };
        std::uint32_t mOrderId{ 0 };
    };
    struct DemolishBuilding
    {
        std::uint32_t mControllerId{ 0 };
        Vec2          mWorldPosition;
    };
    // Starts or stops the repair of a building.
    struct RepairBuilding
    {
        std::uint32_t mControllerId{ 0 };
        Vec2          mWorldPosition;
        bool          mStarts{ true };
    };
    // Removes one of the faction's own ships, which ends its upkeep.
    struct ScrapShip
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mShipId{ 0 };
    };
    struct SelectResearch
    {
        std::uint32_t mControllerId{ 0 };
        Technology    mTechnology{ Technology::Mining };
    };
    // Sends a colony ship to the planet; the colony is founded on arrival.
    struct ColonizePlanet
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mShipId{ 0 };
        std::uint32_t mPlanetId{ 0 };
    };
    struct MoveShips
    {
        std::uint32_t              mControllerId{ 0 };
        std::vector<std::uint32_t> mShipIds;
        Vec2                       mDestination;
    };

    // Pursues a rival ship until it is destroyed or out of sight. Unarmed ships
    // among these ignore the order.
    struct AttackShip
    {
        std::uint32_t              mControllerId{ 0 };
        std::vector<std::uint32_t> mShipIds;
        std::uint32_t              mTargetShipId{ 0 };
    };

    // Attacks the defences and then the Command Centre of a rival planet. Unarmed
    // ships among these ignore the order.
    struct AttackPlanet
    {
        std::uint32_t              mControllerId{ 0 };
        std::vector<std::uint32_t> mShipIds;
        std::uint32_t              mPlanetId{ 0 };
    };

    // Buys industry from a planet for one of the faction's own, or changes the route that
    // already exists from there. An amount of 0 ends it. While the seller asks more than
    // the price given here, nothing is traded.
    struct SetTradeRoute
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mSellerPlanetId{ 0 };
        std::uint32_t mReceiverPlanetId{ 0 };
        double        mAmount{ 0.0 };               // Industry per second.
        double        mPrice{ kDefaultTradePrice }; // The most to pay per point.
    };

    // Offers industry of an own planet to all friendly factions.
    struct SetTradeOffer
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mPlanetId{ 0 };
        double        mAmount{ 0.0 };               // Industry per second.
        double        mPrice{ kDefaultTradePrice }; // Asked per point.
    };

    // Buys research from a friendly faction, or changes the amount. An amount of 0 ends it.
    // The price works like that of industry.
    struct SetResearchRoute
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mSellerFactionId{ 0 };
        double        mAmount{ 0.0 };               // Research per second.
        double        mPrice{ kDefaultTradePrice }; // The most to pay per point.
    };

    // Offers research to all friendly factions.
    struct SetResearchOffer
    {
        std::uint32_t mControllerId{ 0 };
        double        mAmount{ 0.0 };               // Research per second.
        double        mPrice{ kDefaultTradePrice }; // Asked per point.
    };

    // Attacks a single building of a rival planet and nothing else there. Unarmed ships
    // among these ignore the order.
    struct AttackBuilding
    {
        std::uint32_t              mControllerId{ 0 };
        std::vector<std::uint32_t> mShipIds;
        std::uint32_t              mPlanetId{ 0 };
        std::uint32_t              mBuildingId{ 0 };
    };

    // Chooses how the faction stands to another one it has met. See diplomacy::setAttitude.
    struct SetAttitude
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mFactionId{ 0 };
        Attitude      mAttitude{ Attitude::Neutral };
    };
    struct OfferPeace
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mFactionId{ 0 };
        double        mCredits{ 0.0 }; // A gift or, if negative, a demand.
    };
    struct AnswerPeace
    {
        std::uint32_t mControllerId{ 0 };
        std::uint32_t mFactionId{ 0 };
        bool          mAccepts{ false };
        // What a side that declines would accept; positive if it wants credits.
        std::optional<double> mPrice{};
    };

    using GameCommand = std::variant<PlaceBuilding, BuildShip, CancelConstruction, DemolishBuilding, SelectResearch, ColonizePlanet,
                                     MoveShips, AttackShip, AttackPlanet, ScrapShip, SetTradeRoute, AttackBuilding, SetAttitude, OfferPeace,
                                     AnswerPeace, SetTradeOffer, SetResearchRoute, SetResearchOffer, RepairBuilding>;

} // namespace gm
