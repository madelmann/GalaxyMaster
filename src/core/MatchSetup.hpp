#pragma once

// library includes
#include <cstdint>
#include <string>
#include <vector>

// project includes
#include "world/Galaxy.hpp"
#include "world/Types.hpp"

namespace gm
{

    enum class GalaxySize
    {
        Small,
        Medium,
        Large,
    };

    enum class StartingCredits
    {
        Low,
        Normal,
        High,
    };

    inline constexpr int           kMaxOpponents  = 3; // One species per biome.
    inline constexpr std::uint32_t kMaxGalaxySeed = 999999U;

    // What the player chooses on the start screen.
    struct MatchOptions
    {
        PlanetType      homeworldType{ PlanetType::Thea };
        int             opponents{ 1 };
        GalaxySize      galaxySize{ GalaxySize::Medium };
        StartingCredits startingCredits{ StartingCredits::Normal };
        std::uint32_t   galaxySeed{ 1 };
    };

    struct MatchFactionSetup
    {
        std::uint32_t id{ 0 };
        std::string   name;
        Species       species;
        std::uint32_t homeworldId{ 0 }; // 0 picks the planet farthest from other homeworlds.
        ResourceStock startingResources;
        bool          controlledByAI{ false };
    };

    struct MatchSetup
    {
        GalaxyGenerationConfig         galaxy;
        std::vector<MatchFactionSetup> factions;
        std::uint32_t                  localFactionId{ 0 };
        bool                           revealGalaxyToLocalFaction{ true };
    };

    std::size_t planetCount( GalaxySize size );
    double      creditAmount( StartingCredits credits );
    MatchSetup  createMatchSetup( const MatchOptions& options );

} // namespace gm
