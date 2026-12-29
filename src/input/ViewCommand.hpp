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
    // Moves the camera to a point of the galaxy, from (0, 0) in its upper left corner
    // to (1, 1) in its lower right one.
    struct CenterCamera
    {
        Vec2 mGalaxyShare;
    };
    struct JumpToFactionHomeworld
    {
        std::uint32_t mFactionId{ 0 };
    };
    struct CancelAction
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
        BuildingType mBuildingType{ BuildingType::CommandCenter };
    };
    struct PanCamera
    {
        Vec2 mDirection;
    };
    struct ZoomCameraContinuous
    {
        Vec2   mAnchor;
        double mFactor;
    };
    struct ZoomCameraStepped
    {
        Vec2 mAnchor;
        int  mDirection;
    };
    // Left click on the world: select a ship, a building or, failing that, a planet.
    struct SelectAt
    {
        Vec2 mWorldPosition;
    };
    // The box that starts with a left click on the world follows the pointer and
    // selects the ships inside when the button is released.
    struct DragSelectionBox
    {
        Vec2 mWorldPosition;
    };
    struct FinishSelectionBox
    {
    };
    // Right click on the world: issues the game command that fits what is there.
    struct ContextClick
    {
        Vec2 mWorldPosition;
    };

    using ViewCommand = std::variant<OpenStartScreen, ResetCamera, CenterCamera, JumpToFactionHomeworld, CancelAction, ToggleDemolition,
                                     ToggleResearchWindow, ToggleBuildingPlacement, PanCamera, ZoomCameraContinuous, ZoomCameraStepped,
                                     SelectAt, DragSelectionBox, FinishSelectionBox, ContextClick>;

} // namespace gm
