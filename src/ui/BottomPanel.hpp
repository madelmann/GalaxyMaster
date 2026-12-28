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
        Colonize,
        PlaceBuilding,
        CancelConstruction,
        Demolish,
        ToggleResearch,
        SelectResearch,
    };

    enum class InterfaceMode
    {
        None,
        Colonize,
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
        float x{ 0.0F };
        float y{ 0.0F };
        float width{ 0.0F };
        float height{ 0.0F };
    };

    struct InterfaceButton
    {
        InterfaceAction             action;
        UiRect                      rect;
        std::optional<BuildingType> buildingType{};
        std::optional<Technology>   technology{};
        std::uint32_t               orderId{ 0 }; // Construction order to cancel.
    };

    struct DemolitionTarget
    {
        std::uint32_t buildingId{ 0 };
        BuildingType  type{ BuildingType::CommandCenter };
    };

    struct InterfaceState
    {
        InterfaceMode                  mode{ InterfaceMode::None };
        std::optional<BuildingType>    buildingPlacementType;
        std::optional<InterfaceButton> hoveredButton;
        // Unfinished building under the pointer that a right click would cancel.
        std::optional<BuildingType> cancellableBuilding;
        // Building under the pointer while demolishing.
        std::optional<DemolitionTarget> demolitionTarget;
        std::uint32_t                   selectedPlanetId{ 0 }; // 0 means no selection.
        // Own building on the selected planet; 0 means the planet itself.
        std::uint32_t              selectedBuildingId{ 0 };
        ConstructionMenu           constructionMenu{ ConstructionMenu::None };
        std::vector<std::uint32_t> selectedShipIds;
    };

    // Geometry and hit-testing of the top bar, bottom panel and research window.
    class BottomPanel
    {
     public:
        // The queue is the selected planet's, or null if there is none to show.
        void layout( int screenWidth, int screenHeight, const std::vector<ConstructionOrder>* queue, bool researchOpen,
                     ConstructionMenu constructionMenu );
        bool containsPoint( float screenX, float screenY ) const;
        bool researchWindowContains( float screenX, float screenY ) const;
        std::optional<InterfaceButton> hitTest( float screenX, float screenY ) const;

        const UiRect& topBarRect() const
        {
            return topBarRect_;
        }
        const UiRect& panelRect() const
        {
            return panelRect_;
        }
        // Empty while the window is closed.
        const UiRect& researchRect() const
        {
            return researchRect_;
        }
        const std::vector<InterfaceButton>& buttons() const
        {
            return buttons_;
        }

     private:
        UiRect                       topBarRect_{};
        UiRect                       panelRect_{};
        UiRect                       researchRect_{};
        std::vector<InterfaceButton> buttons_;
    };

} // namespace gm
