#pragma once

// library includes
#include <cstdint>
#include <variant>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // Commands that only affect this player's window: camera, selection and
    // interface. They never change the match; see core/GameCommand.hpp for those.

    struct OpenStartScreen
    {
    };
    struct ResetCamera
    {
    };
    struct JumpToFactionHomeworld
    {
        std::uint32_t factionId{ 0 };
    };
    struct CancelAction
    {
    };
    struct ToggleColonization
    {
    };
    struct ToggleDemolition
    {
    };
    struct ToggleResearchWindow
    {
    };
    struct ToggleBuildingPlacement
    {
        BuildingType buildingType{ BuildingType::CommandCenter };
    };
    struct PanCamera
    {
        Vec2 direction;
    };
    struct ZoomCameraContinuous
    {
        Vec2   anchor;
        double factor;
    };
    struct ZoomCameraStepped
    {
        Vec2 anchor;
        int  direction;
    };
    // Left click on the world: select a ship, a building or, failing that, a planet.
    struct SelectAt
    {
        Vec2 worldPosition;
    };
    // Right click on the world: issues the game command that fits what is there.
    struct ContextClick
    {
        Vec2 worldPosition;
    };

    using ViewCommand =
    std::variant<OpenStartScreen, ResetCamera, JumpToFactionHomeworld, CancelAction, ToggleColonization, ToggleDemolition,
                 ToggleResearchWindow, ToggleBuildingPlacement, PanCamera, ZoomCameraContinuous, ZoomCameraStepped, SelectAt, ContextClick>;

} // namespace gm
