#pragma once

// library includes
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/MatchSave.hpp"

namespace gm
{

    // The game writes these two itself; the slots between them are the player's.
    inline constexpr int kAutosaveSlot  = 0;
    inline constexpr int kQuicksaveSlot = 6;
    inline constexpr int kSaveSlots     = 7; // Including both.

    struct SaveSlot
    {
        int                        mIndex{ 0 };
        std::optional<SaveSummary> mSummary; // None if the slot is empty or cannot be read.
        std::string                mError;   // Why it cannot be read.

        bool isEmpty() const
        {
            return !mSummary && mError.empty();
        }
    };

    // The folder with the player's saved games, one file per slot.
    class SaveFolder
    {
     public:
        SaveFolder() = default;
        explicit SaveFolder( std::filesystem::path directory );

        std::optional<SavedMatch> load( int slot, std::string& error ) const;
        // Replaces the slot's file only once the new one is completely written.
        bool                  save( int slot, const SavedMatch& match, std::string& error ) const;
        std::vector<SaveSlot> slots() const;

     private:
        std::filesystem::path pathOf( int slot ) const;

        std::filesystem::path mDirectory; // Empty if there is no place for saved games.
    };

} // namespace gm
