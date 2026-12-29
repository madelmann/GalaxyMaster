#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <vector>

// project includes
#include "world/Types.hpp"

namespace gm
{

    enum class InterfaceAction
    {
        BuildShip,
        PlaceBuilding,
        CancelConstruction,
        Demolish,
        ToggleResearch,
        SelectResearch,
    };

    enum class InterfaceMode
    {
        None,
        Demolish,
        Research, // The research window is open.
    };

    // What the selected building can construct.
    enum class ConstructionMenu
    {
        None,
        Buildings, // Command centre.
        Ships,     // Starport.
    };

    struct UiRect
    {
        float mX{ 0.0F };
        float mY{ 0.0F };
        float mWidth{ 0.0F };
        float mHeight{ 0.0F };
    };

    struct InterfaceButton
    {
        InterfaceAction             mAction;
        UiRect                      mRect;
        std::optional<BuildingType> mBuildingType{};
        std::optional<Technology>   mTechnology{};
        std::uint32_t               mOrderId{ 0 }; // Building or ship order to cancel.
        std::optional<ShipType>     mShipType{};
    };

    struct DemolitionTarget
    {
        std::uint32_t mBuildingId{ 0 };
        BuildingType  mType{ BuildingType::CommandCenter };
    };

    // Corners of the box that is dragged to select ships, in world coordinates.
    struct SelectionBox
    {
        Vec2 mStart;
        Vec2 mEnd;
    };

    struct InterfaceState
    {
        InterfaceMode                  mMode{ InterfaceMode::None };
        std::optional<BuildingType>    mBuildingPlacementType;
        std::optional<InterfaceButton> mHoveredButton;
        // Unfinished building under the pointer that a right click would cancel.
        std::optional<BuildingType> mCancellableBuilding;
        // Building under the pointer while demolishing.
        std::optional<DemolitionTarget> mDemolitionTarget;
        std::uint32_t                   mScrappableShipId{ 0 }; // Own ship under the pointer meanwhile; 0 for none.
        std::uint32_t                   mSelectedPlanetId{ 0 }; // 0 means no selection.
        // Own building on the selected planet; 0 means the planet itself.
        std::uint32_t              mSelectedBuildingId{ 0 };
        ConstructionMenu           mConstructionMenu{ ConstructionMenu::None };
        std::vector<std::uint32_t> mSelectedShipIds;
        // Set while the left button is held after a click on the world.
        std::optional<SelectionBox> mSelectionBox;
    };

    // Geometry and hit-testing of the top bar, bottom panel and research window.
    class BottomPanel
    {
     public:
        // --- Geometry ---
        const std::vector<InterfaceButton>& buttons() const
        {
            return mButtons;
        }
        // The orders are the queue to show, which may be empty. The
        // minimap has the galaxy's width to height ratio; 0 hides it.
        void layout( int screenWidth, int screenHeight, const std::vector<std::uint32_t>& orderIds, bool researchOpen,
                     ConstructionMenu constructionMenu, double minimapAspect = 0.0 );
        // Empty while the minimap is hidden.
        const UiRect& minimapRect() const
        {
            return mMinimapRect;
        }
        const UiRect& panelRect() const
        {
            return mPanelRect;
        }
        // Empty while the window is closed.
        const UiRect& researchRect() const
        {
            return mResearchRect;
        }
        const UiRect& topBarRect() const
        {
            return mTopBarRect;
        }

        // --- Hit-testing ---
        bool                           containsPoint( float screenX, float screenY ) const;
        std::optional<InterfaceButton> hitTest( float screenX, float screenY ) const;
        bool                           minimapContains( float screenX, float screenY ) const;
        bool                           researchWindowContains( float screenX, float screenY ) const;

     private:
        std::vector<InterfaceButton> mButtons;
        UiRect                       mMinimapRect{};
        UiRect                       mPanelRect{};
        UiRect                       mResearchRect{};
        UiRect                       mTopBarRect{};
    };

} // namespace gm
