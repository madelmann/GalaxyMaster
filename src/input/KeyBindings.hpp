#pragma once

// library includes
#include <array>
#include <cstddef>
#include <optional>

// project includes
#include "input/InputState.hpp"
#include "input/Key.hpp"

namespace gm
{

    // What the player can put on other keys.
    enum class KeyAction
    {
        ScrollUp,
        ScrollLeft,
        ScrollDown,
        ScrollRight,
        ResetCamera,
        ToggleResearch,
        ToggleDiplomacy,
        ToggleTrade,
        PreviousPlanet,
        NextPlanet,
        QuickSave,
        QuickLoad,
        GameSpeed1, // Only in debug mode.
        GameSpeed2,
        GameSpeed3,
    };

    inline constexpr std::size_t kKeyActionCount = static_cast<std::size_t>( KeyAction::GameSpeed3 ) + 1;
    inline constexpr std::size_t kKeysPerAction  = 2;

    // Escape and the digits always keep their meaning.
    bool canBind( NeutralKey key );

    // The keys for each action. A key never has two actions.
    class KeyBindings
    {
     public:
        // The usual keys.
        KeyBindings();

        // None if the key has no action.
        std::optional<KeyAction> actionOf( NeutralKey key ) const;
        // None clears the slot. Takes the key from the action that had it and returns that action.
        std::optional<KeyAction> bind( KeyAction action, std::size_t slot, NeutralKey key );
        // None if nothing is bound to the action.
        NeutralKey firstKey( KeyAction action ) const;
        bool       isHeld( KeyAction action, const InputState& inputState ) const;
        NeutralKey key( KeyAction action, std::size_t slot ) const;

        bool operator==( const KeyBindings& ) const = default;

     private:
        std::array<std::array<NeutralKey, kKeysPerAction>, kKeyActionCount> mKeys;
    };

} // namespace gm
