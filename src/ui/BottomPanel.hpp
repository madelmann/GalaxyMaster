#pragma once

// library includes
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

// project includes
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/TradeWindow.hpp"
#include "world/Types.hpp"

namespace gm
{

    enum class InterfaceAction
    {
        BuildShip,
        PlaceBuilding,
        CancelConstruction,
        Demolish,
        Repair,
        ToggleResearch,
        SelectResearch,
        ToggleTrade,
        ChangeTradeAmount,
        ChangeTradeReceiver,
        ShowPurchases,
        ShowOffers,
        ChangeTradeOffer,
        ChangeTradePrice,
        ChangeResearchAmount,
        ChangeResearchOffer,
        ChangeResearchPrice,
        TurnTradePage,
        ToggleDiplomacy,
        ChooseAttitude,
        ChangePeaceCredits,
        OfferPeace,
        AcceptPeace,
        DeclinePeace,
        DismissNotice,
        OpenMenu, // Pauses the match.
    };

    enum class InterfaceMode
    {
        None,
        Demolish,
        Repair,    // Clicks on damaged buildings start or stop their repair.
        Research,  // The research window is open.
        Trade,     // The trade window is open.
        Diplomacy, // The diplomacy window is open.
    };

    // What the selected building can construct.
    enum class ConstructionMenu
    {
        None,
        Buildings, // Command centre.
        Ships,     // Small or large Starport.
    };

    // Columns of the trade window, relative to its left edge, and the space above and
    // below its rows.
    inline constexpr float kTradeWidth         = 740.0F;
    inline constexpr float kTradeReceiverX     = 246.0F;
    inline constexpr float kTradeReceiverWidth = 132.0F;
    inline constexpr float kTradeAmountX       = 396.0F;
    inline constexpr float kTradeAmountWidth   = 84.0F;
    inline constexpr float kTradePriceX        = 498.0F;
    inline constexpr float kTradePriceWidth    = 84.0F;
    inline constexpr float kTradeStateX        = 600.0F;
    inline constexpr float kTradePageX         = 214.0F; // Buttons and number of the page.
    inline constexpr float kTradePageWidth     = 116.0F;
    inline constexpr float kTradeHeader        = 48.0F;
    inline constexpr float kTradeFooter        = 42.0F;
    inline constexpr float kWindowRowSpacing   = 42.0F;

    // The same for the diplomacy window.
    inline constexpr float kDiplomacyWidth       = 660.0F;
    inline constexpr float kDiplomacyStandingX   = 244.0F;
    inline constexpr float kDiplomacyButtonsX    = 376.0F;
    inline constexpr float kDiplomacyCreditWidth = 118.0F; // Amount of a peace offer with its buttons.
    inline constexpr float kDiplomacyHeader      = 48.0F;
    inline constexpr float kDiplomacyFooter      = 42.0F;

    struct UiRect
    {
        float mX{ 0.0F };
        float mY{ 0.0F };
        float mWidth{ 0.0F };
        float mHeight{ 0.0F };

        bool operator==( const UiRect& ) const = default;
    };

    struct InterfaceButton
    {
        InterfaceAction             mAction;
        UiRect                      mRect;
        std::optional<BuildingType> mBuildingType{};
        std::optional<Technology>   mTechnology{};
        std::uint32_t               mOrderId{ 0 }; // Building or ship order to cancel.
        std::optional<ShipType>     mShipType{};
        std::uint32_t               mPlanetId{ 0 };  // Trading partner.
        int                         mDirection{ 0 }; // -1 or 1 for a step back or forth.
        std::uint32_t               mFactionId{ 0 }; // Whom a diplomatic action or a trade concerns.
        Attitude                    mAttitude{ Attitude::Neutral };
        std::uint32_t               mNoticeId{ 0 };

        bool operator==( const InterfaceButton& ) const = default;
    };

    struct DemolitionTarget
    {
        std::uint32_t mBuildingId{ 0 };
        BuildingType  mType{ BuildingType::CommandCenter };
    };

    // An own building under the pointer while choosing what to repair.
    struct RepairTarget
    {
        std::uint32_t mBuildingId{ 0 };
        BuildingType  mType{ BuildingType::CommandCenter };
        double        mDamage{ 0.0 };
        bool          mIsRepaired{ false };
    };

    enum class AttackPermission
    {
        Granted,
        NeedsControl, // The attack would start a war.
        AtPeace,      // War has to be declared first.
    };

    // A building that the selected warships could attack.
    struct AttackTarget
    {
        BuildingType     mType{ BuildingType::CommandCenter };
        AttackPermission mPermission{ AttackPermission::Granted };
    };

    // Corners of the box that is dragged to select ships, in world coordinates.
    struct SelectionBox
    {
        Vec2 mStart;
        Vec2 mEnd;
        bool mExtendsSelection{ false };
    };

