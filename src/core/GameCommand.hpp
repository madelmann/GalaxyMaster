#pragma once

// library includes
#include <cstdint>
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

    using GameCommand = std::variant<PlaceBuilding, BuildShip, CancelConstruction, DemolishBuilding, SelectResearch, ColonizePlanet,
                                     MoveShips, AttackShip, AttackPlanet, ScrapShip>;

} // namespace gm
