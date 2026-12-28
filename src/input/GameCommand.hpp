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
struct ToggleDemolition {};
struct ToggleResearchWindow {};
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
// Right click on the world: cancel an unfinished building or move selected ships.
struct ContextClick {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
};
struct PlaceBuilding {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
    BuildingType type{BuildingType::CommandCenter};
};
struct CancelConstruction {
    std::uint32_t controllerId{0};
    std::uint32_t planetId{0};
    std::uint32_t orderId{0};
};
struct DemolishBuilding {
    std::uint32_t controllerId{0};
    Vec2 worldPosition;
};
struct SelectResearch {
    std::uint32_t controllerId{0};
    Technology technology{Technology::Mining};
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
    ToggleDemolition,
    ToggleResearchWindow,
    ToggleBuildingPlacement,
    PanCamera,
    ZoomCameraContinuous,
    ZoomCameraStepped,
    UpdateCameraZoom,
    SelectPlanet,
    SelectShip,
    MoveSelectedShips,
    ContextClick,
    PlaceBuilding,
    CancelConstruction,
    DemolishBuilding,
    SelectResearch,
    ColonizePlanet>;

} // namespace gm