    struct InterfaceState
    {
        InterfaceMode                  mMode{ InterfaceMode::None };
        std::optional<BuildingType>    mBuildingPlacementType;
        std::optional<InterfaceButton> mHoveredButton;
        // Unfinished building under the pointer that a right click would cancel.
        std::optional<BuildingType> mCancellableBuilding;
        // Rival building under the pointer while warships are selected.
        std::optional<AttackTarget> mAttackTarget;
        // Building under the pointer while demolishing.
        std::optional<DemolitionTarget> mDemolitionTarget;
        std::optional<RepairTarget>     mRepairTarget;
        std::uint32_t                   mScrappableShipId{ 0 }; // Own ship under the pointer meanwhile; 0 for none.
        std::uint32_t                   mSelectedPlanetId{ 0 }; // 0 means no selection.
        // Own building on the selected planet; 0 means the planet itself.
        std::uint32_t              mSelectedBuildingId{ 0 };
        ConstructionMenu           mConstructionMenu{ ConstructionMenu::None };
        std::vector<std::uint32_t> mSelectedShipIds;
        // Set while the left button is held after a click on the world.
        std::optional<SelectionBox> mSelectionBox;
        // The faction on which a second click would declare war; 0 for none.
        std::uint32_t                             mConfirmingWarWithId{ 0 };
        std::unordered_map<std::uint32_t, double> mPeaceCredits;           // For the next offer, by faction.
        bool                                      mSellsIndustry{ false }; // The page of the trade window.
        std::size_t                               mTradePage{ 0 };
        std::optional<TradeRow>                   mFirstTradeRow; // Shown before all others.
    };

    // What the panel has to make room for.
    struct PanelContent
    {
        InterfaceMode              mMode{ InterfaceMode::None };
        ConstructionMenu           mConstructionMenu{ ConstructionMenu::None };
        std::vector<BuildingType>  mBuildingTypes{};        // What the selected Command Centre constructs.
        std::vector<ShipType>      mShipTypes{};            // What the selected Starport builds.
        std::vector<std::uint32_t> mOrderIds{};             // The queue to show, which may be empty.
        bool                       mSellsIndustry{ false }; // The trade window shows offers instead of purchases.
        std::vector<TradeRow>      mTradeRows{};
        std::size_t                mTradePage{ 0 };       // Of those that do not fit at once.
        bool                       mOffersTrade{ false }; // The selected planet is a trading partner.
        std::vector<DiplomacyRow>  mDiplomacyRows{};
        bool                       mOffersDiplomacy{ false }; // The player has met the selected planet's owner.
        std::vector<Notice>        mNotices{};
        double                     mMinimapAspect{ 0.0 }; // Width to height ratio of the galaxy; 0 hides the minimap.
    };

    // Geometry and hit-testing of the top bar, bottom panel, and the window and
    // messages above them.
    class BottomPanel
    {
     public:
        // --- Geometry ---
        const std::vector<InterfaceButton>& buttons() const
        {
            return mButtons;
        }
        // The free part of the panel's title bar, for hints and descriptions.
        const UiRect& detailsRect() const
        {
            return mDetailsRect;
        }
        void layout( int screenWidth, int screenHeight, const PanelContent& content );
        // Empty while the minimap is hidden.
        const UiRect& minimapRect() const
        {
            return mMinimapRect;
        }
        // One for each message in the content that there is room for.
        const std::vector<UiRect>& noticeRects() const
        {
            return mNoticeRects;
        }
        const UiRect& panelRect() const
        {
            return mPanelRect;
        }
        const UiRect& topBarRect() const
        {
            return mTopBarRect;
        }
        // The page of the trade window that is shown; the last one if the wanted one does
        // not exist.
        std::size_t tradePage() const
        {
            return mTradePage;
        }
        std::size_t tradePageCount() const
        {
            return mTradePageCount;
        }
        // The research, trade or diplomacy window; empty while none is open.
        const UiRect& windowRect() const
        {
            return mWindowRect;
        }

        // --- Hit-testing ---
        bool                           containsPoint( float screenX, float screenY ) const;
        std::optional<InterfaceButton> hitTest( float screenX, float screenY ) const;
        // Above, below or just beside a button of the top bar.
        bool isInTopButtonColumn( float screenX ) const;
        bool minimapContains( float screenX, float screenY ) const;
        bool windowContains( float screenX, float screenY ) const;

     private:
        void layoutDiplomacyWindow( const std::vector<DiplomacyRow>& rows );
        void layoutNotices( const std::vector<Notice>& notices );
        void layoutResearchWindow();
        void layoutTradeWindow( const PanelContent& content );

        std::vector<InterfaceButton> mButtons;
        UiRect                       mDetailsRect{};
        UiRect                       mMinimapRect{};
        std::vector<UiRect>          mNoticeRects;
        UiRect                       mPanelRect{};
        UiRect                       mTopBarRect{};
        std::size_t                  mTradePage{ 0 };
        std::size_t                  mTradePageCount{ 1 };
        UiRect                       mWindowRect{};
    };

} // namespace gm
