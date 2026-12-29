#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

// project includes
#include "ai/NeutralAI.hpp"
#include "core/WorldState.hpp"

// Turns a running match into the bytes of a saved game and back. Only single player
// matches are saved.
namespace gm
{

    // Has to grow with every change to the saved data, see MatchSave.cpp. All versions from
    // kOldestSaveVersion on are compatible: what an older file lacks keeps its default.
    //   9: difficulty of the computer players (before: Normal)
    //  10: repairs of buildings on their owner's order (before: none)
    //  11: Enhanced Radar among the technologies
    inline constexpr std::uint32_t kOldestSaveVersion = 8;
    inline constexpr std::uint32_t kSaveVersion       = 11;

    // What the list of saved games shows.
    struct SaveSummary
    {
        PlanetType    mHomeworldType{ PlanetType::Thea };
        std::uint32_t mOpponents{ 0 }; // Still in the match, without neutral factions.
        std::uint32_t mPlanets{ 0 };   // Owned by the player.
        double        mElapsedSeconds{ 0.0 };
        std::int64_t  mSavedAt{ 0 }; // Seconds since 1970 in UTC.
    };

    struct SavedMatch
    {
        SaveSummary            mSummary;
        WorldState             mWorld;
        std::vector<NeutralAI> mNeutralAIs;
        Vec2                   mCameraCenter{};
        int                    mZoomLevel{ 0 }; // Index into Camera::mZoomLevels.
    };

    // Returns nothing and sets the error if the bytes are not a complete, valid match.
    std::optional<SavedMatch>  decodeMatch( std::span<const std::uint8_t> bytes, std::string& error );
    std::optional<SaveSummary> decodeSummary( std::span<const std::uint8_t> bytes, std::string& error );
    // Writing an older version leaves out what it does not know. The version has to be compatible.
    std::vector<std::uint8_t> encodeMatch( SavedMatch match, std::uint32_t version = kSaveVersion );
    SaveSummary               summarize( const WorldState& world, std::int64_t savedAt );

} // namespace gm
