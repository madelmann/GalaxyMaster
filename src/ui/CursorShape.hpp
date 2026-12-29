#pragma once

namespace gm
{

    enum class CursorShape
    {
        Arrow,
        Active, // Over something that can be clicked or selected.
        Attack, // Selected warships would attack this ship.
        Build,
        Colonize,
        Demolish,
        Blocked, // The current action is not possible here.
        Move,    // Selected ships would move here.
        Repair,
        ScrollNorth,
        ScrollNorthEast,
        ScrollEast,
        ScrollSouthEast,
        ScrollSouth,
        ScrollSouthWest,
        ScrollWest,
        ScrollNorthWest,
    };

    inline constexpr int kCursorShapeCount = 17;

} // namespace gm
