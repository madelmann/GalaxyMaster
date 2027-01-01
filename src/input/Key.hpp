#pragma once

// library includes
#include <cstddef>
#include <string_view>

namespace gm
{

    // The order must match the names in Key.cpp.
    enum class NeutralKey
    {
        None,
        Escape,
        Digit0, // The digits, the letters and the function keys have to stay in order.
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
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,
        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,
        Left,
        Right,
        Up,
        Down,
        Home,
        End,
        PageUp,
        PageDown,
        Insert,
        Delete,
        Space,
        Tab,
        Enter,
        Backspace,
        Comma,
        Period,
        Minus,
    };

    inline constexpr std::size_t kNeutralKeyCount = static_cast<std::size_t>( NeutralKey::Minus ) + 1;

    // None if no key has this name.
    NeutralKey keyFromName( std::string_view name );
    // As shown to the player and written to files; empty for None.
    std::string_view keyName( NeutralKey key );

} // namespace gm
