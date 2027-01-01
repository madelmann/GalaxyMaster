#pragma once

// library includes
#include <array>
#include <vector>

// project includes
#include "input/Key.hpp"
#include "world/Types.hpp"

namespace gm
{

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
        std::array<bool, kNeutralKeyCount>   mKeysHeld{};
        Vec2                                 mMousePosition{};
        bool                                 mLeftButtonHeld{ false };
        Vec2                                 mLeftButtonPressedAt{};    // Where the held button went down.
        bool                                 mHasFocus{ true };         // The window receives the keys.
        bool                                 mPointerInWindow{ false }; // The focused window contains the pointer.
        bool                                 mEdgeScrollAllowed{ true };
    };

} // namespace gm
