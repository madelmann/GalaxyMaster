#pragma once

// library includes
#include <cstdint>

namespace gm
{

    // How well the opponents play. Like the profiles it only changes their decisions, never
    // the rules or their output.
    enum class Difficulty : std::uint8_t
    {
        Easy, // Expands slowly, starts wars late, has small fleets and does not react to those of its rivals.
        Normal,
        Hard, // Has large fleets and reacts strongly.
    };

    inline constexpr int kDifficultyCount = 3;

} // namespace gm
