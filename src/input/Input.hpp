#pragma once

#include "render/Camera.hpp"
#include "input/GameCommand.hpp"
#include "input/InputState.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Types.hpp"
#include <vector>

namespace gm {

struct InputResult {
    std::vector<GameCommand> commands;
};

InputResult processInput(Camera& camera, const BottomPanel& bottomPanel,
                         const InterfaceState& interface,
                         std::uint32_t controllerId,
                         const std::vector<std::uint32_t>& factionIds,
                         const InputState& inputState);

} // namespace gm
