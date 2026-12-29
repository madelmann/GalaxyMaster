#pragma once

// library includes
#include <cstdint>

namespace gm
{

    // How an AI plays. Profiles only change its decisions, never the rules.
    enum class AIProfile : std::uint8_t
    {
        Settler,   // Expands, and only raids when it is at war.
        Defender,  // Fortifies every planet before it founds another colony; never raids.
        Conqueror, // Has a fleet that grows with its income and is always hostile.
        Neutral,   // Develops its only planet and never builds ships. Not for opponents.
    };

    inline constexpr int kOpponentProfileCount = 3; // They come first.

} // namespace gm
