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

    using GameCommand = std::variant<PlaceBuilding, BuildShip, CancelConstruction, DemolishBuilding, SelectResearch, ColonizePlanet, MoveShips>;

} // namespace gm
