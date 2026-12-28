#pragma once

#include "world/Types.hpp"

#include <cstdint>
#include <variant>

namespace gm {

struct QuitGame {};
struct ResetCamera {};
struct JumpToFactionHomeworld {
    std::uint32_t factionId{0};
};
struct CancelAction {};
struct ToggleColonization {};
struct ToggleBuildingPlacement {
    BuildingType buildingType{BuildingType::CommandCenter};
};
struct PanCamera {
    Vec2 direction;
};
struct ZoomCameraContinuous {
    Vec2 anchor;
    double factor;
};
struct ZoomCameraStepped {
    Vec2 anchor;
    int direction;
};
struct UpdateCameraZoom {
    double deltaSeconds;
};
struct SelectPlanet {
    Vec2 worldPosition;
};
struct SelectShip {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
};
struct MoveSelectedShips {
    std::uint32_t controllerId{0};
    Vec2 destination;
};
struct PlaceBuilding {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
    BuildingType type{BuildingType::CommandCenter};
};
struct ColonizePlanet {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
};

using GameCommand = std::variant<
    QuitGame,
    ResetCamera,
    JumpToFactionHomeworld,
    CancelAction,
    ToggleColonization,
    ToggleBuildingPlacement,
    PanCamera,
    ZoomCameraContinuous,
    ZoomCameraStepped,
    UpdateCameraZoom,
    SelectPlanet,
    SelectShip,
    MoveSelectedShips,
    PlaceBuilding,
    ColonizePlanet>;

} // namespace gm
