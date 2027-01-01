#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "ai/AIProfile.hpp"
#include "ai/Difficulty.hpp"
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

    // How long neutral planets wait between their later buildings: from slow to
    // ridiculously slow.
    inline constexpr double kFastestDevelopmentSeconds = 240.0;
    inline constexpr double kSlowestDevelopmentSeconds = 1200.0;

    // What the player chooses on the start screen.
    struct MatchOptions
    {
        PlanetType      mHomeworldType{ PlanetType::Thea };
        int             mOpponents{ 1 };
        GalaxySize      mGalaxySize{ GalaxySize::Medium };
        StartingCredits mStartingCredits{ StartingCredits::Normal };
        std::uint32_t   mGalaxySeed{ 1 };
        // How all opponents play. By default they differ, depending on the seed.
        std::optional<AIProfile> mOpponentProfile{};
        Difficulty               mDifficulty{ Difficulty::Normal };

        bool operator==( const MatchOptions& ) const = default;
    };

    struct MatchFactionSetup
    {
        std::uint32_t mId{ 0 };
        std::string   mName;
        Species       mSpecies;
        std::uint32_t mHomeworldId{ 0 }; // 0 picks the planet farthest from other homeworlds.
        ResourceStock mStartingResources;
        bool          mControlledByAI{ false };
        AIProfile     mProfile{ AIProfile::Conqueror }; // If controlled by an AI.
        double        mAggression{ 0.0 };               // From 0 to 1; decides how the AI treats others.
        double        mDevelopmentSeconds{ 0.0 };       // Between the later buildings of a neutral planet.
        Difficulty    mDifficulty{ Difficulty::Normal };
        bool          mIsNeutral{ false }; // Keeps its planet as it is and takes its species from it.
    };

    struct MatchSetup
    {
        GalaxyGenerationConfig         mGalaxy;
        std::vector<MatchFactionSetup> mFactions;
        std::uint32_t                  mLocalFactionId{ 0 };
    };

    int         neutralPlanetCount( GalaxySize size );
    std::size_t planetCount( GalaxySize size );
    double      creditAmount( StartingCredits credits );
    MatchSetup  createMatchSetup( const MatchOptions& options );

} // namespace gm
