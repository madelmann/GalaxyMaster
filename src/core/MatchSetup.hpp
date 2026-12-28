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
        PlanetType      mHomeworldType{ PlanetType::Thea };
        int             mOpponents{ 1 };
        GalaxySize      mGalaxySize{ GalaxySize::Medium };
        StartingCredits mStartingCredits{ StartingCredits::Normal };
        std::uint32_t   mGalaxySeed{ 1 };
    };

    struct MatchFactionSetup
    {
        std::uint32_t mId{ 0 };
        std::string   mName;
        Species       mSpecies;
        std::uint32_t mHomeworldId{ 0 }; // 0 picks the planet farthest from other homeworlds.
        ResourceStock mStartingResources;
        bool          mControlledByAI{ false };
    };

    struct MatchSetup
    {
        GalaxyGenerationConfig         mGalaxy;
        std::vector<MatchFactionSetup> mFactions;
        std::uint32_t                  mLocalFactionId{ 0 };
        bool                           mRevealGalaxyToLocalFaction{ true };
    };

    std::size_t planetCount( GalaxySize size );
    double      creditAmount( StartingCredits credits );
    MatchSetup  createMatchSetup( const MatchOptions& options );

} // namespace gm
