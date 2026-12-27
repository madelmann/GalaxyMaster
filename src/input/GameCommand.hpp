#pragma once

#include "world/Types.hpp"

#include <cstdint>
#include <variant>

namespace gm {

struct QuitGame {};
struct ResetCamera {};
struct ToggleColonization {};
struct ToggleBuildingPlacement {};
struct SelectShip {
    Vec2 worldPosition;
};
struct MoveShip {
    Vec2 destination;
};
struct PlaceBuilding {
    Vec2 worldPosition;
};
struct ColonizePlanet {
    Vec2 worldPosition;
};

using GameCommand = std::variant<
    QuitGame,
    ResetCamera,
    ToggleColonization,
    ToggleBuildingPlacement,
    SelectShip,
    MoveShip,
    PlaceBuilding,
    ColonizePlanet>;

} // namespace gm
