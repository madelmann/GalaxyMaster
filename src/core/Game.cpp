// library includes
#include <algorithm>
#include <chrono>
#include <cmath>
#include <optional>
#include <random>
#include <utility>
#include <variant>

// project includes
#include "core/Diplomacy.hpp"
#include "core/Game.hpp"
#include "core/Trade.hpp"
#include "render/Explosions.hpp"
#include "ui/BuildMenu.hpp"
#include "ui/DiplomacyWindow.hpp"
#include "ui/NoticeLog.hpp"
#include "ui/TradeWindow.hpp"
#include "ui/ViewLimits.hpp"
#include "world/Buildings.hpp"
#include "world/Exploration.hpp"
#include "world/Ships.hpp"
#include "world/Technologies.hpp"

namespace gm
{

    namespace
    {
        constexpr double kFixedSimulationStep = 1.0 / 60.0;

        std::uint32_t randomSeed()
        {
            std::random_device device;
            return device() % kMaxGalaxySeed + 1;
        }

        // Where a planet is shown first: its command centre, which can be far from the middle.
        Vec2 settlementPosition( const WorldState& world, const Planet& planet )
        {
            const BuildingInstance* centre = world.findBuildingOfType( planet.mId, BuildingType::CommandCenter );
            return centre ? WorldRules::buildingPosition( world, planet, *centre ) : planet.mPosition;
        }

    } // namespace

    void Game::activate( const OptionsButton& button, const std::vector<OptionsRow>& rows )
    {
        mOptionsState.mKeyChoice = std::nullopt;
        mOptionsState.mMessage.clear();
        switch( button.mAction )
        {
            case OptionsAction::ShowTab:
                mOptionsState.mTab      = button.mTab;
                mOptionsState.mFirstRow = 0;
                break;
            case OptionsAction::Step: stepSetting( mSettings, *rows[ button.mRow ].mSetting, button.mDirection ); break;
            case OptionsAction::ChangeKey: mOptionsState.mKeyChoice = KeyChoice{ *rows[ button.mRow ].mKeyAction, button.mSlot }; break;
            case OptionsAction::Defaults: resetTab( mSettings, mDefaultSettings, mOptionsState.mTab ); break;
            case OptionsAction::Okay: mScreen = Screen::Start; break;
            // These follow the pointer while the button is held.
            case OptionsAction::MoveSlider:
            case OptionsAction::Scroll: break;
        }
    }

    void Game::activate( const StartButton& button )
    {
        mStartState.mError.clear();
        const bool isConfirmed = mStartState.mConfirming == button.mAction;
        // A match that has already been won or lost can be left without asking.
        if( button.mAction == StartAction::NewMatch && mStartState.mMatchRunning && mShownResult == MatchResult::Open && !isConfirmed )
        {
            mStartState.mConfirming = button.mAction;
            return;
        }
        if( button.mAction == StartAction::Quit && !isConfirmed && !autosave() )
        {
            mStartState.mConfirming = button.mAction;
            mStartState.mError      = "The match could not be saved. Click again to quit anyway.";
            return;
        }
        mStartState.mConfirming = std::nullopt;

        switch( button.mAction )
        {
            case StartAction::ChangeOption: changeOption( mStartState.mOptions, button.mOption, button.mDirection ); break;
            case StartAction::RandomSeed: mStartState.mOptions.mGalaxySeed = randomSeed(); break;
            case StartAction::ContinueMatch: mScreen = Screen::Match; break;
            case StartAction::NewMatch: startMatch(); break;
            case StartAction::Quit: mRunning = false; break;
            case StartAction::SaveMatch: openSaveScreen( SaveScreenMode::Save ); break;
            case StartAction::LoadMatch: openSaveScreen( SaveScreenMode::Load ); break;
            case StartAction::Options: openOptionsScreen(); break;
            case StartAction::Multiplayer: break;
        }
    }

    void Game::applySettings()
    {
        mPlatform.setFullscreen( mSettings.mFullscreen );
        mPlatform.setWantedScale( mSettings.mInterfaceScale );
        mRenderer.setVerticalSync( mSettings.mVerticalSync );
        if( mStartState.mMatchRunning )
            mWorld.localFaction().mShortcuts = mSettings.activeShortcuts();

        Camera&                     camera = mPresentation.mCamera;
        const std::array<double, 3> levels = cameraZoomLevels( mSettings.mZoomLevel2TilePixels, mSettings.mZoomLevel3PlanetPixels );
        if( camera.mZoomMode == mSettings.mZoomMode && camera.mZoomLevels == levels )
            return;
        // Stay at the same level, which may have another zoom now.
        camera.mTargetZoomLevel   = camera.nearestZoomLevel();
        camera.mZoomMode          = mSettings.mZoomMode;
        camera.mZoomLevels        = levels;
        camera.mZoom              = levels[ static_cast<std::size_t>( camera.mTargetZoomLevel ) ];
        camera.mZoomTransitioning = false;
    }

    std::optional<GameCommand> Game::attackAt( const Vec2& worldPosition, bool forced ) const
    {
        if( !hasSelectedWarship() )
            return std::nullopt;
        // A plain click must not start a war.
        const auto mayAttack = [ & ]( std::uint32_t factionId ) {
            return forced ? diplomacy::canAttack( mWorld, mWorld.mLocalFactionId, factionId )
                          : diplomacy::isAtWar( mWorld, mWorld.mLocalFactionId, factionId );
        };
        const std::vector<std::uint32_t>& selected = mInterface.mSelectedShipIds;
        const ShipGroup                   rivals   = shipGroupAt( worldPosition, false );
        if( !rivals.mShips.empty() && mayAttack( rivals.mShips.front()->mFactionId ) )
            return AttackShip{ mWorld.mLocalFactionId, selected, rivals.mShips.front()->mId };
        const Planet* planet = selectablePlanetAt( worldPosition );
        if( planet && mayAttack( planet->mOwnerFactionId ) )
        {
            if( !mPresentation.mCamera.allowsBuildingPlacement() )
                return AttackPlanet{ mWorld.mLocalFactionId, selected, planet->mId };
            // Where buildings can be told apart, the player picks the target.
            if( const BuildingInstance* building = rivalBuildingAt( worldPosition ) )
                return AttackBuilding{ mWorld.mLocalFactionId, selected, planet->mId, building->mId };
        }
        return std::nullopt;
    }

    bool Game::autosave()
    {
        mAutosaveSeconds = 0.0;
        if( !mStartState.mMatchRunning || mWorld.resultFor( mWorld.mLocalFactionId ) != MatchResult::Open )
            return true;
        std::string error;
        const bool  succeeded = saveMatch( kAutosaveSlot, error );
        if( !succeeded )
            SDL_Log( "%s", error.c_str() );
        return succeeded;
    }

