#pragma once

// library includes
#include <vector>

// project includes
#include "core/GameCommand.hpp"
#include "input/InputState.hpp"
#include "input/KeyBindings.hpp"
#include "input/ViewCommand.hpp"
#include "render/Camera.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Types.hpp"

namespace gm
{

    struct InputResult
    {
        std::vector<ViewCommand> mViewCommands;
        std::vector<GameCommand> mGameCommands;
    };

    // Components are -1, 0 or 1; both are 0 while the pointer is not at an edge.
    Vec2 edgeScrollDirection( const Camera& camera, const BottomPanel& bottomPanel, const InputState& inputState );

    InputResult processInput( const Camera& camera, const BottomPanel& bottomPanel, const InterfaceState& interface,
                              const KeyBindings& keyBindings, std::uint32_t controllerId, const InputState& inputState );
    // Direction of the edge zone that contains the position; zero in the middle.
    Vec2 screenEdgeAt( const Camera& camera, const Vec2& position );

} // namespace gm
