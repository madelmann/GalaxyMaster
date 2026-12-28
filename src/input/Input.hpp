#pragma once

#include "render/Camera.hpp"
#include "input/GameCommand.hpp"
#include "ui/BottomPanel.hpp"
#include "world/Types.hpp"
#include <SDL3/SDL.h>
#include <vector>

namespace gm {

struct InputResult {
    std::vector<GameCommand> commands;
};

InputResult processInput(Camera& camera, const BottomPanel& bottomPanel,
                         const InterfaceState& interface,
                         std::uint32_t controllerId,
                         double deltaSeconds);

} // namespace gm
