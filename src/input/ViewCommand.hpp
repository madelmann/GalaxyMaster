#pragma once

// library includes
#include <cstdint>
#include <variant>

// project includes
#include "world/Types.hpp"

namespace gm
{

    // Commands that only affect this player's window: camera, selection and
    // interface. They never change the match; see core/GameCommand.hpp for those.

    struct OpenStartScreen
    {
    };
    struct ResetCamera
    {
    };
    // Moves the camera to a point of the minimap, from (0, 0) in its upper left corner
    // to (1, 1) in its lower right one.
    struct CenterCamera
    {
        Vec2 mMapShare;
    };
    // Sends the selected ships to a point of the minimap, given like for CenterCamera.
    struct SendShipsToMinimap
    {
        Vec2 mMapShare;
    };
    // Selects one of the player's planets and moves the camera there.
    struct CyclePlanets
    {
        int mDirection{ 1 }; // 1 for the next one, -1 for the previous one.
    };
    // Replaces the match with the quicksave. While it can still be won, this has to be
    // ordered twice.
    struct QuickLoad
    {
    };
    // Overwrites the quicksave with the running match.
    struct QuickSave
    {
    };
    // Selects the ships stored for this digit and moves the camera there.
    struct RecallGroup
    {
        std::size_t mDigit{ 0 };
    };
    // Stores the selected ships for this digit.
    struct StoreGroup
    {
        std::size_t mDigit{ 0 };
    };
    // Only has an effect in debug mode.
    struct SetGameSpeed
    {
        int mSpeed{ 1 };
    };
    struct CancelAction
    {
    };
    struct ToggleRepair
    {
    };
    struct ToggleDemolition
    {
    };
    struct ToggleResearchWindow
    {
    };
    struct ToggleTradeWindow
    {
    };
    struct ToggleDiplomacyWindow
    {
    };
    // Chooses an attitude towards a faction. One that leads to war has to be chosen twice.
    struct ChooseAttitude
    {
        std::uint32_t mFactionId{ 0 };
        Attitude      mAttitude{ Attitude::Neutral };
    };
    // Changes the credits that the next peace offer to a faction gives or demands.
    struct AdjustPeaceCredits
    {
        std::uint32_t mFactionId{ 0 };
        int           mDirection{ 0 };
    };
    struct ProposePeace
    {
        std::uint32_t mFactionId{ 0 };
    };
    struct DismissNotice
    {
        std::uint32_t mNoticeId{ 0 };
    };
    // Changes the route from a trading partner by steps of the amount or by going
    // through the own planets that could receive it.
    struct AdjustTrade
    {
        std::uint32_t mSellerPlanetId{ 0 };
        int           mAmountSteps{ 0 };
        int           mReceiverSteps{ 0 };
    };
    // Changes what an own planet offers for sale.
    struct AdjustOffer
    {
        std::uint32_t mPlanetId{ 0 };
        int           mSteps{ 0 };
    };
    // Changes the price of an own planet's industry.
    struct AdjustPrice
    {
        std::uint32_t mPlanetId{ 0 };
        int           mSteps{ 0 };
    };
    // The same for the research bought from a faction, and for what the player offers.
    struct AdjustResearchTrade
    {
        std::uint32_t mSellerFactionId{ 0 };
        int           mSteps{ 0 };
    };
    struct AdjustResearchOffer
    {
        int mSteps{ 0 };
    };
    struct AdjustResearchPrice
    {
        int mSteps{ 0 };
    };
    struct ShowTradePage
    {
        bool mSells{ false }; // Selling instead of buying.
    };
    struct TurnTradePage
    {
        int mDirection{ 0 };
    };
    struct ToggleBuildingPlacement
    {
        BuildingType mBuildingType{ BuildingType::CommandCenter };
    };
    struct PanCamera
    {
        Vec2 mDirection;
    };
    struct ZoomCameraContinuous
    {
        Vec2   mAnchor;
        double mFactor;
    };
    struct ZoomCameraStepped
    {
        Vec2 mAnchor;
        int  mDirection;
    };
    // Left click on the world: select a ship, a building or, failing that, a planet.
    struct SelectAt
    {
        Vec2 mWorldPosition;
        bool mExtendsSelection{ false }; // Adds ships, or removes them if they are selected.
    };
    // The box that starts with a left click on the world follows the pointer and
    // selects the ships inside when the button is released.
    struct DragSelectionBox
    {
        Vec2 mWorldPosition;
    };
    struct FinishSelectionBox
    {
    };
    // Right click on the world: issues the game command that fits what is there.
    struct ContextClick
    {
        Vec2 mWorldPosition;
        bool mForcesAttack{ false }; // Also attacks factions that are not at war with the player.
    };

    using ViewCommand = std::variant<OpenStartScreen, ResetCamera, CenterCamera, CyclePlanets, QuickLoad, QuickSave, RecallGroup,
                                     StoreGroup, CancelAction, ToggleDemolition, ToggleRepair, ToggleResearchWindow, ToggleTradeWindow,
                                     ToggleDiplomacyWindow, ChooseAttitude, AdjustPeaceCredits, ProposePeace, DismissNotice, AdjustTrade,
                                     AdjustOffer, AdjustPrice, AdjustResearchTrade, AdjustResearchOffer, AdjustResearchPrice, ShowTradePage,
                                     TurnTradePage, ToggleBuildingPlacement, PanCamera, ZoomCameraContinuous, ZoomCameraStepped, SelectAt,
                                     DragSelectionBox, FinishSelectionBox, ContextClick, SetGameSpeed, SendShipsToMinimap>;

} // namespace gm