    void Game::chooseKey( const InputState& inputState )
    {
        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mRepeat || !mOptionsState.mKeyChoice )
                continue;
            const KeyChoice choice = *mOptionsState.mKeyChoice;
            if( keyEvent.mKey == NeutralKey::Escape )
            {
                mOptionsState.mKeyChoice = std::nullopt;
                mOptionsState.mMessage.clear();
                continue;
            }
            if( !canBind( keyEvent.mKey ) )
            {
                mOptionsState.mMessage = "This key cannot be used. Press another one.";
                continue;
            }
            const std::optional<KeyAction> previous = mSettings.mKeyBindings.bind( choice.mAction, choice.mSlot, keyEvent.mKey );
            mOptionsState.mKeyChoice                = std::nullopt;
            mOptionsState.mMessage = previous ? "The key no longer belongs to \"" + keyActionName( *previous ) + "\"." : "";
        }
    }

    void Game::chooseSlot( int slot )
    {
        const SaveSlot& chosen = mSaveState.mSlots[ static_cast<std::size_t>( slot ) ];
        if( !canChoose( mSaveState.mMode, chosen ) )
            return;
        mSaveState.mMessage.clear();
        const bool isSaving  = mSaveState.mMode == SaveScreenMode::Save;
        const bool losesData = isSaving ? !chosen.isEmpty() : mStartState.mMatchRunning && mShownResult == MatchResult::Open;
        if( losesData && mSaveState.mConfirmingSlot != slot )
        {
            mSaveState.mConfirmingSlot = slot;
            return;
        }
        mSaveState.mConfirmingSlot = std::nullopt;

        std::string error;
        const bool  succeeded = isSaving ? saveMatch( slot, error ) : loadMatch( slot, error );
        mSaveState.mIsError   = !succeeded;
        mSaveState.mMessage   = succeeded ? "Saved." : error;
        if( isSaving )
            mSaveState.mSlots = mSaveFolder.slots();
    }

    std::optional<ColonizePlanet> Game::colonizationAt( const Vec2& worldPosition ) const
    {
        const Planet* planet = selectablePlanetAt( worldPosition );
        if( !planet || !mWorldRules.canColonize( mWorld, mWorld.mLocalFactionId, planet->mId ) )
            return std::nullopt;
        // One ship is enough for a planet.
        for( const std::uint32_t shipId : mInterface.mSelectedShipIds )
        {
            const Ship* ship = mWorld.findShip( shipId );
            if( ship && ship->mType == ShipType::ColonyShip )
                return ColonizePlanet{ mWorld.mLocalFactionId, shipId, planet->mId };
        }
        return std::nullopt;
    }

    CursorShape Game::cursorFor( const InputState& inputState, const PlacementPreview* placementPreview ) const
    {
        if( mInterface.mHoveredButton )
            return CursorShape::Active;

        const Vec2 scroll = edgeScrollDirection( mPresentation.mCamera, mBottomPanel, inputState );
        if( scroll.mY < 0.0 )
        {
            return scroll.mX < 0.0   ? CursorShape::ScrollNorthWest
                   : scroll.mX > 0.0 ? CursorShape::ScrollNorthEast
                                     : CursorShape::ScrollNorth;
        }
        if( scroll.mY > 0.0 )
        {
            return scroll.mX < 0.0   ? CursorShape::ScrollSouthWest
                   : scroll.mX > 0.0 ? CursorShape::ScrollSouthEast
                                     : CursorShape::ScrollSouth;
        }
        if( scroll.mX != 0.0 )
            return scroll.mX < 0.0 ? CursorShape::ScrollWest : CursorShape::ScrollEast;

        const Vec2& mouse = inputState.mMousePosition;
        if( mBottomPanel.minimapContains( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
            return mInterface.mSelectedShipIds.empty() ? CursorShape::Active : CursorShape::Move;
        if( mBottomPanel.containsPoint( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
            return CursorShape::Arrow;

        const bool canPlace = placementPreview && placementPreview->mCanPlace;
        if( mInterface.mBuildingPlacementType )
            return canPlace ? CursorShape::Build : CursorShape::Blocked;
        if( mInterface.mMode == InterfaceMode::Demolish )
        {
            const bool canDemolish = mInterface.mDemolitionTarget && mInterface.mDemolitionTarget->mType != BuildingType::CommandCenter;
            return canDemolish || mInterface.mScrappableShipId != 0 ? CursorShape::Demolish : CursorShape::Blocked;
        }

        if( mInterface.mMode == InterfaceMode::Repair )
            return mInterface.mRepairTarget && mInterface.mRepairTarget->mDamage > 0.0 ? CursorShape::Repair : CursorShape::Blocked;

        if( mInterface.mSelectionBox && mPresentation.mCamera.isDragged( mInterface.mSelectionBox->mStart, mInterface.mSelectionBox->mEnd ) )
            return CursorShape::Arrow;
        const Vec2 world = mPresentation.mCamera.screenToWorld( mouse );
        if( !shipGroupAt( world, true ).mShips.empty() )
            return CursorShape::Active;
        if( attackAt( world, inputState.mKeyControl ) )
            return CursorShape::Attack;
        if( !mInterface.mSelectedShipIds.empty() )
            return colonizationAt( world ) ? CursorShape::Colonize : CursorShape::Move;
        // On the surface only buildings stand out; the ground is everywhere.
        const bool selectable = mPresentation.mCamera.allowsBuildingPlacement()
                                ? WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) )
                                  || WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) )
                                : selectablePlanetAt( world ) != nullptr;
        return selectable ? CursorShape::Active : CursorShape::Arrow;
    }

    void Game::drawMatch( const PlacementPreview* placementPreview, const ResultView* result )
    {
        mRenderer.draw( { mWorld, mPresentation, mBottomPanel, mInterface, mNotices, mStoredGroups, placementPreview, result,
                          mSettings.mKeyBindings, mSettings.mShowsFrameRate ? std::optional( mFrameRate ) : std::nullopt } );
    }

    void Game::executeCommand( const AdjustOffer& command )
    {
        const std::optional<SetTradeOffer> offer = adjustedOffer( mWorld, mWorld.mLocalFactionId, command.mPlanetId, command.mSteps );
        if( offer )
            submit( *offer );
    }

    void Game::executeCommand( const AdjustPeaceCredits& command )
    {
        double& credits = mInterface.mPeaceCredits[ command.mFactionId ];
        credits         = steppedPeaceCredits( credits, command.mDirection );
    }

    void Game::executeCommand( const AdjustPrice& command )
    {
        if( const std::optional<SetTradeOffer> offer = adjustedPrice( mWorld, mWorld.mLocalFactionId, command.mPlanetId, command.mSteps ) )
            submit( *offer );
    }

    void Game::executeCommand( const AdjustResearchOffer& command )
    {
        if( const std::optional<SetResearchOffer> offer = adjustedResearchOffer( mWorld, mWorld.mLocalFactionId, command.mSteps ) )
            submit( *offer );
    }

    void Game::executeCommand( const AdjustResearchPrice& command )
    {
        if( const std::optional<SetResearchOffer> offer = adjustedResearchPrice( mWorld, mWorld.mLocalFactionId, command.mSteps ) )
            submit( *offer );
    }

    void Game::executeCommand( const AdjustResearchTrade& command )
    {
        const std::optional<SetResearchRoute> route = adjustedResearchTrade( mWorld, mWorld.mLocalFactionId, command.mSellerFactionId,
                                                                             command.mSteps );
        if( route )
            submit( *route );
    }

    void Game::executeCommand( const AdjustTrade& command )
    {
        const std::optional<SetTradeRoute> route = adjustedTrade( mWorld, mWorld.mLocalFactionId, command.mSellerPlanetId,
                                                                  command.mAmountSteps, command.mReceiverSteps );
        if( route )
            submit( *route );
    }

    void Game::executeCommand( const CancelAction& )
    {
        mInterface.mMode                  = InterfaceMode::None;
        mInterface.mBuildingPlacementType = std::nullopt;
    }

    void Game::executeCommand( const CenterCamera& command )
    {
        mPresentation.mCamera.mCenter = minimapPosition( command.mMapShare );
    }

    void Game::executeCommand( const ChooseAttitude& command )
    {
        if( command.mAttitude == Attitude::Hostile && mInterface.mConfirmingWarWithId != command.mFactionId )
        {
            mInterface.mConfirmingWarWithId = command.mFactionId;
            return;
        }
        mInterface.mConfirmingWarWithId = 0;
        submit( SetAttitude{ mWorld.mLocalFactionId, command.mFactionId, command.mAttitude } );
    }

    void Game::executeCommand( const ContextClick& command )
    {
        if( const std::optional<GameCommand> attack = attackAt( command.mWorldPosition, command.mForcesAttack ) )
        {
            submit( *attack );
            return;
        }
        if( !mInterface.mSelectedShipIds.empty() )
        {
            submit( MoveShips{ mWorld.mLocalFactionId, mInterface.mSelectedShipIds, command.mWorldPosition } );
            if( const std::optional<ColonizePlanet> colonization = colonizationAt( command.mWorldPosition ) )
            {
                submit( *colonization );
                // The ship is used up on arrival; its colony is shown next.
                mInterface.mSelectedPlanetId = colonization->mPlanetId;
            }
            return;
        }
        // Only cancel at zoom levels where the building can be clearly seen.
        if( mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId,
                                                                      pointedPosition( command.mWorldPosition ) );
            if( order )
            {
                submit( CancelConstruction{ mWorld.mLocalFactionId, order->mPlanetId, order->mId } );
            }
        }
    }

    void Game::executeCommand( const CyclePlanets& command )
    {
        const std::uint32_t planetId = nextOwnPlanet( mWorld, mWorld.mLocalFactionId, mInterface.mSelectedPlanetId, command.mDirection );
        const Planet*       planet   = mWorld.findPlanet( planetId );
        if( !planet )
            return;
        mPresentation.mCamera.mCenter  = settlementPosition( mWorld, *planet );
        mInterface.mSelectedPlanetId   = planetId;
        mInterface.mSelectedBuildingId = 0;
        mInterface.mSelectedShipIds.clear();
    }

    void Game::executeCommand( const DismissNotice& command )
    {
        const std::vector<Notice>& notices = mNoticeLog.notices();
        const auto                 it      = std::find_if( notices.begin(), notices.end(),
                                                           [ &command ]( const Notice& notice ) { return notice.mId == command.mNoticeId; } );
        if( it == notices.end() )
            return;
        const NoticeSubject       subject  = it->mSubject;
        const std::optional<Vec2> position = noticePosition( mWorld, mWorld.mLocalFactionId, *it );
        mNoticeLog.dismiss( command.mNoticeId );
        // Straight to the place where the player can react.
        if( position )
        {
            mPresentation.mCamera.mCenter = *position;
            return;
        }
        if( !isAboutTrade( subject.mTopic ) )
            return;
        executeCommand( ShowTradePage{ subject.mTopic != NoticeTopic::Purchase } );
        if( subject.mTopic == NoticeTopic::Purchase )
            mInterface.mFirstTradeRow = TradeRow{ subject.mFactionId, subject.mPlanetId };
        if( mInterface.mMode != InterfaceMode::Trade )
            toggleMode( InterfaceMode::Trade );
    }

    void Game::executeCommand( const DragSelectionBox& command )
    {
        if( mInterface.mSelectionBox )
            mInterface.mSelectionBox->mEnd = command.mWorldPosition;
    }

    void Game::executeCommand( const FinishSelectionBox& )
    {
        if( mInterface.mSelectionBox && mPresentation.mCamera.isDragged( mInterface.mSelectionBox->mStart, mInterface.mSelectionBox->mEnd ) )
            selectShipsIn( *mInterface.mSelectionBox );
        mInterface.mSelectionBox = std::nullopt;
    }

    void Game::executeCommand( const OpenStartScreen& )
    {
        mStartState.mConfirming = std::nullopt;
        mStartState.mError.clear();
        mInterface.mSelectionBox = std::nullopt;
        mScreen                  = Screen::Start;
    }

    void Game::executeCommand( const PanCamera& command )
    {
        mPresentation.mPendingPan.mX += command.mDirection.mX;
        mPresentation.mPendingPan.mY += command.mDirection.mY;
    }

    void Game::executeCommand( const ProposePeace& command )
    {
        submit( OfferPeace{ mWorld.mLocalFactionId, command.mFactionId, mInterface.mPeaceCredits[ command.mFactionId ] } );
    }

    void Game::executeCommand( const QuickLoad& )
    {
        const SaveSlot quicksave = mSaveFolder.slots()[ kQuicksaveSlot ];
        if( !quicksave.mSummary )
            mNoticeLog.reportLoading( quicksave.isEmpty() ? "There is no quicksave yet." : quicksave.mError );
        else if( mShownResult == MatchResult::Open && !mNoticeLog.isAskingToLoad() )
            mNoticeLog.askToLoad( std::string( keyName( mSettings.mKeyBindings.firstKey( KeyAction::QuickLoad ) ) ) );
        else
            mLoadsQuicksave = true;
    }

    void Game::executeCommand( const QuickSave& )
    {
        // Like the autosave, it never replaces a match that can still be won by a decided one.
        std::string error = "The match is already over.";
        if( mWorld.resultFor( mWorld.mLocalFactionId ) == MatchResult::Open )
            saveMatch( kQuicksaveSlot, error );
        mNoticeLog.reportSaving( error );
    }

    void Game::executeCommand( const RecallGroup& command )
    {
        const std::vector<std::uint32_t>& shipIds  = mStoredGroups.ships( command.mDigit );
        const std::optional<Vec2>         position = centralShipPosition( mWorld, shipIds );
        if( !position )
            return;
        executeCommand( CancelAction{} );
        mInterface.mSelectedShipIds    = shipIds;
        mInterface.mSelectedBuildingId = 0;
        mPresentation.mCamera.mCenter  = *position;
    }

    void Game::executeCommand( const ResetCamera& )
    {
        const Planet* homeworld       = mWorld.findPlanet( mWorld.localFaction().mHomeworldId );
        const bool    showsHome       = homeworld && farthestZoomLevel( mWorld, mWorld.mLocalFactionId ) != 0;
        mPresentation.mCamera.mCenter = showsHome ? settlementPosition( mWorld, *homeworld ) : Vec2{};
    }

    void Game::executeCommand( const SelectAt& command )
    {
        mInterface.mSelectionBox = SelectionBox{ command.mWorldPosition, command.mWorldPosition, command.mExtendsSelection };
        // Extending only concerns ships; missing them keeps the selection.
        if( selectShipAt( command.mWorldPosition, command.mExtendsSelection ) || command.mExtendsSelection )
            return;
        const Vec2 position = pointedPosition( command.mWorldPosition );
        selectPlanetAt( position );
        // Buildings can only be picked at zoom levels where they are clearly seen.
        if( !mPresentation.mCamera.allowsBuildingPlacement() )
            return;
        const BuildingInstance* building = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, position );
        if( building )
        {
            mInterface.mSelectedBuildingId = building->mId;
        }
        else if( const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, position ) )
        {
            mInterface.mSelectedBuildingId = order->mId;
        }
    }

    void Game::executeCommand( const SendShipsToMinimap& command )
    {
        // Only a move: the dots are too small to aim at, and a war must not start by accident.
        submit( MoveShips{ mWorld.mLocalFactionId, mInterface.mSelectedShipIds, minimapPosition( command.mMapShare ) } );
    }

    void Game::executeCommand( const SetGameSpeed& command )
    {
        if( mSettings.mIsDebugMode )
            mSettings.mGameSpeed = command.mSpeed;
    }

    void Game::executeCommand( const ShowTradePage& command )
    {
        mInterface.mFirstTradeRow = std::nullopt;
        mInterface.mSellsIndustry = command.mSells;
        mInterface.mTradePage     = 0;
    }

    void Game::executeCommand( const StoreGroup& command )
    {
        mStoredGroups.store( command.mDigit, mInterface.mSelectedShipIds );
    }

    void Game::executeCommand( const ToggleBuildingPlacement& command )
    {
        const BuildingDefinition* definition = buildingDefinition( command.mBuildingType );
        if( !definition || !isUnlocked( mWorld.localFaction(), *definition ) || !mPresentation.mCamera.allowsBuildingPlacement() )
            return;
        // Cancelling stays possible, but missing credits or a full queue blocks new buildings.
        if( mInterface.mBuildingPlacementType != command.mBuildingType
            && ( mWorld.localFaction().mResources.isExhausted()
                 || mWorld.localFaction().mResources.mCredits < WorldRules::orderPrice( mWorld.localFaction(), definition->mPrice )
                 || WorldRules::isBuildQueueFull( mWorld, mInterface.mSelectedPlanetId ) ) )
            return;
        if( mInterface.mBuildingPlacementType == command.mBuildingType )
        {
            mInterface.mMode                  = InterfaceMode::None;
            mInterface.mBuildingPlacementType = std::nullopt;
        }
        else
        {
            mInterface.mMode                  = InterfaceMode::None;
            mInterface.mBuildingPlacementType = command.mBuildingType;
        }
    }

    void Game::executeCommand( const ToggleDemolition& )
    {
        toggleMode( InterfaceMode::Demolish );
    }

    void Game::executeCommand( const ToggleDiplomacyWindow& )
    {
        toggleMode( InterfaceMode::Diplomacy );
    }

    void Game::executeCommand( const ToggleRepair& )
    {
        toggleMode( InterfaceMode::Repair );
    }

    void Game::executeCommand( const ToggleResearchWindow& )
    {
        toggleMode( InterfaceMode::Research );
    }

    void Game::executeCommand( const ToggleTradeWindow& )
    {
        executeCommand( ShowTradePage{ false } );
        toggleMode( InterfaceMode::Trade );
    }

    void Game::executeCommand( const TurnTradePage& command )
    {
        // The panel knows how many pages there are.
        const int last        = static_cast<int>( mBottomPanel.tradePageCount() ) - 1;
        const int page        = static_cast<int>( mBottomPanel.tradePage() ) + command.mDirection;
        mInterface.mTradePage = static_cast<std::size_t>( std::clamp( page, 0, last ) );
    }

    void Game::executeCommand( const ZoomCameraContinuous& command )
    {
        const Vec2   before   = mPresentation.mCamera.screenToWorld( command.mAnchor );
        const double farthest = mPresentation.mCamera.mZoomLevels[ static_cast<std::size_t>( mPresentation.mCamera.mFarthestZoomLevel ) ];
        mPresentation.mCamera.mZoom = std::clamp( mPresentation.mCamera.mZoom * command.mFactor, farthest,
                                                  mPresentation.mCamera.mZoomLevels.back() );
        const Vec2 after            = mPresentation.mCamera.screenToWorld( command.mAnchor );
        mPresentation.mCamera.mCenter += before - after;
        mPresentation.mCamera.mZoomTransitioning = false;
    }

    void Game::executeCommand( const ZoomCameraStepped& command )
    {
        if( mPresentation.mCamera.mZoomTransitioning )
        {
            const double zoomDistance = mPresentation.mCamera.mZoomTransitionTarget - mPresentation.mCamera.mZoomTransitionStart;
            const double progress     = zoomDistance == 0.0
                                        ? 1.0
                                        : ( mPresentation.mCamera.mZoom - mPresentation.mCamera.mZoomTransitionStart ) / zoomDistance;
            if( progress < 0.75 )
                return;
        }

        const int nextLevel = std::clamp( mPresentation.mCamera.mTargetZoomLevel + command.mDirection,
                                          mPresentation.mCamera.mFarthestZoomLevel,
                                          static_cast<int>( mPresentation.mCamera.mZoomLevels.size() ) - 1 );
        if( nextLevel == mPresentation.mCamera.mTargetZoomLevel )
            return;

        mPresentation.mCamera.mZoomAnchorScreen      = command.mAnchor;
        mPresentation.mCamera.mZoomTransitionStart   = mPresentation.mCamera.mZoom;
        mPresentation.mCamera.mZoomTransitionTarget  = mPresentation.mCamera.mZoomLevels[ static_cast<std::size_t>( nextLevel ) ];
        mPresentation.mCamera.mZoomTransitionElapsed = 0.0;
        mPresentation.mCamera.mZoomTransitioning     = true;
        mPresentation.mCamera.mTargetZoomLevel       = nextLevel;
    }

    bool Game::hasSelectedWarship() const
    {
        const std::vector<std::uint32_t>& selected = mInterface.mSelectedShipIds;
        return std::any_of( selected.begin(), selected.end(), [ & ]( std::uint32_t shipId ) {
            const Ship*           ship       = mWorld.findShip( shipId );
            const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
            return definition && definition->mWeaponRange > 0.0;
        } );
    }

    bool Game::initialize( const Settings& defaults )
    {
        mDefaultSettings                   = defaults;
        const std::filesystem::path folder = Platform::userDirectory();
        mSettingsPath                      = folder.empty() ? folder : folder / "settings.ini";
        mSettings                          = loadSettings( defaults, mSettingsPath );
        mSavedSettings                     = mSettings;
        mStartState.mOptions               = mSettings.mMatchOptions;
        Camera& camera                     = mPresentation.mCamera;
        camera.mZoomMode                   = mSettings.mZoomMode;
        camera.mZoomLevels                 = cameraZoomLevels( mSettings.mZoomLevel2TilePixels, mSettings.mZoomLevel3PlanetPixels );
        if( !mPlatform.initialize( camera.mScreenWidth, camera.mScreenHeight, mSettings.mFullscreen ) )
        {
            SDL_Log( "SDL_CreateWindow failed: %s", SDL_GetError() );
            return false;
        }
        if( !mRenderer.initialize( mPlatform.window() ) )
            return false;

        mAudio.initialize( "data/Sounds" );
        mSaveFolder                      = SaveFolder( folder.empty() ? folder : folder / "saves" );
        mStartState.mOptions.mGalaxySeed = randomSeed();
        mRunning                         = true;
        applySettings();
        return true;
    }

    void Game::layoutPanel()
    {
        PanelContent content;
        content.mMode             = mInterface.mMode;
        content.mConstructionMenu = mInterface.mConstructionMenu;
        if( const BuildingInstance* building = mWorld.findBuilding( mInterface.mSelectedPlanetId, mInterface.mSelectedBuildingId );
            building && mInterface.mConstructionMenu == ConstructionMenu::Ships )
            content.mShipTypes = availableShips( mWorld.localFaction(), building->mType );
        else if( mInterface.mConstructionMenu == ConstructionMenu::Buildings )
            content.mBuildingTypes = availableBuildings( mWorld.localFaction() );
        content.mOrderIds      = shownOrderIds();
        content.mSellsIndustry = mInterface.mSellsIndustry;
        content.mTradePage     = mInterface.mTradePage;
        content.mTradeRows     = mInterface.mSellsIndustry ? offerRows( mWorld, mWorld.mLocalFactionId )
                                                           : purchaseRows( mWorld, mWorld.mLocalFactionId );
        // The row of a clicked message and the selected planet are on the first page.
        std::stable_partition( content.mTradeRows.begin(), content.mTradeRows.end(), [ this ]( const TradeRow& row ) {
            return row == mInterface.mFirstTradeRow || ( row.mPlanetId != 0 && row.mPlanetId == mInterface.mSelectedPlanetId );
        } );
        content.mOffersTrade = mInterface.mSelectedShipIds.empty()
                               && trade::canBuyFrom( mWorld, mWorld.mLocalFactionId, mInterface.mSelectedPlanetId );
        content.mDiplomacyRows   = diplomacyRows( mWorld, mWorld.mLocalFactionId );
        const Planet* selected   = mWorld.findPlanet( mInterface.mSelectedPlanetId );
        content.mOffersDiplomacy = mInterface.mSelectedShipIds.empty() && selected
                                   && diplomacy::findRelation( mWorld, mWorld.mLocalFactionId, selected->mOwnerFactionId );
        // Decisions come first, because the match goes on without them.
        mNotices = openDecisions( mWorld, mWorld.mLocalFactionId );
        mNotices.insert( mNotices.end(), mNoticeLog.notices().begin(), mNoticeLog.notices().end() );
        content.mNotices = mNotices;
        if( hasGalaxyMap( mWorld, mWorld.mLocalFactionId ) )
            content.mMinimapAspect = mWorld.mHalfExtent.mX / mWorld.mHalfExtent.mY;
        mBottomPanel.layout( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight, content );
    }

    void Game::limitCamera()
    {
        Camera&       camera    = mPresentation.mCamera;
        const Planet* homeworld = mWorld.findPlanet( mWorld.localFaction().mHomeworldId );
        const bool    staysHome = homeworld && !hasGalaxyMap( mWorld, mWorld.mLocalFactionId );
        camera.limitZoom( farthestZoomLevel( mWorld, mWorld.mLocalFactionId ) );
        // Far enough to see every edge of the planet at the closest zoom.
        if( staysHome )
            camera.keepNear( homeworld->mPosition, homeworld->mRadius );
    }

    bool Game::loadMatch( int slot, std::string& error )
    {
        // A file that cannot be read must not damage a match that is still running.
        std::optional<SavedMatch> match = mSaveFolder.load( slot, error );
        if( !match )
            return false;
        mWorld                           = std::move( match->mWorld );
        mWorld.localFaction().mShortcuts = mSettings.activeShortcuts();
        mNeutralAIs                      = std::move( match->mNeutralAIs );
        showMatch();
        mStoredGroups           = StoredGroups( std::move( match->mStoredGroups ) );
        Camera& camera          = mPresentation.mCamera;
        camera.mCenter          = match->mCameraCenter;
        camera.mTargetZoomLevel = std::clamp( match->mZoomLevel, 0, static_cast<int>( camera.mZoomLevels.size() ) - 1 );
        camera.mZoom            = camera.mZoomLevels[ static_cast<std::size_t>( camera.mTargetZoomLevel ) ];
        return true;
    }

    void Game::loadQuicksave()
    {
        std::string error;
        loadMatch( kQuicksaveSlot, error );
        mNoticeLog.reportLoading( error );
    }

    Vec2 Game::minimapPosition( const Vec2& mapShare ) const
    {
        const ViewArea area = viewArea( mWorld, mWorld.mLocalFactionId );
        return area.mCenter + Vec2{ ( mapShare.mX * 2.0 - 1.0 ) * area.mHalfExtent.mX, ( mapShare.mY * 2.0 - 1.0 ) * area.mHalfExtent.mY };
    }

    void Game::openOptionsScreen()
    {
        mOptionsState = {};
        mScreen       = Screen::Options;
    }

    void Game::openSaveScreen( SaveScreenMode mode )
    {
        mSaveState        = {};
        mSaveState.mMode  = mode;
        mSaveState.mSlots = mSaveFolder.slots();
        mScreen           = Screen::Saves;
    }

    void Game::panCamera( const Vec2& direction, double deltaSeconds )
    {
        constexpr double kPixelsPerSecond = 520.0;
        mPresentation.mCamera.mCenter += direction
                                         * ( kPixelsPerSecond * mSettings.mScrollSpeed / 100.0 * deltaSeconds
                                             / mPresentation.mCamera.mZoom );
    }

    const BuildingInstance* Game::rivalBuildingAt( const Vec2& worldPosition ) const
    {
        const Planet* planet = selectablePlanetAt( worldPosition );
        if( !planet || planet->mOwnerFactionId == 0 || planet->mOwnerFactionId == mWorld.mLocalFactionId )
            return nullptr;
        // Nothing reveals what the fog still covers.
        const ExploredMap& explored = mWorld.localFaction().mExplored;
        const Vec2         cell     = ( worldPosition - explored.mOrigin ) * ( 1.0 / explored.mCellSize );
        if( !isExplored( explored, static_cast<int>( std::floor( cell.mX ) ), static_cast<int>( std::floor( cell.mY ) ) ) )
            return nullptr;
        return WorldRules::findBuildingAt( mWorld, planet->mOwnerFactionId, pointedPosition( worldPosition ) );
    }

    int Game::run()
    {
        using clock   = std::chrono::steady_clock;
        auto previous = clock::now();

        while( mRunning )
        {
            const auto   now          = clock::now();
            const double deltaSeconds = std::clamp( std::chrono::duration<double>( now - previous ).count(), 0.0, 0.05 );
            previous                  = now;

            ++mFrameCount;
            mFrameSeconds += deltaSeconds;
            if( mFrameSeconds >= 1.0 )
            {
                mFrameRate    = static_cast<int>( std::lround( mFrameCount / mFrameSeconds ) );
                mFrameCount   = 0;
                mFrameSeconds = 0.0;
            }

            mPlatform.updateScale();
            mRenderer.setScale( mPlatform.scale() );
            mPlatform.getScreenSize( mPresentation.mCamera.mScreenWidth, mPresentation.mCamera.mScreenHeight );
            InputState inputState = mPlatform.pollInput();
            updateEdgeScroll( inputState );
            if( inputState.mQuitRequested )
            {
                autosave();
                break;
            }
            if( inputState.mFullscreenToggled )
            {
                mPlatform.toggleFullscreen();
                mSettings.mFullscreen = mPlatform.isFullscreen();
            }
            if( mScreen == Screen::Start )
                updateStartScreen( inputState );
            else if( mScreen == Screen::Result )
                updateResultScreen( inputState, deltaSeconds );
            else if( mScreen == Screen::Saves )
                updateSaveScreen( inputState );
            else if( mScreen == Screen::Options )
                updateOptionsScreen( inputState );
            else
                updateMatch( inputState, mSettings.mPausesInBackground && !inputState.mHasFocus ? 0.0 : deltaSeconds );
            updateAudio( inputState.mHasFocus, deltaSeconds );
            // A slider is only saved once it has been let go.
            if( !inputState.mLeftButtonHeld )
                saveChangedSettings();
        }
        saveChangedSettings();
        return 0;
    }

    void Game::saveChangedSettings()
    {
        mSettings.mMatchOptions             = mStartState.mOptions;
        mSettings.mMatchOptions.mGalaxySeed = mSavedSettings.mMatchOptions.mGalaxySeed;
        if( mSettings == mSavedSettings )
            return;
        // Also after a failure, which would otherwise repeat in every frame.
        mSavedSettings = mSettings;
        if( !saveSettings( mSettings, mDefaultSettings, mSettingsPath ) )
            mStartState.mError = "The settings could not be saved. They only last until you quit.";
    }

    bool Game::saveMatch( int slot, std::string& error ) const
    {
        const auto       now    = std::chrono::system_clock::now().time_since_epoch();
        const Camera     camera = mPresentation.mCamera;
        const SavedMatch match{ summarize( mWorld, std::chrono::duration_cast<std::chrono::seconds>( now ).count() ),
                                mWorld,
                                mNeutralAIs,
                                camera.mCenter,
                                camera.nearestZoomLevel(),
                                mStoredGroups.all() };
        return mSaveFolder.save( slot, match, error );
    }

    Vec2 Game::placementPosition( const Vec2& worldPosition, BuildingType type ) const
    {
        const Vec2                    pointed = pointedPosition( worldPosition );
        const BuildingInstance* const older   = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, pointed );
        return older && canReplace( type, older->mType ) ? pointed : worldPosition;
    }

    Vec2 Game::pointedPosition( const Vec2& worldPosition ) const
    {
        const Camera& camera = mPresentation.mCamera;
        if( !camera.allowsBuildingPlacement() )
            return worldPosition;
        return mRenderer.buildingTileAt( mWorld, camera, worldPosition ).value_or( worldPosition );
    }

    const Planet* Game::selectablePlanetAt( const Vec2& worldPosition ) const
    {
        for( const Planet& planet : mWorld.mGalaxy.planets() )
        {
            if( std::hypot( worldPosition.mX - planet.mPosition.mX, worldPosition.mY - planet.mPosition.mY ) > planet.mRadius )
                continue;
            return hasDiscovered( mWorld.localFaction(), planet.mId ) ? &planet : nullptr;
        }
        return nullptr;
    }

    void Game::selectPlanetAt( const Vec2& worldPosition )
    {
        // A click on empty space ends the selection.
        const Planet* planet           = selectablePlanetAt( worldPosition );
        mInterface.mSelectedPlanetId   = planet ? planet->mId : 0;
        mInterface.mSelectedBuildingId = 0;
    }

    bool Game::selectShipAt( const Vec2& worldPosition, bool extendsSelection )
    {
        std::vector<std::uint32_t>& selected = mInterface.mSelectedShipIds;
        const ShipGroup             group    = shipGroupAt( worldPosition, true );
        if( !extendsSelection )
            selected.clear();
        if( group.mShips.empty() )
            return false;
        const std::size_t before = selected.size();
        for( const Ship* ship : group.mShips )
        {
            if( std::find( selected.begin(), selected.end(), ship->mId ) == selected.end() )
                selected.push_back( ship->mId );
        }
        // Everything there was selected already, so this click removes it.
        if( selected.size() == before )
        {
            std::erase_if( selected, [ &group ]( std::uint32_t shipId ) {
                return std::any_of( group.mShips.begin(), group.mShips.end(),
                                    [ shipId ]( const Ship* ship ) { return ship->mId == shipId; } );
            } );
        }
        std::sort( selected.begin(), selected.end() );
        mInterface.mSelectedBuildingId = 0;
        return true;
    }

    void Game::selectShipsIn( const SelectionBox& box )
    {
        const auto isBetween = []( double value, double a, double b ) { return value >= std::min( a, b ) && value <= std::max( a, b ); };
        std::vector<std::uint32_t> shipIds;
        if( box.mExtendsSelection )
            shipIds = mInterface.mSelectedShipIds;
        for( const auto& [ shipId, ship ] : mWorld.mShips )
        {
            if( ship.mFactionId == mWorld.mLocalFactionId && isBetween( ship.mPosition.mX, box.mStart.mX, box.mEnd.mX )
                && isBetween( ship.mPosition.mY, box.mStart.mY, box.mEnd.mY ) )
            {
                shipIds.push_back( shipId );
            }
        }
        // An empty box keeps what the click at its start selected.
        if( shipIds.empty() )
            return;
        std::sort( shipIds.begin(), shipIds.end() );
        shipIds.erase( std::unique( shipIds.begin(), shipIds.end() ), shipIds.end() );
        mInterface.mSelectedShipIds    = std::move( shipIds );
        mInterface.mSelectedBuildingId = 0;
    }

    ShipGroup Game::shipGroupAt( const Vec2& worldPosition, bool own ) const
    {
        const Camera& camera = mPresentation.mCamera;
        for( ShipGroup& group : shipGroups( mWorld, camera ) )
        {
            const Ship&  shown     = *group.mShips.front();
            const double hitRadius = camera.shipScreenSize( shown ) * 0.5 / camera.mZoom;
            if( ( shown.mFactionId == mWorld.mLocalFactionId ) == own
                && std::hypot( worldPosition.mX - shown.mPosition.mX, worldPosition.mY - shown.mPosition.mY ) < hitRadius )
            {
                return std::move( group );
            }
        }
        return {};
    }

    void Game::showMatch()
    {
        mInterface                   = {};
        mStoredGroups                = {};
        mInterface.mSelectedPlanetId = mWorld.localFaction().mHomeworldId;
        mMatchMood                   = {};
        mNoticeLog                   = {};
        mNoticeLog.catchUp( mWorld, mWorld.mLocalFactionId );
        Camera camera;
        camera.mZoomMode      = mPresentation.mCamera.mZoomMode;
        camera.mZoomLevels    = mPresentation.mCamera.mZoomLevels;
        camera.mZoom          = camera.mZoomLevels.front();
        mPresentation         = {};
        mPresentation.mCamera = camera;
        // A new match starts at the homeworld.
        executeCommand( ResetCamera{} );
        limitCamera();
        mShownResult              = mWorld.resultFor( mWorld.mLocalFactionId );
        mAutosaveSeconds          = 0.0;
        mSimulationAccumulator    = 0.0;
        mStartState.mMatchRunning = true;
        mScreen                   = Screen::Match;
    }

    std::vector<std::uint32_t> Game::shownOrderIds() const
    {
        std::vector<std::uint32_t> orderIds;
        const Planet*              planet = mWorld.findPlanet( mInterface.mSelectedPlanetId );
        if( !mInterface.mSelectedShipIds.empty() || !planet || planet->mOwnerFactionId != mWorld.mLocalFactionId )
            return orderIds;
        const auto collect = [ & ]( const auto& queues, std::uint32_t key ) {
            const auto it = queues.find( key );
            if( it == queues.end() )
                return;
            for( const auto& order : it->second )
                orderIds.push_back( order.mId );
        };
        if( mInterface.mSelectedBuildingId == 0 )
            collect( mWorld.mConstructionQueues, mInterface.mSelectedPlanetId );
        else
            collect( mWorld.mShipQueues, mInterface.mSelectedBuildingId );
        return orderIds;
    }

    void Game::shutdown()
    {
        mAudio.shutdown();
        mRenderer.shutdown();
        mPlatform.shutdown();
    }

    void Game::simulateStep()
    {
        mWorldRules.updateEconomy( mWorld, kFixedSimulationStep );
        mWorldRules.updateConstruction( mWorld, kFixedSimulationStep );
        for( NeutralAI& ai : mNeutralAIs )
        {
            const std::vector<GameCommand> aiCommands = ai.update( mWorld, mWorldRules, kFixedSimulationStep );
            for( const GameCommand& command : aiCommands )
                submit( command );
        }
        mWorldRules.updateShips( mWorld, kFixedSimulationStep );
        const CombatEvents combat = mWorldRules.updateCombat( mWorld, kFixedSimulationStep );
        addExplosions( mPresentation.mExplosions, combat.mDestructions, mWorld, mWorld.mLocalFactionId );
        mNoticeLog.reportLosses( combat.mDestructions, mWorld.mLocalFactionId );
        mMatchMood.noticeShots( combat.mShots, mWorld.mLocalFactionId );
        for( const SoundRequest& sound : mBattleSounds.listen( combat, mWorld, mWorld.mLocalFactionId, mPresentation.mCamera ) )
            mAudio.play( sound );
        mWorldRules.updateRepairs( mWorld, kFixedSimulationStep );
        mWorldRules.updateOutcome( mWorld, kFixedSimulationStep );
        diplomacy::update( mWorld, kFixedSimulationStep );
    }

    void Game::startMatch()
    {
        // A failed setup must not damage a match that is still running.
        const MatchSetup setup = createMatchSetup( mStartState.mOptions );
        WorldState       world;
        std::string      error;
        if( !mWorldRules.initializeMatch( world, setup, error ) )
        {
            SDL_Log( "%s", error.c_str() );
            mStartState.mError = error;
            return;
        }
        mWorld                           = std::move( world );
        mWorld.localFaction().mShortcuts = mSettings.activeShortcuts();

        mNeutralAIs.clear();
        for( const MatchFactionSetup& factionSetup : setup.mFactions )
        {
            const Faction* faction = mWorld.findFaction( factionSetup.mId );
            if( !faction || !factionSetup.mControlledByAI )
                continue;
            NeutralAI ai;
            ai.configure( faction->mId, faction->mHomeworldId, factionSetup.mProfile, factionSetup.mAggression,
                          factionSetup.mDevelopmentSeconds, factionSetup.mDifficulty );
            mNeutralAIs.push_back( ai );
        }

        showMatch();
    }

    void Game::submit( const GameCommand& command )
    {
        // The rules only know tiles, the player points at pictures.
        GameCommand aimed = command;
        if( auto* demolish = std::get_if<DemolishBuilding>( &aimed ) )
            demolish->mWorldPosition = pointedPosition( demolish->mWorldPosition );
        else if( auto* repair = std::get_if<RepairBuilding>( &aimed ) )
            repair->mWorldPosition = pointedPosition( repair->mWorldPosition );
        else if( auto* place = std::get_if<PlaceBuilding>( &aimed ); place && place->mControllerId == mWorld.mLocalFactionId )
            place->mWorldPosition = placementPosition( place->mWorldPosition, place->mType );
        if( !mWorldRules.execute( mWorld, aimed ) )
            return;

        const std::uint32_t controllerId = std::visit( []( const auto& value ) { return value.mControllerId; }, command );
        if( controllerId != mWorld.mLocalFactionId )
            return;
        mShipVoices.answer( mWorld, aimed );

        // Placing, demolishing, scrapping and picking research are one-off actions.
        // Ordering a ship, cancelling an order, sending ships, repairs, trade and diplomacy
        // leave the current action alone.
        if( std::holds_alternative<ColonizePlanet>( command ) || std::holds_alternative<BuildShip>( command )
            || std::holds_alternative<CancelConstruction>( command ) || std::holds_alternative<MoveShips>( command )
            || std::holds_alternative<AttackShip>( command ) || std::holds_alternative<AttackPlanet>( command )
            || std::holds_alternative<AttackBuilding>( command ) || std::holds_alternative<SetTradeRoute>( command )
            || std::holds_alternative<SetTradeOffer>( command ) || std::holds_alternative<SetResearchRoute>( command )
            || std::holds_alternative<SetResearchOffer>( command ) || std::holds_alternative<SetAttitude>( command )
            || std::holds_alternative<OfferPeace>( command ) || std::holds_alternative<AnswerPeace>( command )
            || std::holds_alternative<RepairBuilding>( command ) )
            return;
        executeCommand( CancelAction{} );
        if( const auto* demolished = std::get_if<DemolishBuilding>( &aimed ) )
        {
            selectPlanetAt( demolished->mWorldPosition );
        }
    }

    void Game::toggleMode( InterfaceMode mode )
    {
        mInterface.mBuildingPlacementType = std::nullopt;
        mInterface.mMode                  = mInterface.mMode == mode ? InterfaceMode::None : mode;
    }

    void Game::updateAudio( bool hasFocus, double deltaSeconds )
    {
        const auto share = []( int percent ) { return static_cast<float>( percent ) / 100.0F; };
        mAudio.setVolumes( { mSettings.mMutesInBackground && !hasFocus ? 0.0F : share( mSettings.mMasterVolume ),
                             share( mSettings.mMusicVolume ), share( mSettings.mEffectsVolume ), share( mSettings.mVoicesVolume ) } );
        mBattleSounds.update( deltaSeconds );

        if( mScreen != Screen::Match )
            mShipVoices.clear();
        if( mShipVoices.interrupts() )
            mAudio.stopVoices();
        const auto lengthOf = [ this ]( const VoiceLine& line ) { return mAudio.voiceSeconds( line ); };
        for( const VoiceRequest& request : mShipVoices.update( deltaSeconds, lengthOf ) )
            mAudio.playVoice( request );

        mMatchMood.update( deltaSeconds );
        // Opening a menu does not change the music of a match that goes on behind it.
        MusicMood mood = mStartState.mMatchRunning ? mMatchMood.mood() : MusicMood::Menu;
        // The melody about the result plays alone.
        if( mScreen == Screen::Result )
            mood = MusicMood::Silence;
        if( const std::optional<MusicChange> change = mMusicDirector.update( mood, deltaSeconds ) )
            mAudio.playMusic( *change );
    }

    void Game::updateCameraZoom( double deltaSeconds )
    {
        if( !mPresentation.mCamera.mZoomTransitioning )
            return;

        constexpr double kZoomTransitionSeconds      = 1.0;
        const Vec2       before                      = mPresentation.mCamera.screenToWorld( mPresentation.mCamera.mZoomAnchorScreen );
        mPresentation.mCamera.mZoomTransitionElapsed = std::min( mPresentation.mCamera.mZoomTransitionElapsed + deltaSeconds,
                                                                 kZoomTransitionSeconds );
        const double t                               = mPresentation.mCamera.mZoomTransitionElapsed / kZoomTransitionSeconds;
        const double eased                           = t * t * ( 3.0 - 2.0 * t );
        mPresentation.mCamera.mZoom                  = mPresentation.mCamera.mZoomTransitionStart
                                      + ( mPresentation.mCamera.mZoomTransitionTarget - mPresentation.mCamera.mZoomTransitionStart ) * eased;
        const Vec2 after = mPresentation.mCamera.screenToWorld( mPresentation.mCamera.mZoomAnchorScreen );
        mPresentation.mCamera.mCenter += before - after;

        if( mPresentation.mCamera.mZoomTransitionElapsed >= kZoomTransitionSeconds )
        {
            mPresentation.mCamera.mZoom              = mPresentation.mCamera.mZoomTransitionTarget;
            mPresentation.mCamera.mZoomTransitioning = false;
        }
    }

    void Game::updateEdgeScroll( InputState& inputState )
    {
        const Camera& camera = mPresentation.mCamera;
        const Vec2&   mouse  = inputState.mMousePosition;
        if( mEdgeScrollScreen.mX != camera.mScreenWidth || mEdgeScrollScreen.mY != camera.mScreenHeight )
        {
            mEdgeScrollScreen  = { static_cast<double>( camera.mScreenWidth ), static_cast<double>( camera.mScreenHeight ) };
            mEdgeScrollPointer = mouse;
            mEdgeScrollReady   = false;
        }
        const Vec2 edge  = screenEdgeAt( camera, mouse );
        const bool moved = mouse.mX != mEdgeScrollPointer.mX || mouse.mY != mEdgeScrollPointer.mY;
        if( inputState.mPointerInWindow && moved && edge.mX == 0.0 && edge.mY == 0.0 )
            mEdgeScrollReady = true;
        inputState.mEdgeScrollAllowed = mEdgeScrollReady && mSettings.mScrollsAtEdge;
    }

    void Game::updateMatch( const InputState& inputState, double deltaSeconds )
    {
        mPresentation.mPendingPan = {};
        updateSelection();
        layoutPanel();

        const InputResult input = processInput( mPresentation.mCamera, mBottomPanel, mInterface, mSettings.mKeyBindings,
                                                mWorld.mLocalFactionId, inputState );
        // Any other click takes back the first click on a declaration of war.
        const bool choosesAttitude = std::any_of( input.mViewCommands.begin(), input.mViewCommands.end(), []( const ViewCommand& command ) {
            return std::holds_alternative<ChooseAttitude>( command );
        } );
        if( !inputState.mMouseButtonDown.empty() && !choosesAttitude )
            mInterface.mConfirmingWarWithId = 0;
        for( const ViewCommand& command : input.mViewCommands )
        {
            std::visit( [ & ]( const auto& value ) { executeCommand( value ); }, command );
        }
        for( const GameCommand& command : input.mGameCommands )
            submit( command );
        // The rest of this frame still belongs to the old match.
        if( std::exchange( mLoadsQuicksave, false ) )
        {
            loadQuicksave();
            return;
        }
        if( mScreen != Screen::Match )
            return;

        mSimulationAccumulator += deltaSeconds;
        while( mSimulationAccumulator >= kFixedSimulationStep )
        {
            updateCameraZoom( kFixedSimulationStep );
            panCamera( mPresentation.mPendingPan, kFixedSimulationStep );
            for( int i = 0; i < mSettings.activeGameSpeed(); ++i )
                simulateStep();
            mSimulationAccumulator -= kFixedSimulationStep;
        }

        mAutosaveSeconds += deltaSeconds;
        if( mSettings.mAutosaveMinutes > 0 && mAutosaveSeconds >= mSettings.mAutosaveMinutes * 60.0 )
            autosave();

        mNoticeLog.update( mWorld, mWorld.mLocalFactionId, deltaSeconds );
        updateExplosions( mPresentation.mExplosions, deltaSeconds );

        // Every way of moving the camera ends here.
        limitCamera();
        const ViewArea area = viewArea( mWorld, mWorld.mLocalFactionId );
        mPresentation.mCamera.keepInside( area.mCenter, area.mHalfExtent, mBottomPanel.topBarRect().mHeight,
                                          mBottomPanel.panelRect().mHeight );

        std::optional<PlacementPreview> placementPreview;
        const Vec2                      mouse = inputState.mMousePosition;
        const Vec2                      world = mPresentation.mCamera.screenToWorld( mouse );
        mInterface.mHoveredButton             = mBottomPanel.hitTest( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) );
        mInterface.mAttackTarget              = std::nullopt;
        mInterface.mCancellableBuilding       = std::nullopt;
        mInterface.mDemolitionTarget          = std::nullopt;
        mInterface.mRepairTarget              = std::nullopt;
        mInterface.mScrappableShipId          = 0;
        if( mBottomPanel.containsPoint( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) )
        {
            // The pointer is on the interface, not on the world behind it.
        }
        else if( mInterface.mBuildingPlacementType )
        {
            placementPreview = mWorldRules.previewBuilding( mWorld, mWorld.mLocalFactionId,
                                                            placementPosition( world, *mInterface.mBuildingPlacementType ),
                                                            *mInterface.mBuildingPlacementType );
            if( placementPreview && placementPreview->mPlanetId != mInterface.mSelectedPlanetId )
            {
                placementPreview->mCanPlace = false;
            }
        }
        else if( mInterface.mMode == InterfaceMode::Demolish )
        {
            if( mPresentation.mCamera.allowsBuildingPlacement() )
            {
                // Ships are above the buildings.
                const ShipGroup ships = shipGroupAt( world, true );
                if( !ships.mShips.empty() )
                    mInterface.mScrappableShipId = ships.mShips.front()->mId;
                const BuildingInstance*  building = WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) );
                const ConstructionOrder* order    = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) );
                if( !building && order )
                    building = &order->mBuilding;
                if( building && ships.mShips.empty() )
                {
                    mInterface.mDemolitionTarget = DemolitionTarget{ building->mId, building->mType };
                }
            }
        }
        else if( mInterface.mMode == InterfaceMode::Repair )
        {
            const BuildingInstance* building = mPresentation.mCamera.allowsBuildingPlacement()
                                               ? WorldRules::findBuildingAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) )
                                               : nullptr;
            if( building )
                mInterface.mRepairTarget = RepairTarget{ building->mId, building->mType, building->mDamage, building->mIsRepaired };
        }
        else if( mInterface.mMode == InterfaceMode::None && mInterface.mSelectedShipIds.empty()
                 && mPresentation.mCamera.allowsBuildingPlacement() )
        {
            const ConstructionOrder* order = WorldRules::findOrderAt( mWorld, mWorld.mLocalFactionId, pointedPosition( world ) );
            if( order )
                mInterface.mCancellableBuilding = order->mBuildingType;
        }
        else if( mInterface.mMode == InterfaceMode::None && mPresentation.mCamera.allowsBuildingPlacement() && hasSelectedWarship() )
        {
            // Ships are above the buildings, and hide them from the click.
            const BuildingInstance* building = shipGroupAt( world, false ).mShips.empty() ? rivalBuildingAt( world ) : nullptr;
            if( building )
                mInterface.mAttackTarget = AttackTarget{ building->mType, attackAt( world, false )  ? AttackPermission::Granted
                                                                          : attackAt( world, true ) ? AttackPermission::NeedsControl
                                                                                                    : AttackPermission::AtPeace };
        }
        const PlacementPreview* preview = placementPreview ? &*placementPreview : nullptr;
        mPlatform.setCursor( cursorFor( inputState, preview ) );
        drawMatch( preview, nullptr );

        // Each result is announced once; the player may go on afterwards.
        const MatchResult result = mWorld.resultFor( mWorld.mLocalFactionId );
        if( result == mShownResult )
            return;
        mShownResult = result;
        executeCommand( CancelAction{} );
        mInterface.mSelectionBox = std::nullopt;
        mScreen                  = Screen::Result;
        mAudio.playMelody( result == MatchResult::Victory ? SoundEffect::Victory : SoundEffect::Defeat );
    }

    void Game::updateOptionsScreen( const InputState& inputState )
    {
        const int width  = mPresentation.mCamera.mScreenWidth;
        const int height = mPresentation.mCamera.mScreenHeight;
        // Alt+Enter works here, too.
        mSettings.mFullscreen                = mPlatform.isFullscreen();
        const Settings                before = mSettings;
        const std::vector<OptionsRow> rows   = optionsRows( mOptionsState.mTab, mSettings );
        mOptionsScreen.layout( width, height, mSettings.mIsDebugMode, rows, mOptionsState.mFirstRow );

        if( mOptionsState.mKeyChoice )
        {
            chooseKey( inputState );
        }
        else if( std::ranges::any_of( inputState.mKeyEvents, []( const NeutralKeyEvent& keyEvent ) {
                     return keyEvent.mKey == NeutralKey::Escape && !keyEvent.mRepeat;
                 } ) )
        {
            mScreen = Screen::Start;
            return;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            const std::optional<OptionsButton> button = mOptionsScreen.hitTest( click.mX, click.mY );
            if( click.mButton == NeutralMouseButton::Right )
            {
                if( button && button->mAction == OptionsAction::ChangeKey )
                    mSettings.mKeyBindings.bind( *rows[ button->mRow ].mKeyAction, button->mSlot, NeutralKey::None );
                mOptionsState.mKeyChoice = std::nullopt;
            }
            else if( button )
            {
                activate( *button, rows );
            }
            else
            {
                mOptionsState.mKeyChoice = std::nullopt;
            }
            if( mScreen != Screen::Options )
                return;
        }
        const Vec2& mouse = inputState.mMousePosition;
        if( inputState.mLeftButtonHeld )
        {
            // What was clicked follows the pointer, even beside it.
            const Vec2&                        pressed = inputState.mLeftButtonPressedAt;
            const std::optional<OptionsButton> held    = mOptionsScreen.hitTest( static_cast<float>( pressed.mX ),
                                                                                 static_cast<float>( pressed.mY ) );
            if( held && held->mAction == OptionsAction::Scroll )
                mOptionsState.mFirstRow = mOptionsScreen.scrolledRow( static_cast<float>( mouse.mY ) );
            if( held && held->mAction == OptionsAction::MoveSlider && held->mRow < rows.size() && rows[ held->mRow ].mSetting )
            {
                const float share = OptionsScreen::sliderShare( *held, static_cast<float>( mouse.mX ) );
                setSliderShare( mSettings, *rows[ held->mRow ].mSetting, share );
            }
        }
        for( const NeutralMouseWheelEvent& wheel : inputState.mMouseWheel )
        {
            if( wheel.mY < 0.0F )
                ++mOptionsState.mFirstRow;
            else if( mOptionsState.mFirstRow > 0 )
                --mOptionsState.mFirstRow;
        }

        if( !( mSettings == before ) )
            applySettings();

        // Show what has just changed.
        const std::vector<OptionsRow> shown = optionsRows( mOptionsState.mTab, mSettings );
        mOptionsScreen.layout( width, height, mSettings.mIsDebugMode, shown, mOptionsState.mFirstRow );
        mOptionsState.mFirstRow      = mOptionsScreen.firstRow();
        const float mouseX           = static_cast<float>( mouse.mX );
        const float mouseY           = static_cast<float>( mouse.mY );
        mOptionsState.mHoveredButton = mOptionsScreen.hitTest( mouseX, mouseY );
        mOptionsState.mHoveredRow    = mOptionsScreen.rowAt( mouseX, mouseY );
        mPlatform.setCursor( mOptionsState.mHoveredButton ? CursorShape::Active : CursorShape::Arrow );
        mRenderer.drawOptionsScreen( mOptionsScreen, mOptionsState, shown, mStartState.mOptions.mHomeworldType, width, height );
    }

    void Game::updateResultScreen( const InputState& inputState, double deltaSeconds )
    {
        // The last explosion of the match still burns out behind the window.
        updateExplosions( mPresentation.mExplosions, deltaSeconds );
        const Camera& camera = mPresentation.mCamera;
        updateSelection();
        layoutPanel();
        mResultScreen.layout( camera.mScreenWidth, camera.mScreenHeight );

        std::optional<ResultAction> chosen;
        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey == NeutralKey::Escape && !keyEvent.mRepeat )
                chosen = ResultAction::Continue;
            if( mSettings.mKeyBindings.actionOf( keyEvent.mKey ) == KeyAction::QuickLoad && !keyEvent.mRepeat )
                executeCommand( QuickLoad{} );
        }
        if( std::exchange( mLoadsQuicksave, false ) )
        {
            loadQuicksave();
            return;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            if( click.mButton == NeutralMouseButton::Left && !chosen )
                chosen = mResultScreen.hitTest( click.mX, click.mY );
        }
        if( chosen == ResultAction::MainMenu )
            executeCommand( OpenStartScreen{} );
        else if( chosen )
            mScreen = Screen::Match;

        const Vec2&      mouse = inputState.mMousePosition;
        const ResultView view{ mResultScreen, mResultScreen.hitTest( static_cast<float>( mouse.mX ), static_cast<float>( mouse.mY ) ) };
        mInterface.mHoveredButton       = std::nullopt;
        mInterface.mAttackTarget        = std::nullopt;
        mInterface.mCancellableBuilding = std::nullopt;
        mInterface.mDemolitionTarget    = std::nullopt;
        mInterface.mRepairTarget        = std::nullopt;
        mPlatform.setCursor( view.mHoveredAction ? CursorShape::Active : CursorShape::Arrow );
        drawMatch( nullptr, &view );
    }

    void Game::updateSaveScreen( const InputState& inputState )
    {
        const int width  = mPresentation.mCamera.mScreenWidth;
        const int height = mPresentation.mCamera.mScreenHeight;
        mSaveScreen.layout( width, height );

        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey != NeutralKey::Escape || keyEvent.mRepeat )
                continue;
            mScreen = Screen::Start;
            return;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            if( click.mButton != NeutralMouseButton::Left )
                continue;
            if( mSaveScreen.isOnBack( click.mX, click.mY ) )
                mScreen = Screen::Start;
            else if( const std::optional<int> slot = mSaveScreen.slotAt( click.mX, click.mY ) )
                chooseSlot( *slot );
            else
                mSaveState.mConfirmingSlot = std::nullopt;
            if( mScreen != Screen::Saves )
                return;
        }

        const float mouseX      = static_cast<float>( inputState.mMousePosition.mX );
        const float mouseY      = static_cast<float>( inputState.mMousePosition.mY );
        mSaveState.mBackHovered = mSaveScreen.isOnBack( mouseX, mouseY );
        mSaveState.mHoveredSlot = mSaveScreen.slotAt( mouseX, mouseY );
        const bool isActive     = mSaveState.mBackHovered
                              || ( mSaveState.mHoveredSlot
                                   && canChoose( mSaveState.mMode,
                                                 mSaveState.mSlots[ static_cast<std::size_t>( *mSaveState.mHoveredSlot ) ] ) );
        mPlatform.setCursor( isActive ? CursorShape::Active : CursorShape::Arrow );
        mRenderer.drawSaveScreen( mSaveScreen, mSaveState, mStartState.mOptions.mHomeworldType, width, height );
    }

    void Game::updateSelection()
    {
        const std::uint32_t      planetId   = mInterface.mSelectedPlanetId;
        const std::uint32_t      buildingId = mInterface.mSelectedBuildingId;
        const BuildingInstance*  building   = mWorld.findBuilding( planetId, buildingId );
        const ConstructionOrder* order      = mWorld.findOrder( planetId, buildingId );
        const BuildingInstance*  selected   = building ? building : order ? &order->mBuilding : nullptr;
        if( !selected || selected->mFactionId != mWorld.mLocalFactionId )
        {
            mInterface.mSelectedBuildingId = 0;
            building                       = nullptr;
        }

        std::erase_if( mInterface.mSelectedShipIds, [ & ]( std::uint32_t shipId ) {
            const Ship* ship = mWorld.findShip( shipId );
            return !ship || ship->mFactionId != mWorld.mLocalFactionId;
        } );

        mStoredGroups.removeLost( mWorld, mWorld.mLocalFactionId );

        mInterface.mConstructionMenu = ConstructionMenu::None;
        if( building && building->mType == BuildingType::CommandCenter )
        {
            mInterface.mConstructionMenu = ConstructionMenu::Buildings;
        }
        else if( building && buildsShips( building->mType ) )
        {
            mInterface.mConstructionMenu = ConstructionMenu::Ships;
        }

        // Placement ends as soon as the camera leaves the surface for the galaxy, or
        // when the menu it was started from is no longer shown.
        if( mInterface.mConstructionMenu != ConstructionMenu::Buildings || !mPresentation.mCamera.allowsBuildingPlacement() )
        {
            mInterface.mBuildingPlacementType = std::nullopt;
        }
    }

    void Game::updateStartScreen( const InputState& inputState )
    {
        const int width  = mPresentation.mCamera.mScreenWidth;
        const int height = mPresentation.mCamera.mScreenHeight;
        mStartScreen.layout( width, height, mStartState.mMatchRunning );

        for( const NeutralKeyEvent& keyEvent : inputState.mKeyEvents )
        {
            if( keyEvent.mKey != NeutralKey::Escape || keyEvent.mRepeat )
                continue;
            // Escape goes back to the match, or quits if there is none.
            if( mStartState.mMatchRunning )
                mScreen = Screen::Match;
            else
                mRunning = false;
            return;
        }
        for( const NeutralMouseButtonEvent& click : inputState.mMouseButtonDown )
        {
            if( click.mButton != NeutralMouseButton::Left )
                continue;
            const std::optional<StartButton> button = mStartScreen.hitTest( click.mX, click.mY );
            if( button )
                activate( *button );
            else
                mStartState.mConfirming = std::nullopt;
            if( mScreen != Screen::Start )
                return;
        }

        const float mouseX         = static_cast<float>( inputState.mMousePosition.mX );
        const float mouseY         = static_cast<float>( inputState.mMousePosition.mY );
        mStartState.mHoveredButton = mStartScreen.hitTest( mouseX, mouseY );
        mStartState.mHoveredOption = mStartScreen.optionAt( mouseX, mouseY );
        mPlatform.setCursor( mStartState.mHoveredButton ? CursorShape::Active : CursorShape::Arrow );
        mRenderer.drawStartScreen( mStartScreen, mStartState, width, height );
    }

} // namespace gm
