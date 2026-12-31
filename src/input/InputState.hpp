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
        Digit0, // The digits have to stay in order.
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
        R,
        F,
        T,
        Comma,
        Period,
        F5,
        F9,
    };

    enum class NeutralMouseButton
    {
        Left,
        Right,
    };

    struct NeutralKeyEvent
    {
        NeutralKey mKey{ NeutralKey::None };
        bool       mRepeat{ false };
        bool       mControl{ false }; // Held when the key went down.
    };

    struct NeutralMouseButtonEvent
    {
        NeutralMouseButton mButton{ NeutralMouseButton::Left };
        float              mX{ 0.0F };
        float              mY{ 0.0F };
    };

    struct NeutralMouseWheelEvent
    {
        float mY{ 0.0F };
    };

    struct InputState
    {
        bool                                 mQuitRequested{ false };
        bool                                 mFullscreenToggled{ false };
        std::vector<NeutralKeyEvent>         mKeyEvents;
        std::vector<NeutralMouseButtonEvent> mMouseButtonDown;
        std::vector<NeutralMouseWheelEvent>  mMouseWheel;
        bool                                 mKeyControl{ false };
        bool                                 mKeyShift{ false };
        bool                                 mKeyA{ false };
        bool                                 mKeyD{ false };
        bool                                 mKeyW{ false };
        bool                                 mKeyS{ false };
        bool                                 mKeyLeft{ false };
        bool                                 mKeyRight{ false };
        bool                                 mKeyUp{ false };
        bool                                 mKeyDownHeld{ false };
        Vec2                                 mMousePosition{};
        bool                                 mLeftButtonHeld{ false };
        Vec2                                 mLeftButtonPressedAt{};    // Where the held button went down.
        bool                                 mPointerInWindow{ false }; // The focused window contains the pointer.
        bool                                 mEdgeScrollAllowed{ true };
    };

} // namespace gm
