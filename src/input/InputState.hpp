#pragma once

// library includes
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    enum class NeutralKey
    {
        None,
        Escape,
        Home,
        Digit1,
        Digit2,
        Digit3,
        Digit4,
        Digit5,
        Digit6,
        Digit7,
        Digit8,
        Digit9,
        A,
        D,
        W,
        S,
        Left,
        Right,
        Up,
        Down,
    };

    enum class NeutralMouseButton
    {
        Left,
        Right,
    };

    struct NeutralKeyEvent
    {
        NeutralKey key{ NeutralKey::None };
        bool       repeat{ false };
    };

    struct NeutralMouseButtonEvent
    {
        NeutralMouseButton button{ NeutralMouseButton::Left };
        float              x{ 0.0F };
        float              y{ 0.0F };
    };

    struct NeutralMouseWheelEvent
    {
        float y{ 0.0F };
    };

    struct InputState
    {
        bool                                 quitRequested{ false };
        std::vector<NeutralKeyEvent>         keyEvents;
        std::vector<NeutralMouseButtonEvent> mouseButtonDown;
        std::vector<NeutralMouseWheelEvent>  mouseWheel;
        bool                                 keyA{ false };
        bool                                 keyD{ false };
        bool                                 keyW{ false };
        bool                                 keyS{ false };
        bool                                 keyLeft{ false };
        bool                                 keyRight{ false };
        bool                                 keyUp{ false };
        bool                                 keyDownHeld{ false };
        Vec2                                 mousePosition{};
        bool                                 pointerInWindow{ false }; // The focused window contains the pointer.
    };

} // namespace gm
