#pragma once

#include "render/Camera.hpp"
#include "core/GameCommand.hpp"
#include "input/InputState.hpp"
#include "input/ViewCommand.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Types.hpp"
#include <vector>

namespace gm {

struct InputResult {
    std::vector<ViewCommand> viewCommands;
    std::vector<GameCommand> gameCommands;
};

InputResult processInput(const Camera& camera, const BottomPanel& bottomPanel,
                         const InterfaceState& interface,
                         std::uint32_t controllerId,
                         const std::vector<std::uint32_t>& factionIds,
                         const InputState& inputState);

} // namespace gm
