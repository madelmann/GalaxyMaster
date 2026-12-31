#pragma once

// library includes
#include <optional>
#include <string>
#include <vector>

// project includes
#include "core/SaveFolder.hpp"
#include "ui/BottomPanel.hpp"

namespace gm
{

    enum class SaveScreenMode
    {
        Load,
        Save,
    };

    struct SaveSlotRow
    {
        int    mSlot{ 0 };
        UiRect mRect;
    };

    struct SaveScreenState
    {
        SaveScreenMode        mMode{ SaveScreenMode::Load };
        std::vector<SaveSlot> mSlots;
        std::optional<int>    mHoveredSlot;
        bool                  mBackHovered{ false };
        // Overwriting a slot or leaving a running match needs a second click on the slot.
        std::optional<int> mConfirmingSlot;
        std::string        mMessage;
        bool               mIsError{ false };
    };

    // Whether a click on the slot does anything: the autosave and the quicksave are
    // not written here, and only readable slots can be loaded.
    bool canChoose( SaveScreenMode mode, const SaveSlot& slot );
    // What is saved there, without the date.
    std::string slotDescription( const SaveSlot& slot );
    std::string slotName( int slot );

    // Geometry and hit-testing of the list of saved games.
    class SaveScreen
    {
     public:
        const UiRect& backRect() const
        {
            return mBackRect;
        }
        bool                            isOnBack( float screenX, float screenY ) const;
        void                            layout( int screenWidth, int screenHeight );
        const std::vector<SaveSlotRow>& rows() const
        {
            return mRows;
        }
        std::optional<int> slotAt( float screenX, float screenY ) const;
        const UiRect&      windowRect() const
        {
            return mWindowRect;
        }

     private:
        UiRect                   mBackRect{};
        std::vector<SaveSlotRow> mRows;
        UiRect                   mWindowRect{};
    };

} // namespace gm
