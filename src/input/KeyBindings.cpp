// library includes
#include <algorithm>

// project includes
#include "input/KeyBindings.hpp"

namespace gm
{

    bool canBind( NeutralKey key )
    {
        return key != NeutralKey::None && key != NeutralKey::Escape && !( key >= NeutralKey::Digit0 && key <= NeutralKey::Digit9 );
    }

    std::optional<KeyAction> KeyBindings::actionOf( NeutralKey key ) const
    {
        if( key == NeutralKey::None )
            return std::nullopt;
        for( std::size_t action = 0; action < mKeys.size(); ++action )
        {
            if( std::find( mKeys[ action ].begin(), mKeys[ action ].end(), key ) != mKeys[ action ].end() )
                return static_cast<KeyAction>( action );
        }
        return std::nullopt;
    }

    std::optional<KeyAction> KeyBindings::bind( KeyAction action, std::size_t slot, NeutralKey key )
    {
        const std::optional<KeyAction> previous = actionOf( key );
        if( previous )
            std::ranges::replace( mKeys[ static_cast<std::size_t>( *previous ) ], key, NeutralKey::None );
        mKeys[ static_cast<std::size_t>( action ) ][ slot ] = key;
        return previous == action ? std::nullopt : previous;
    }

    NeutralKey KeyBindings::firstKey( KeyAction action ) const
    {
        const std::array<NeutralKey, kKeysPerAction>& keys = mKeys[ static_cast<std::size_t>( action ) ];
        const auto it = std::ranges::find_if( keys, []( NeutralKey key ) { return key != NeutralKey::None; } );
        return it == keys.end() ? NeutralKey::None : *it;
    }

    bool KeyBindings::isHeld( KeyAction action, const InputState& inputState ) const
    {
        return std::ranges::any_of( mKeys[ static_cast<std::size_t>( action ) ], [ &inputState ]( NeutralKey key ) {
            return key != NeutralKey::None && inputState.mKeysHeld[ static_cast<std::size_t>( key ) ];
        } );
    }

    NeutralKey KeyBindings::key( KeyAction action, std::size_t slot ) const
    {
        return mKeys[ static_cast<std::size_t>( action ) ][ slot ];
    }

    KeyBindings::KeyBindings()
    : mKeys{ {
      { NeutralKey::W, NeutralKey::Up },
      { NeutralKey::A, NeutralKey::Left },
      { NeutralKey::S, NeutralKey::Down },
      { NeutralKey::D, NeutralKey::Right },
      { NeutralKey::Home, NeutralKey::None },
      { NeutralKey::R, NeutralKey::None },
      { NeutralKey::F, NeutralKey::None },
      { NeutralKey::T, NeutralKey::None },
      { NeutralKey::Comma, NeutralKey::None },
      { NeutralKey::Period, NeutralKey::None },
      { NeutralKey::F5, NeutralKey::None },
      { NeutralKey::F9, NeutralKey::None },
      { NeutralKey::F1, NeutralKey::None },
      { NeutralKey::F2, NeutralKey::None },
      { NeutralKey::F3, NeutralKey::None },
      } }
    {
    }

} // namespace gm
