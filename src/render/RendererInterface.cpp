// Interface part of Renderer: top bar, planet info, build menu and research window.

// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>

// project includes
#include "core/Diplomacy.hpp"
#include "core/Economy.hpp"
#include "core/Trade.hpp"
#include "core/WorldRules.hpp"
#include "render/Renderer.hpp"
#include "ui/DiplomacyWindow.hpp"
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

        constexpr float kGlyphSize = static_cast<float>( SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE );

        constexpr float kSmallTextMaxWidth = 256.0F;

        // Slot geometry inside interface_top.bmp.
        constexpr std::array<float, 3> kTopSlotX{ 6.0F, 86.0F, 166.0F };
        constexpr float                kTopSlotWidth = 74.0F;

        // Usable black area inside interface_minimap.bmp, relative to the panel.
        constexpr float kInfoLeft       = 14.0F;
        constexpr float kInfoRight      = 137.0F;
        constexpr float kInfoTop        = 16.0F;
        constexpr float kInfoLineHeight = 12.0F;
        constexpr float kQueueTop       = 95.0F;

        constexpr SDL_Color kTextColor{ 235, 238, 245, 255 };
        constexpr SDL_Color kLabelColor{ 140, 150, 185, 255 };
        constexpr SDL_Color kOwnColor{ 90, 230, 110, 255 };
        constexpr SDL_Color kWarningColor{ 255, 95, 80, 255 };
        constexpr SDL_Color kDisabledColor{ 75, 82, 115, 255 };
        constexpr SDL_Color kNoticeColor{ 255, 210, 70, 255 };
        constexpr SDL_Color kFriendColor{ 95, 185, 255, 255 };

        float textWidth( const std::string& text );

        std::string standingText( const WorldState& world, std::uint32_t factionId );

        // Writes the lines of the info box from top to bottom.
        class InfoLines
        {
         public:
            InfoLines( SDL_Renderer* renderer, const UiRect& panel )
            : mLeft( panel.mX + kInfoLeft )
            , mRenderer( renderer )
            , mRight( panel.mX + kInfoRight )
            , mY( panel.mY + kInfoTop )
            {
            }

            void gap()
            {
                mY += 3.0F;
            }
            void line( const std::string& text, SDL_Color color )
            {
                draw( mLeft, text, color );
                mY += kInfoLineHeight;
            }
            void valueLine( const std::string& label, const std::string& value, SDL_Color color = kTextColor )
            {
                draw( mRight - textWidth( value ), value, color );
                line( label, kLabelColor );
            }

         private:
            void draw( float x, const std::string& text, SDL_Color color )
            {
                SDL_SetRenderDrawColor( mRenderer, color.r, color.g, color.b, color.a );
                SDL_RenderDebugText( mRenderer, x, mY, text.c_str() );
            }

            float         mLeft;
            SDL_Renderer* mRenderer;
            float         mRight;
            float         mY;
        };

        // What the planet can spend on construction, including what it buys.
        double constructionIndustry( const WorldState& world, const Planet& planet )
        {
            return economy::colonyOutput( world, planet ).mIndustry + trade::industryBalance( world, planet.mId );
        }

        std::string credits( double amount )
        {
            return std::to_string( static_cast<long>( std::floor( amount ) ) ) + " Cr";
        }

        // At most one decimal, and none for whole numbers.
        std::string decimal( double value )
        {
            const long  tenths = std::lround( std::abs( value ) * 10.0 );
            std::string text   = value < 0.0 && tenths != 0 ? "-" : "";
            text += std::to_string( tenths / 10 );
            if( tenths % 10 != 0 )
                text += "." + std::to_string( tenths % 10 );
            return text;
        }

        // A whole number, and never 0 while anything is left.
        std::string hitPointText( double hitPoints )
        {
            constexpr double kRoundingError = 1e-6;
            return std::to_string( std::max( std::lround( std::ceil( hitPoints - kRoundingError ) ), 0L ) );
        }

        std::string percent( double value );

        std::string describeBuilding( const BuildingDefinition& definition )
        {
            std::string text = definition.mName + ":";
            const auto  add  = [ & ]( const std::string& part ) { text += "  " + part; };
            if( definition.mEnergySupply > 0 )
            {
                add( "+" + std::to_string( definition.mEnergySupply ) + " energy" );
            }
            const BuildingOutput& output = definition.mOutput;
            if( output.mIndustry > 0.0 )
                add( "+" + decimal( output.mIndustry ) + " industry/s" );
            if( output.mResearch > 0.0 )
                add( "+" + decimal( output.mResearch ) + " research/s" );
            if( output.mCredits > 0.0 )
                add( "+" + decimal( output.mCredits ) + " Cr/s" );
            if( definition.mWeaponRange > 0.0 )
            {
                add( decimal( definition.mShotDamage / definition.mReloadSeconds ) + " damage/s, range "
                     + decimal( definition.mWeaponRange ) );
            }
            if( definition.mRepairRate > 0.0 )
                add( "repairs " + decimal( definition.mRepairRate ) + " hull/s for " + decimal( WorldRules::kRepairCreditsPerHitPoint )
                     + " Cr each" );
            if( definition.mShield > 0.0 )
                add( "keeps " + percent( definition.mShield ) + " of the damage from the planet's buildings" );
            if( definition.mEnergyDemand > 0 )
            {
                add( "uses " + std::to_string( definition.mEnergyDemand ) + " energy" );
            }
            if( definition.mUpkeep > 0.0 )
            {
                char upkeep[ 32 ];
                SDL_snprintf( upkeep, sizeof( upkeep ), "costs %.2f Cr/s", definition.mUpkeep );
                add( upkeep );
            }
            return text;
        }

        std::string describeShip( const ShipDefinition& definition )
        {
            std::string text = definition.mName;
            switch( definition.mType )
            {
                case ShipType::Scout: text += ":  explores space"; break;
                case ShipType::ColonyShip: text += ":  founds a colony"; break;
                case ShipType::Fighter:
                case ShipType::Bomber:
                case ShipType::Destroyer:
                case ShipType::Battleship:
                    text += ":  " + decimal( definition.mShotDamage / definition.mReloadSeconds ) + " damage/s";
                    if( definition.mStrongAgainst )
                        text += " (x" + decimal( kCounterFactor ) + " against a " + shipDefinition( *definition.mStrongAgainst )->mName
                                + ")";
                    if( definition.mBuildingFactor != 1.0 )
                        text += " (x" + decimal( definition.mBuildingFactor ) + " against buildings)";
                    text += ", range " + decimal( definition.mWeaponRange );
                    break;
            }
            return text + ", hull " + hitPointText( definition.mHitPoints ) + ", sensors " + decimal( definition.mSensorRange ) + ", speed "
                   + decimal( definition.mSpeed ) + ", costs " + decimal( definition.mUpkeep ) + " Cr/s";
        }

        bool isHovered( const InterfaceState& interface, const InterfaceButton& button )
        {
            return interface.mHoveredButton == button;
        }

        const char* attitudeName( Attitude attitude )
        {
            switch( attitude )
            {
                case Attitude::Hostile: return "Hostile";
                case Attitude::Neutral: return "Neutral";
                case Attitude::Friendly: return "Friendly";
            }
            return "";
        }

        std::string percent( double value )
        {
            return std::to_string( std::lround( value * 100.0 ) ) + "%";
        }

        std::string researchProgress( const Faction& faction, const TechnologyDefinition& definition )
        {
            // Rounded down, so 100% only appears once the technology is complete.
            const double share = std::clamp( faction.mResearchPoints / definition.mResearchRequired, 0.0, 0.99 );
            return std::to_string( static_cast<int>( share * 100.0 ) ) + "%";
        }

        std::string signedDecimal( double value )
        {
            const std::string text = decimal( value );
            return text.front() == '-' ? text : "+" + text;
        }

        float textWidth( const std::string& text )
        {
            return static_cast<float>( text.size() ) * kGlyphSize;
        }

        // How the player and this faction stand to each other.
        std::string standingText( const WorldState& world, std::uint32_t factionId )
        {
            switch( diplomacy::standing( world, world.mLocalFactionId, factionId ) )
            {
                case diplomacy::Standing::NoContact: return "Unknown";
                case diplomacy::Standing::Unsettled: return "Unsettled";
                case diplomacy::Standing::WarDeclared:
                    return "War in "
                           + std::to_string( static_cast<int>(
                           std::ceil( diplomacy::findRelation( world, world.mLocalFactionId, factionId )->mWarningSeconds ) ) )
                           + " s";
                case diplomacy::Standing::War: return "At war";
                case diplomacy::Standing::Neutral: return "Neutral";
                case diplomacy::Standing::Friendly: return "Friendly";
            }
            return "";
        }

    } // namespace

    // Explains what a click on the world would do. Hovered buttons describe
    // themselves in the same place, so they take precedence.
    void Renderer::drawActionHint( const GameContext& context )
    {
        const InterfaceState& interface = context.mInterface;
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( button.mAction == InterfaceAction::Demolish )
                drawTextButton( button, "Demolish", isHovered( interface, button ),
                                interface.mMode == InterfaceMode::Demolish ? kNoticeColor : kTextColor );
            else if( button.mAction == InterfaceAction::Repair )
                drawTextButton( button, "Repair", isHovered( interface, button ),
                                interface.mMode == InterfaceMode::Repair ? kNoticeColor : kTextColor );
        }

        const bool describedByButton = interface.mHoveredButton
                                       && ( interface.mHoveredButton->mAction == InterfaceAction::BuildShip
                                            || interface.mHoveredButton->mAction == InterfaceAction::CancelConstruction
                                            || interface.mHoveredButton->mAction == InterfaceAction::PlaceBuilding );
        if( describedByButton )
            return;

        if( interface.mMode == InterfaceMode::Demolish )
        {
            if( !context.mPresentation.mCamera.allowsBuildingPlacement() )
            {
                drawDetails( context, "Zoom in to demolish a building or scrap a ship" );
            }
            else if( const Ship* ship = context.mWorld.findShip( interface.mScrappableShipId ) )
            {
                drawDetails( context, "Click to scrap " + ship->mName + " (no refund)" );
            }
            else if( !interface.mDemolitionTarget )
            {
                drawDetails( context, "Click a building to demolish it, or a ship to scrap it" );
            }
            else if( interface.mDemolitionTarget->mType == BuildingType::CommandCenter )
            {
                drawDetails( context, "The Command Centre cannot be demolished" );
            }
            else if( const BuildingDefinition* definition = buildingDefinition( interface.mDemolitionTarget->mType ) )
            {
                drawDetails( context, "Click to demolish " + definition->mName + " (no refund)" );
            }
        }
        else if( interface.mMode == InterfaceMode::Repair )
        {
            const std::optional<RepairTarget>& target     = interface.mRepairTarget;
            const BuildingDefinition*          definition = target ? buildingDefinition( target->mType ) : nullptr;
            if( !context.mPresentation.mCamera.allowsBuildingPlacement() )
                drawDetails( context, "Zoom in to repair a building" );
            else if( !definition )
                drawDetails( context, "Click a damaged building to repair it" );
            else if( target->mDamage <= 0.0 )
                drawDetails( context, "This " + definition->mName + " is not damaged" );
            else if( target->mIsRepaired )
                drawDetails( context, "Click to stop repairing this " + definition->mName );
            else
                drawDetails(
                context, "Click to repair this " + definition->mName + " for "
                         + std::to_string( std::lround( std::ceil( target->mDamage * WorldRules::kRepairCreditsPerHitPoint ) ) ) + " Cr" );
        }
        else if( interface.mAttackTarget )
        {
            const BuildingDefinition* definition = buildingDefinition( interface.mAttackTarget->mType );
            if( definition )
            {
                switch( interface.mAttackTarget->mPermission )
                {
                    case AttackPermission::Granted: drawDetails( context, "Right-click to attack this " + definition->mName ); break;
                    case AttackPermission::NeedsControl:
                        drawDetails( context, "Ctrl + right-click: attack " + definition->mName + " and start a war" );
                        break;
                    case AttackPermission::AtPeace:
                        drawDetails( context, "Not at war with the owner. Declare it with Diplomacy (F)" );
                        break;
                }
            }
        }
        else if( interface.mCancellableBuilding )
        {
            const BuildingDefinition* definition = buildingDefinition( *interface.mCancellableBuilding );
            if( definition )
            {
                drawDetails( context, "Right-click to cancel " + definition->mName + " (progress is lost)" );
            }
        }
        else if( const std::uint32_t factionId = context.mWorld.mLocalFactionId;
                 context.mWorld.localFaction().mResources.isExhausted() && economy::empireOutput( context.mWorld, factionId ).mCredits < 0.0 )
        {
            drawDetails( context, "Out of credits: less output, nothing new can be ordered" );
        }
    }

    void Renderer::drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                                     const ConstructionOrder* order )
    {
        const BuildingDefinition* definition = buildingDefinition( building.mType );
        if( !definition )
            return;
        InfoLines info( mRenderer, context.mBottomPanel.panelRect() );
        info.line( definition->mName, kOwnColor );
        if( order )
        {
            // The first order in the queue is the one being built.
            const bool inProgress = context.mWorld.mConstructionQueues.at( planet.mId ).front().mId == order->mId;
            info.line( inProgress ? "In construction" : "Waiting", kNoticeColor );
        }
        else
        {
            info.line( "Planet " + std::to_string( planet.mId ), kLabelColor );
        }
        info.gap();

        // Actual output here, so planet yield and energy shortages are included.
        const BuildingOutput output = economy::buildingOutput( context.mWorld, planet, *definition );
        const SDL_Color      color  = economy::colonyOutput( context.mWorld, planet ).mEfficiency < 1.0 ? kWarningColor : kOwnColor;
        if( output.mIndustry > 0.0 )
        {
            info.valueLine( "Industry", signedDecimal( output.mIndustry ) + "/s", color );
        }
        if( output.mResearch > 0.0 )
        {
            info.valueLine( "Research", signedDecimal( output.mResearch ) + "/s", color );
        }
        if( output.mCredits > 0.0 )
        {
            info.valueLine( "Credits", signedDecimal( output.mCredits ) + "/s", color );
        }
        if( definition->mEnergySupply > 0 )
        {
            info.valueLine( "Energy", "+" + std::to_string( definition->mEnergySupply ), kOwnColor );
        }
        if( definition->mEnergyDemand > 0 )
        {
            info.valueLine( "Energy", "-" + std::to_string( definition->mEnergyDemand ) );
        }
        if( definition->mUpkeep > 0.0 )
        {
            char upkeep[ 32 ];
            SDL_snprintf( upkeep, sizeof( upkeep ), "-%.2f/s", definition->mUpkeep );
            info.valueLine( "Credits", upkeep );
        }
        if( definition->mHitPoints > 0.0 )
        {
            info.valueLine( "Hull",
                            hitPointText( definition->mHitPoints - building.mDamage ) + "/" + hitPointText( definition->mHitPoints ) );
        }
        if( building.mIsRepaired )
            info.line( "Under repair", kNoticeColor );
        if( definition->mWeaponRange > 0.0 )
        {
            info.valueLine( "Damage", decimal( definition->mShotDamage / definition->mReloadSeconds ) + "/s" );
            info.valueLine( "Range", decimal( definition->mWeaponRange ) );
        }
        if( definition->mShield > 0.0 )
        {
            info.valueLine( "Shield", percent( WorldRules::shieldStrength( context.mWorld, planet ) ) );
        }
        if( definition->mRepairRate > 0.0 )
        {
            info.valueLine( "Repairs",
                            decimal( definition->mRepairRate * economy::colonyOutput( context.mWorld, planet ).mEfficiency ) + "/s" );
        }
        if( definition->mShipRepairRate > 0.0 )
        {
            info.valueLine( "Repairs", decimal( definition->mShipRepairRate ) + "/s" );
        }
    }

    void Renderer::drawBuildingSelection( const GameContext& context )
    {
        const Camera& camera = context.mPresentation.mCamera;
        if( !camera.allowsBuildingPlacement() )
            return;
        const std::uint32_t      planetId   = context.mInterface.mSelectedPlanetId;
        const std::uint32_t      buildingId = context.mInterface.mSelectedBuildingId;
        const Planet*            planet     = context.mWorld.findPlanet( planetId );
        const auto               mapIt      = context.mWorld.mPlanetMaps.find( planetId );
        const ConstructionOrder* order      = context.mWorld.findOrder( planetId, buildingId );
        const BuildingInstance*  building   = order ? &order->mBuilding : context.mWorld.findBuilding( planetId, buildingId );
        if( !planet || !building || mapIt == context.mWorld.mPlanetMaps.end() )
            return;
        const BuildingDefinition* definition = buildingDefinition( building->mType );
        // Meanwhile only the range of the building that is being placed matters.
        if( !context.mInterface.mBuildingPlacementType )
            drawWeaponRange( context, *planet, *building, building->mType );
        if( definition && ( definition->mRepairRate > 0.0 || definition->mShipRepairRate > 0.0 ) )
        {
            drawRange( camera.worldToScreen( planet->mPosition ), ( planet->mRadius + WorldRules::kRepairRange ) * camera.mZoom,
                       { 90, 220, 140, 255 } );
        }
        // Around the picture, which can be larger or smaller than the footprint.
        constexpr float kMargin  = 3.0F;
        const float     tileSize = static_cast<float>( planet->mRadius * 2.0 / mapIt->second.mSize * camera.mZoom );
        const SDL_FRect picture  = pictureArea( spritesOf( context.mWorld, *planet ), building->mType,
                                                buildingArea( *planet, mapIt->second, *building, camera ), tileSize );
        const SDL_FRect marker{ picture.x - kMargin, picture.y - kMargin, picture.w + 2.0F * kMargin, picture.h + 2.0F * kMargin };
        // Only its lines get longer, so that the corners keep their shape.
        constexpr float kMarkerSize   = 48.0F;
        constexpr float kMarkerCorner = 8.0F;
        SDL_RenderTexture9Grid( mRenderer, mInterface.mBuildingSelection, nullptr, kMarkerCorner, kMarkerCorner, kMarkerCorner,
                                kMarkerCorner, std::min( marker.w, marker.h ) / kMarkerSize, &marker );
    }

    void Renderer::drawBuildMenu( const GameContext& context )
    {
        const InterfaceState& interface = context.mInterface;
        const UiRect&         panel     = context.mBottomPanel.panelRect();
        if( !interface.mSelectedShipIds.empty() )
        {
            const auto includes = [ & ]( const auto& matches ) {
                return std::any_of( interface.mSelectedShipIds.begin(), interface.mSelectedShipIds.end(), [ & ]( std::uint32_t shipId ) {
                    const Ship*           ship       = context.mWorld.findShip( shipId );
                    const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
                    return definition && matches( *definition );
                } );
            };
            const bool  colonizes = includes( []( const ShipDefinition& ship ) { return ship.mType == ShipType::ColonyShip; } );
            const bool  fights    = includes( []( const ShipDefinition& ship ) { return ship.isArmed(); } );
            const char* order = interface.mSelectedShipIds.size() > 1 ? "Right-click to send the ships. They discover planets on their way."
                                                                      : "Right-click to send the ship. It discovers planets on its way.";
            drawText( panel.mX + 172.0F, panel.mY + 64.0F, order, kLabelColor );
            if( fights )
                drawText( panel.mX + 172.0F, panel.mY + 80.0F,
                          context.mPresentation.mCamera.allowsBuildingPlacement()
                          ? "Right-click a rival ship or building to attack it. Neutral planets need Ctrl + right-click."
                          : "Right-click a rival ship or planet to attack it. Neutral planets need Ctrl + right-click.",
                          kLabelColor );
            if( colonizes )
                drawText( panel.mX + 172.0F, panel.mY + ( fights ? 96.0F : 80.0F ), "Right-click a free planet to found a colony there.",
                          kLabelColor );
        }
        else if( interface.mConstructionMenu == ConstructionMenu::None )
        {
            drawText( panel.mX + 172.0F, panel.mY + 64.0F,
                      context.mPresentation.mCamera.allowsBuildingPlacement()
                      ? "Click a Command Centre to construct buildings,"
                      : "Zoom in and click a Command Centre to construct buildings,",
                      kLabelColor );
            drawText( panel.mX + 172.0F, panel.mY + 80.0F, "or a Starport for ships.", kLabelColor );
        }
        else if( interface.mConstructionMenu == ConstructionMenu::Ships )
        {
            const BuildingInstance* starport = context.mWorld.findBuilding( interface.mSelectedPlanetId, interface.mSelectedBuildingId );
            const std::vector<InterfaceButton>& buttons = context.mBottomPanel.buttons();
            const auto                          offers  = [ &buttons ]( ShipType type ) {
                return std::any_of( buttons.begin(), buttons.end(),
                                                              [ type ]( const InterfaceButton& button ) { return button.mShipType == type; } );
            };
            const auto shipButtons = std::count_if(
            buttons.begin(), buttons.end(), []( const InterfaceButton& button ) { return button.mAction == InterfaceAction::BuildShip; } );
            const char* first  = "Scouts discover planets, colony ships";
            const char* second = offers( ShipType::Fighter ) ? "settle them, fighters fight rival ships." : "settle them.";
            if( shipButtons == 0 )
            {
                // A conquered Starport may be ahead of the player's own technology.
                first  = "You cannot build ships here yet.";
                second = "Research the technology for them first.";
            }
            else if( starport && starport->mType == BuildingType::LargeStarport )
            {
                first  = "Bombers break towers and battleships,";
                second = "destroyers keep fighters away.";
            }
            const float x = panel.mX + 172.0F + 88.0F * static_cast<float>( shipButtons );
            drawText( x, panel.mY + 64.0F, first, kLabelColor );
            drawText( x, panel.mY + 80.0F, second, kLabelColor );
        }
        const ResourceStock& resources = context.mWorld.localFaction().mResources;
        const bool           queueFull = interface.mConstructionMenu == ConstructionMenu::Ships
                                         ? WorldRules::isShipQueueFull( context.mWorld, interface.mSelectedBuildingId )
                                         : WorldRules::isBuildQueueFull( context.mWorld, interface.mSelectedPlanetId );

        const bool            tooFarAway = !context.mPresentation.mCamera.allowsBuildingPlacement();
        const SpeciesSprites& sprites    = spritesOf( context.mWorld, context.mWorld.mLocalFactionId );

        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            const bool buildsShip = button.mAction == InterfaceAction::BuildShip;
            if( !buildsShip && button.mAction != InterfaceAction::PlaceBuilding )
                continue;
            const bool                active  = button.mBuildingType && interface.mBuildingPlacementType == button.mBuildingType;
            const bool                hovered = isHovered( interface, button );
            const SDL_FRect           frame{ button.mRect.mX, button.mRect.mY, button.mRect.mWidth, button.mRect.mHeight };
            const BuildingDefinition* definition = button.mBuildingType ? buildingDefinition( *button.mBuildingType ) : nullptr;
            const ShipDefinition*     ship       = button.mShipType ? shipDefinition( *button.mShipType ) : nullptr;
            const double              price      = WorldRules::orderPrice( context.mWorld.localFaction(), ship         ? ship->mPrice
                                                                                                          : definition ? definition->mPrice
                                                                                                                       : 0.0 );
            const bool                affordable = resources.mCredits >= price;
            const bool                disabled   = queueFull || resources.isExhausted() || !affordable || ( tooFarAway && !buildsShip );
            SDL_RenderTexture( mRenderer, mInterface.mButtonFrame, nullptr, &frame );

            const float brightness = disabled ? 0.35F : 1.0F;
            if( button.mBuildingType )
            {
                if( const auto sprite = sprites.mBuildings.find( *button.mBuildingType ); sprite != sprites.mBuildings.end() )
                    drawSpriteIcon( sprite->second, 0, frame, brightness );
            }
            if( button.mShipType )
            {
                constexpr int kShipIconHeading = 3; // Towards the lower right, seen from the front.
                if( const auto sprite = sprites.mShips.find( *button.mShipType ); sprite != sprites.mShips.end() )
                    drawSpriteIcon( sprite->second, kShipIconHeading, frame, brightness );
            }
            if( active || hovered )
            {
                if( active )
                    SDL_SetRenderDrawColor( mRenderer, 255, 210, 70, 255 );
                else
                    SDL_SetRenderDrawColor( mRenderer, 110, 130, 220, 255 );
                const SDL_FRect outline{ frame.x - 1.0F, frame.y - 1.0F, frame.w + 2.0F, frame.h + 2.0F };
                SDL_RenderRect( mRenderer, &outline );
            }

            // Small buttons have no room for the units.
            const bool      isNarrow   = frame.w < 56.0F;
            const SDL_Color priceColor = disabled ? kLabelColor : kTextColor;
            std::string     cost;
            if( ship || definition )
            {
                cost = std::to_string( ship ? ship->mIndustryRequired : definition->mIndustryRequired ) + ( isNarrow ? "" : " ind" );
                if( price > 0.0 )
                {
                    const std::string priceText = decimal( price ) + ( isNarrow ? "" : " Cr" );
                    drawText( std::round( frame.x + ( frame.w - textWidth( priceText ) ) * 0.5F ), frame.y + frame.h + 13.0F, priceText,
                              affordable ? priceColor : kWarningColor );
                }
            }
            drawText( std::round( frame.x + ( frame.w - textWidth( cost ) ) * 0.5F ), frame.y + frame.h + ( price > 0.0 ? 2.0F : 5.0F ),
                      cost, priceColor );

            if( !hovered )
                continue;
            if( queueFull )
            {
                drawDetails( context, buildsShip ? std::string( "The queue of this Starport is full" )
                                                 : "Build queue of planet " + std::to_string( interface.mSelectedPlanetId ) + " is full" );
            }
            else if( resources.isExhausted() )
            {
                drawDetails( context, "Nothing new can be ordered without credits" );
            }
            else if( !affordable )
            {
                drawDetails( context, ( ship ? ship->mName : definition->mName ) + ": not enough credits, the price is " + decimal( price )
                                      + " Cr" );
            }
            else if( ship )
            {
                drawDetails( context, describeShip( *ship ) );
            }
            else if( tooFarAway )
            {
                drawDetails( context, "Zoom in to place buildings" );
            }
            else if( definition )
            {
                drawDetails( context, describeBuilding( *definition ) );
            }
        }
    }

    void Renderer::drawBuildQueue( const GameContext& context, const std::vector<std::string>& names )
    {
        const UiRect& panel = context.mBottomPanel.panelRect();
        const float   left  = panel.mX + kInfoLeft;
        if( names.empty() )
        {
            drawText( left, panel.mY + kQueueTop, "No construction", kLabelColor );
            return;
        }
        std::size_t index = 0;
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            // Orders completed since the last layout have no name any more.
            if( button.mAction != InterfaceAction::CancelConstruction || index >= names.size() )
                continue;
            const std::string& name  = names[ index ];
            const float        textY = button.mRect.mY + 2.0F;
            if( index == 0 )
                drawText( left, textY, name, kTextColor );
            else
                drawSmallText( left, textY + 1.0F, name, kLabelColor );
            const bool hovered = isHovered( context.mInterface, button );
            drawTextButton( button, "x", hovered, kWarningColor );
            if( hovered )
            {
                drawDetails( context, "Cancel " + name + " (progress is lost)" );
            }
            ++index;
        }
        if( names.size() > 2 )
        {
            drawSmallText( left, panel.mY + 124.0F, "+" + std::to_string( names.size() - 2 ) + " more", kLabelColor );
        }
    }

    void Renderer::drawDetails( const GameContext& context, const std::string& text )
    {
        const UiRect& panel = context.mBottomPanel.panelRect();
        drawOutlinedText( panel.mX + 160.0F, panel.mY + 10.0F, text, kTextColor );
    }

    void Renderer::drawDiplomacyButtons( const GameContext& context )
    {
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( button.mAction != InterfaceAction::ToggleDiplomacy )
                continue;
            // The second one appears in the panel while a planet of a known faction is selected.
            const bool inTopBar = button.mRect.mY < context.mBottomPanel.topBarRect().mHeight;
            drawTextButton( button, inTopBar ? "Diplomacy (F)" : "Relations with owner", isHovered( context.mInterface, button ),
                            kTextColor );
        }
    }

    void Renderer::drawDiplomacyChoice( const GameContext& context, const InterfaceButton& button )
    {
        const WorldState&   world     = context.mWorld;
        const std::uint32_t factionId = world.mLocalFactionId;
        const Relation*     relation  = diplomacy::findRelation( world, factionId, button.mFactionId );
        if( !relation )
            return;
        const bool  hovered = isHovered( context.mInterface, button );
        std::string text;
        SDL_Color   color = kTextColor;
        switch( button.mAction )
        {
            case InterfaceAction::ChooseAttitude:
                text = attitudeName( button.mAttitude );
                if( button.mAttitude == Attitude::Hostile && context.mInterface.mConfirmingWarWithId == button.mFactionId )
                {
                    text  = "Sure?";
                    color = kWarningColor;
                }
                else if( diplomacy::attitude( world, factionId, button.mFactionId ) == button.mAttitude )
                {
                    color = kOwnColor;
                }
                break;
            case InterfaceAction::ChangePeaceCredits: text = button.mDirection < 0 ? "-" : "+"; break;
            case InterfaceAction::OfferPeace:
                text = "Offer peace";
                {
                    const auto   planned = context.mInterface.mPeaceCredits.find( button.mFactionId );
                    const double credits = planned == context.mInterface.mPeaceCredits.end() ? 0.0 : planned->second;
                    if( relation->mPeaceOffer )
                    {
                        const bool same = relation->mPeaceOffer->mCredits == credits;
                        text            = same ? "Peace offered" : "Change offer";
                        color           = same ? kLabelColor : kTextColor;
                    }
                    if( !diplomacy::canOfferPeace( world, factionId, button.mFactionId, credits ) )
                        color = kDisabledColor;
                }
                break;
            case InterfaceAction::AcceptPeace:
                text = "Accept";
                if( relation->mPeaceOffer && world.localFaction().mResources.mCredits < -relation->mPeaceOffer->mCredits )
                    color = kDisabledColor;
                break;
            case InterfaceAction::DeclinePeace: text = "Decline"; break;
            default: return;
        }
        drawTextButton( button, text, hovered, color );
    }

    void Renderer::drawDiplomacyWindow( const GameContext& context )
    {
        if( context.mInterface.mMode != InterfaceMode::Diplomacy )
            return;
        const WorldState&   world     = context.mWorld;
        const std::uint32_t factionId = world.mLocalFactionId;
        const UiRect&       window    = context.mBottomPanel.windowRect();
        const float         left      = window.mX + 10.0F;
        const float         buttonsX  = window.mX + kDiplomacyButtonsX;
        const float         bottom    = window.mY + window.mHeight;
        drawWindowFrame( window );
        drawText( left, window.mY + 11.0F, "Diplomacy", kTextColor );
        drawText( left, bottom - 30.0F, "The worse attitude of both sides counts. Trade needs both to be friendly.", kLabelColor );
        drawText( left, bottom - 17.0F,
                  "A declared war begins after " + std::to_string( std::lround( diplomacy::kWarWarningSeconds ) )
                  + " seconds, but at once if nothing was settled.",
                  kLabelColor );

        const std::vector<DiplomacyRow> rows = diplomacyRows( world, factionId );
        float                           y    = window.mY + kDiplomacyHeader;
        if( rows.empty() )
        {
            drawText( left, y + 7.0F, "You have not met anyone yet.", kTextColor );
            drawText( left, y + 21.0F, "Send ships to discover other factions.", kLabelColor );
            return;
        }
        drawText( left, window.mY + 32.0F, "Faction", kLabelColor );
        drawText( window.mX + kDiplomacyStandingX, window.mY + 32.0F, "Relation", kLabelColor );
        drawText( buttonsX, window.mY + 32.0F, "Your attitude or offer", kLabelColor );
        for( const DiplomacyRow& row : rows )
        {
            const Faction* other = world.findFaction( row.mFactionId );
            if( other )
            {
                const std::optional<Attitude> theirs = diplomacy::attitude( world, row.mFactionId, factionId );
                drawText( left, y + 9.0F, factionLabel( *other ), kTextColor );
                if( row.mRefusal && row.mRefusal->mPrice )
                    drawText( left, y + 21.0F, "For peace it " + peacePriceText( *row.mRefusal->mPrice ), kNoticeColor );
                else
                    drawText( left, y + 21.0F, std::string( "Attitude to you: " ) + ( theirs ? attitudeName( *theirs ) : "undecided" ),
                              kLabelColor );
                drawText( window.mX + kDiplomacyStandingX, y + 14.0F, standingText( world, row.mFactionId ),
                          standingColor( world, row.mFactionId ) );
            }
            if( row.mStanding == diplomacy::Standing::War )
            {
                double     credits = 0.0;
                const auto planned = context.mInterface.mPeaceCredits.find( row.mFactionId );
                if( row.mOffersPeace )
                    credits = -diplomacy::findRelation( world, factionId, row.mFactionId )->mPeaceOffer->mCredits;
                else if( planned != context.mInterface.mPeaceCredits.end() )
                    credits = planned->second;
                const std::string amount = std::to_string( std::lround( std::abs( credits ) ) );
                const std::string text   = credits > 0.0 ? "Give " + amount : credits < 0.0 ? "Get " + amount : "No credits";
                drawText( std::round( buttonsX + ( kDiplomacyCreditWidth - textWidth( text ) ) * 0.5F ), y + 14.0F, text, kTextColor );
            }
            y += kWindowRowSpacing;
        }
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( context.mBottomPanel.windowContains( button.mRect.mX, button.mRect.mY ) )
                drawDiplomacyChoice( context, button );
        }
    }

    void Renderer::drawInfoBox( const GameContext& context )
    {
        const WorldState& world = context.mWorld;
        if( !context.mInterface.mSelectedShipIds.empty() )
        {
            if( context.mInterface.mSelectedShipIds.size() > 1 )
                drawShipsInfo( context );
            else if( const Ship* ship = world.findShip( context.mInterface.mSelectedShipIds.front() ) )
                drawShipInfo( context, *ship );
            return;
        }
        const Planet* planet = world.findPlanet( context.mInterface.mSelectedPlanetId );
        if( !planet )
            return;

        const std::uint32_t      buildingId = context.mInterface.mSelectedBuildingId;
        const ConstructionOrder* order      = world.findOrder( planet->mId, buildingId );
        const BuildingInstance*  building   = order ? &order->mBuilding : world.findBuilding( planet->mId, buildingId );
        if( building )
        {
            drawBuildingInfo( context, *planet, *building, order );
            if( !order && buildsShips( building->mType ) )
            {
                std::vector<std::string> names;
                const auto               queueIt = world.mShipQueues.find( building->mId );
                if( queueIt != world.mShipQueues.end() )
                {
                    for( const ShipOrder& shipOrder : queueIt->second )
                    {
                        const ShipDefinition* definition = shipDefinition( shipOrder.mType );
                        names.push_back( definition ? definition->mName : "Ship" );
                    }
                }
                drawBuildQueue( context, names );
            }
            return;
        }
        drawPlanetInfo( context, *planet );
        if( planet->mOwnerFactionId == world.mLocalFactionId )
        {
            std::vector<std::string> names;
            const auto               queueIt = world.mConstructionQueues.find( planet->mId );
            if( queueIt != world.mConstructionQueues.end() )
            {
                for( const ConstructionOrder& queued : queueIt->second )
                {
                    const BuildingDefinition* definition = buildingDefinition( queued.mBuildingType );
                    names.push_back( definition ? definition->mName : "Building" );
                }
            }
            drawBuildQueue( context, names );
        }
    }

    void Renderer::drawInterface( const GameContext& context )
    {
        drawTopBar( context );
        drawMinimap( context );

        const UiRect& panel      = context.mBottomPanel.panelRect();
        float         leftWidth  = 0.0F;
        float         rightWidth = 0.0F;
        SDL_GetTextureSize( mInterface.mBottomLeft, &leftWidth, nullptr );
        SDL_GetTextureSize( mInterface.mBottomRight, &rightWidth, nullptr );
        const SDL_FRect left{ panel.mX, panel.mY, leftWidth, panel.mHeight };
        const SDL_FRect middle{ panel.mX + leftWidth, panel.mY, std::max( panel.mWidth - leftWidth - rightWidth, 0.0F ), panel.mHeight };
        const SDL_FRect right{ panel.mX + panel.mWidth - rightWidth, panel.mY, rightWidth, panel.mHeight };
        SDL_RenderTexture( mRenderer, mInterface.mBottomMiddle, nullptr, &middle );
        SDL_RenderTexture( mRenderer, mInterface.mBottomRight, nullptr, &right );
        SDL_RenderTexture( mRenderer, mInterface.mBottomLeft, nullptr, &left );

        drawInfoBox( context );
        drawBuildMenu( context );
        drawActionHint( context );
        drawTradeButtons( context );
        drawDiplomacyButtons( context );
        drawNotices( context );
        drawResearchWindow( context );
        drawTradeWindow( context );
        drawDiplomacyWindow( context );
        drawResultWindow( context );
    }

    void Renderer::drawMinimap( const GameContext& context )
    {
        const UiRect& rect = context.mBottomPanel.minimapRect();
        if( rect.mWidth <= 0.0F )
            return;
        const WorldState& world  = context.mWorld;
        const Camera&     camera = context.mPresentation.mCamera;
        const ViewArea    shown  = viewArea( world, world.mLocalFactionId );
        const double      scale  = rect.mWidth / ( 2.0 * shown.mHalfExtent.mX );
        const auto        toMap  = [ & ]( const Vec2& position ) {
            return SDL_FPoint{ rect.mX + static_cast<float>( ( position.mX - shown.mCenter.mX + shown.mHalfExtent.mX ) * scale ),
                               rect.mY + static_cast<float>( ( position.mY - shown.mCenter.mY + shown.mHalfExtent.mY ) * scale ) };
        };
        const auto drawDot = [ & ]( const Vec2& position, float size, SDL_Color color ) {
            const SDL_FPoint point = toMap( position );
            const SDL_FRect  dot{ std::round( point.x - size * 0.5F ), std::round( point.y - size * 0.5F ), size, size };
            SDL_SetRenderDrawColor( mRenderer, color.r, color.g, color.b, color.a );
            SDL_RenderFillRect( mRenderer, &dot );
        };

        const SDL_FRect area{ rect.mX, rect.mY, rect.mWidth, rect.mHeight };
        SDL_SetRenderDrawColor( mRenderer, 5, 8, 20, 255 );
        SDL_RenderFillRect( mRenderer, &area );
        // Not everything lies inside the shown part of the galaxy.
        const SDL_Rect clip{ static_cast<int>( area.x ), static_cast<int>( area.y ), static_cast<int>( area.w ),
                             static_cast<int>( area.h ) };
        SDL_SetRenderClipRect( mRenderer, &clip );
        for( const Planet& planet : world.mGalaxy.planets() )
        {
            if( !hasDiscovered( world.localFaction(), planet.mId ) )
                continue;
            const Faction*  owner = world.findFaction( planet.mOwnerFactionId );
            const SDL_Color color = !owner                                ? kLabelColor
                                    : owner->mId == world.mLocalFactionId ? kOwnColor
                                                                          : standingColor( world, owner->mId );
            drawDot( planet.mPosition, std::max( std::round( static_cast<float>( planet.mRadius * 2.0 * scale ) ), 4.0F ), color );
        }
        const ExploredMap& explored = world.localFaction().mExplored;
        const SDL_FPoint   origin   = toMap( explored.mOrigin );
        const SDL_FRect    fog{ origin.x, origin.y, static_cast<float>( explored.mWidth * explored.mCellSize * scale ),
                             static_cast<float>( explored.mHeight * explored.mCellSize * scale ) };
        SDL_RenderTexture( mRenderer, mFog, nullptr, &fog );
        for( const auto& [ shipId, ship ] : world.mShips )
        {
            (void)shipId;
            const bool own = ship.mFactionId == world.mLocalFactionId;
            if( own || WorldRules::isInSight( world, world.mLocalFactionId, ship.mPosition ) )
                drawDot( ship.mPosition, 3.0F, own ? kTextColor : standingColor( world, ship.mFactionId ) );
        }

        SDL_SetRenderClipRect( mRenderer, nullptr );

        // The visible part of the galaxy, cut off at the map's border.
        const SDL_FPoint upperLeft  = toMap( camera.screenToWorld( { 0.0, 0.0 } ) );
        const SDL_FPoint lowerRight = toMap(
        camera.screenToWorld( { static_cast<double>( camera.mScreenWidth ), static_cast<double>( camera.mScreenHeight ) } ) );
        const float     left = std::clamp( upperLeft.x, area.x, area.x + area.w );
        const float     top  = std::clamp( upperLeft.y, area.y, area.y + area.h );
        const SDL_FRect view{ left, top, std::clamp( lowerRight.x, area.x, area.x + area.w ) - left,
                              std::clamp( lowerRight.y, area.y, area.y + area.h ) - top };
        SDL_SetRenderDrawColor( mRenderer, kNoticeColor.r, kNoticeColor.g, kNoticeColor.b, 255 );
        SDL_RenderRect( mRenderer, &view );

        // Bevelled frame in the greys of the panel graphics.
        for( const auto& [ distance, grey ] : { std::pair<float, Uint8>{ 1.0F, 70 }, { 2.0F, 150 }, { 3.0F, 215 }, { 4.0F, 60 } } )
        {
            const SDL_FRect frame{ area.x - distance, area.y - distance, area.w + 2.0F * distance, area.h + 2.0F * distance };
            SDL_SetRenderDrawColor( mRenderer, grey, grey, grey, 255 );
            SDL_RenderRect( mRenderer, &frame );
        }
    }

    void Renderer::drawNotices( const GameContext& context )
    {
        const std::vector<UiRect>& rects = context.mBottomPanel.noticeRects();
        for( std::size_t i = 0; i < std::min( rects.size(), context.mNotices.size() ); ++i )
        {
            const Notice&  notice = context.mNotices[ i ];
            const Faction* other  = context.mWorld.findFaction( notice.mSubject.mFactionId );
            drawWindowFrame( rects[ i ] );
            const SDL_Color color = notice.mType == NoticeType::Urgent ? kWarningColor
                                    : notice.mType == NoticeType::Info ? kTextColor
                                                                       : kNoticeColor;
            drawText( rects[ i ].mX + 8.0F, rects[ i ].mY + 7.0F, notice.mText, color );
            if( !other )
                continue;
            const std::uint32_t planetId = notice.mSubject.mPlanetId;
            drawText( rects[ i ].mX + 8.0F, rects[ i ].mY + 20.0F,
                      planetId != 0 ? "Planet " + std::to_string( planetId ) + ", " + other->mName : factionLabel( *other ), kTextColor );
        }
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            const bool onNotice = std::any_of( rects.begin(), rects.end(), [ &button ]( const UiRect& rect ) {
                return button.mRect.mX > rect.mX && button.mRect.mX < rect.mX + rect.mWidth && button.mRect.mY > rect.mY
                       && button.mRect.mY < rect.mY + rect.mHeight;
            } );
            if( onNotice )
                drawDiplomacyChoice( context, button );
        }
    }

    void Renderer::drawOutlinedText( float x, float y, const std::string& text, SDL_Color color )
    {
        constexpr SDL_Color kOutline{ 10, 12, 30, 255 };
        for( float dx : { -1.0F, 0.0F, 1.0F } )
        {
            for( float dy : { -1.0F, 0.0F, 1.0F } )
            {
                if( dx != 0.0F || dy != 0.0F )
                    drawText( x + dx, y + dy, text, kOutline );
            }
        }
        drawText( x, y, text, color );
    }

    void Renderer::drawPlanetInfo( const GameContext& context, const Planet& planet )
    {
        const WorldState& world = context.mWorld;
        InfoLines         info( mRenderer, context.mBottomPanel.panelRect() );
        const bool        own     = planet.mOwnerFactionId == world.mLocalFactionId;
        const Species&    species = world.localFaction().mSpecies;
        info.line( "Planet " + std::to_string( planet.mId ), own ? kOwnColor : kTextColor );
        if( own && !world.hasBuilding( planet.mId, BuildingType::CommandCenter ) )
            info.line( "Centre lost", kWarningColor );
        else
            info.line( planetTypeName( planet.mType ), kLabelColor );
        if( planet.mOwnerFactionId == 0 )
        {
            info.line( "Unclaimed", kTextColor );
            info.gap();
            info.valueLine( "Fit", economy::suitabilityName( economy::suitability( species, planet.mType ) ) );
            // How well buildings would work here compared with an average homeworld.
            const economy::PlanetYield yield = economy::planetYield( species, planet );
            info.valueLine( "Industry", percent( yield.mIndustry ) );
            info.valueLine( "Research", percent( yield.mResearch ) );
            info.valueLine( "Credits", percent( yield.mCredits ) );
            info.valueLine( "Energy", std::to_string( planet.mBaseEnergy ) );
            // Left behind by the last owner; they go to whoever settles here.
            const auto buildingsIt = world.mBuildings.find( planet.mId );
            if( buildingsIt != world.mBuildings.end() && !buildingsIt->second.empty() )
                info.valueLine( "Buildings", std::to_string( buildingsIt->second.size() ), kOwnColor );
            return;
        }
        if( !own )
        {
            // What a rival planet reveals is an open design question; show no numbers.
            const Faction* owner = world.findFaction( planet.mOwnerFactionId );
            if( !owner )
                return;
            info.line( owner->mName, kTextColor );
            info.line( standingText( world, owner->mId ), standingColor( world, owner->mId ) );
            return;
        }
        const economy::ColonyOutput output = economy::colonyOutput( world, planet );
        info.valueLine( "Credits", signedDecimal( output.mCredits - output.mUpkeep ) + "/s",
                        output.mEnergyShare < 1.0 ? kWarningColor : kTextColor );

        info.gap();
        // Missing energy or credits slow the output, so mark what they reduce.
        const SDL_Color color = output.mEfficiency < 1.0 ? kWarningColor : kTextColor;
        const bool      buys  = trade::industryBalance( world, planet.mId ) > 0.0;
        info.valueLine( "Industry", decimal( constructionIndustry( world, planet ) ) + "/s", buys ? kOwnColor : color );
        info.valueLine( "Energy", std::to_string( output.mEnergyDemand ) + "/" + std::to_string( output.mEnergySupply ),
                        output.mEnergyShare < 1.0 ? kWarningColor : kTextColor );
        info.valueLine( "Research", decimal( output.mResearch ) + "/s", color );
    }

    void Renderer::drawPlanetOverviews( const GameContext& context )
    {
        const Camera& camera = context.mPresentation.mCamera;
        // Like the selection ring, this belongs to the galaxy overview only.
        if( !camera.showsGalaxy() )
            return;
        constexpr float kLineHeight = 11.0F;
        constexpr float kPadding    = 4.0F;
        constexpr float kWidth      = 12.0F * kGlyphSize + 2.0F * kPadding;
        constexpr float kHeight     = 4.0F * kLineHeight + 2.0F * kPadding - 3.0F;

        for( const Planet& planet : context.mWorld.mGalaxy.planets() )
        {
            const Vec2 screen = camera.worldToScreen( planet.mPosition );
            if( planet.mOwnerFactionId != context.mWorld.mLocalFactionId )
            {
                const Faction* owner = context.mWorld.findFaction( planet.mOwnerFactionId );
                if( owner && hasDiscovered( context.mWorld.localFaction(), planet.mId ) )
                {
                    drawOutlinedText( std::round( static_cast<float>( screen.mX ) - textWidth( owner->mName ) * 0.5F ),
                                      std::round( static_cast<float>( screen.mY + planet.mRadius * camera.mZoom ) + 8.0F ), owner->mName,
                                      standingColor( context.mWorld, owner->mId ) );
                }
                continue;
            }
            const SDL_FRect plate{ std::round( static_cast<float>( screen.mX ) - kWidth * 0.5F ),
                                   std::round( static_cast<float>( screen.mY + planet.mRadius * camera.mZoom ) + 6.0F ), kWidth, kHeight };
            SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_BLEND );
            SDL_SetRenderDrawColor( mRenderer, 8, 10, 28, 170 );
            SDL_RenderFillRect( mRenderer, &plate );
            SDL_SetRenderDrawBlendMode( mRenderer, SDL_BLENDMODE_NONE );

            const economy::ColonyOutput output = economy::colonyOutput( context.mWorld, planet );
            const SDL_Color             color  = output.mEfficiency < 1.0 ? kWarningColor : kTextColor;
            float                       y      = plate.y + kPadding;
            const auto                  line   = [ & ]( const std::string& label, const std::string& value ) {
                drawText( plate.x + kPadding, y, label, kLabelColor );
                drawText( plate.x + kWidth - kPadding - textWidth( value ), y, value, color );
                y += kLineHeight;
            };
            line( "Cr", signedDecimal( output.mCredits - output.mUpkeep ) );
            line( "Ind", decimal( constructionIndustry( context.mWorld, planet ) ) );
            line( "Res", decimal( output.mResearch ) );
            line( "En", std::to_string( output.mEnergyDemand ) + "/" + std::to_string( output.mEnergySupply ) );
        }
    }

    void Renderer::drawPlanetSelection( const GameContext& context )
    {
        const Camera& camera = context.mPresentation.mCamera;
        // The ring belongs to the galaxy overview; hide it once zooming in starts.
        if( !camera.showsGalaxy() || !context.mInterface.mSelectedShipIds.empty() )
            return;
        const Planet* planet = context.mWorld.findPlanet( context.mInterface.mSelectedPlanetId );
        if( !planet )
            return;
        const Vec2      screen = camera.worldToScreen( planet->mPosition );
        const float     size   = static_cast<float>( planet->mRadius * 2.0 * camera.mZoom * 1.2 );
        const SDL_FRect ring{ static_cast<float>( screen.mX ) - size * 0.5F, static_cast<float>( screen.mY ) - size * 0.5F, size, size };
        SDL_RenderTexture( mRenderer, mInterface.mPlanetSelection, nullptr, &ring );
    }

    void Renderer::drawResearchButton( const GameContext& context )
    {
        const Faction&                           faction      = context.mWorld.localFaction();
        const std::vector<TechnologyDefinition>& technologies = technologyDefinitions();
        std::string                              text         = "Choose research (R)";
        SDL_Color                                color        = kNoticeColor;
        if( faction.mTechnologies.size() == technologies.size() )
        {
            text  = "All research completed";
            color = kLabelColor;
        }
        else if( faction.mCurrentResearch )
        {
            const TechnologyDefinition* definition = technologyDefinition( *faction.mCurrentResearch );
            if( !definition )
                return;
            text  = "Research: " + definition->mName + " " + researchProgress( faction, *definition );
            color = kTextColor;
        }
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( button.mAction != InterfaceAction::ToggleResearch )
                continue;
            drawTextButton( button, text, isHovered( context.mInterface, button ), color );
        }
    }

    void Renderer::drawResearchWindow( const GameContext& context )
    {
        if( context.mInterface.mMode != InterfaceMode::Research )
            return;
        const UiRect& window = context.mBottomPanel.windowRect();
        drawWindowFrame( window );

        const Faction& faction = context.mWorld.localFaction();
        drawText( window.mX + 10.0F, window.mY + 11.0F, "Research", kTextColor );
        const std::string rate = signedDecimal( economy::empireOutput( context.mWorld, faction.mId ).mResearch
                                                + trade::researchBalance( context.mWorld, faction.mId ) )
                                 + "/s";
        drawText( window.mX + window.mWidth - 10.0F - textWidth( rate ), window.mY + 11.0F, rate, kTextColor );

        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( button.mAction != InterfaceAction::SelectResearch || !button.mTechnology )
                continue;
            const TechnologyDefinition* definition = technologyDefinition( *button.mTechnology );
            if( !definition )
                continue;
            const bool current   = faction.mCurrentResearch == button.mTechnology;
            const bool available = canResearch( faction, *button.mTechnology );

            std::string status      = std::to_string( definition->mResearchRequired ) + " RP";
            SDL_Color   statusColor = kTextColor;
            if( hasTechnology( faction, *button.mTechnology ) )
            {
                status      = "Researched";
                statusColor = kOwnColor;
            }
            else if( current )
            {
                status      = researchProgress( faction, *definition ) + " of " + status;
                statusColor = kNoticeColor;
            }
            else if( !available && definition->mPrerequisite )
            {
                const TechnologyDefinition* needed = technologyDefinition( *definition->mPrerequisite );
                if( needed )
                    status += ", needs " + needed->mName;
                statusColor = kLabelColor;
            }

            // Only rows that can be picked react to the pointer.
            drawTextButton( button, "", available && isHovered( context.mInterface, button ), kTextColor );
            const float left  = button.mRect.mX + 8.0F;
            const float right = button.mRect.mX + button.mRect.mWidth - 8.0F;
            drawText( left, button.mRect.mY + 7.0F, definition->mName, available ? kTextColor : kLabelColor );
            drawText( right - textWidth( status ), button.mRect.mY + 7.0F, status, statusColor );
            drawText( left, button.mRect.mY + 21.0F, definition->mDescription, kLabelColor );
        }
    }

    void Renderer::drawResultWindow( const GameContext& context )
    {
        if( !context.mResult )
            return;
        const WorldState& world   = context.mWorld;
        const bool        victory = world.resultFor( world.mLocalFactionId ) == MatchResult::Victory;
        const UiRect&     window  = context.mResult->mScreen.windowRect();
        drawWindowFrame( window );

        const Faction* winner = world.findFaction( world.mWinnerFactionId );
        std::string    text   = "You are the master of the galaxy.";
        if( !victory )
            text = winner ? winner->mName + " has conquered the galaxy." : "You have lost your last planet and colony ship.";
        const float centerX = window.mX + window.mWidth * 0.5F;
        drawScaledText( centerX, window.mY + 24.0F, 5, victory ? "VICTORY" : "DEFEAT", victory ? kOwnColor : kWarningColor );
        drawScaledText( centerX, window.mY + 84.0F, 1, text, kTextColor );
        const int         seconds = static_cast<int>( world.mElapsedSeconds );
        const std::string rest    = std::to_string( seconds % 60 );
        drawScaledText( centerX, window.mY + 104.0F, 1,
                        "Match time " + std::to_string( seconds / 60 ) + ":" + ( rest.size() < 2 ? "0" : "" ) + rest, kLabelColor );

        for( const ResultButton& button : context.mResult->mScreen.buttons() )
        {
            const SDL_FRect rect{ button.mRect.mX, button.mRect.mY, button.mRect.mWidth, button.mRect.mHeight };
            if( context.mResult->mHoveredAction == button.mAction )
                SDL_SetRenderDrawColor( mRenderer, 60, 75, 150, 255 );
            else
                SDL_SetRenderDrawColor( mRenderer, 30, 36, 72, 255 );
            SDL_RenderFillRect( mRenderer, &rect );
            SDL_SetRenderDrawColor( mRenderer, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
            SDL_RenderRect( mRenderer, &rect );
            const std::string name = button.mAction == ResultAction::MainMenu ? "Main menu" : victory ? "Keep playing" : "Keep watching";
            drawScaledText( rect.x + rect.w * 0.5F, rect.y + ( rect.h - 2.0F * kGlyphSize ) * 0.5F, 2, name, kTextColor );
        }
    }

    void Renderer::drawShipInfo( const GameContext& context, const Ship& ship )
    {
        InfoLines info( mRenderer, context.mBottomPanel.panelRect() );
        info.line( ship.mName, kOwnColor );
        info.line( ship.mTargetShipId != 0 || ship.mAttackedPlanetId != 0  ? "Attacking"
                   : ship.mTargetPlanetId != 0                             ? "To planet " + std::to_string( ship.mTargetPlanetId )
                     : ship.mHasDestination                                ? "Under way"
                       : WorldRules::isUnderRepair( context.mWorld, ship ) ? "Under repair"
                                                                           : "Waiting",
                   ship.mHasDestination || ship.mTargetShipId != 0 || ship.mAttackedPlanetId != 0 ? kNoticeColor : kLabelColor );
        info.gap();
        if( const ShipDefinition* definition = shipDefinition( ship.mType ) )
        {
            info.valueLine( "Hull", hitPointText( ship.mHitPoints ) + "/" + hitPointText( definition->mHitPoints ) );
            if( definition->mWeaponRange > 0.0 )
            {
                info.valueLine( "Damage", decimal( definition->mShotDamage / definition->mReloadSeconds ) + "/s" );
                info.valueLine( "Range", decimal( definition->mWeaponRange ) );
                if( definition->mStrongAgainst )
                    info.valueLine( "Beats", shipDefinition( *definition->mStrongAgainst )->mName );
            }
        }
        info.valueLine( "Speed", decimal( ship.mSpeed ) );
        info.valueLine( "Sensors", decimal( ship.mSensorRange ) );
        if( const ShipDefinition* definition = shipDefinition( ship.mType ) )
            info.valueLine( "Credits", signedDecimal( -definition->mUpkeep ) + "/s" );
    }

    void Renderer::drawShipsInfo( const GameContext& context )
    {
        std::map<ShipType, int> counts;
        double                  hitPoints = 0.0;
        double                  maximum   = 0.0;
        double                  speed     = 0.0;
        double                  upkeep    = 0.0;
        int                     total     = 0;
        for( const std::uint32_t shipId : context.mInterface.mSelectedShipIds )
        {
            const Ship*           ship       = context.mWorld.findShip( shipId );
            const ShipDefinition* definition = ship ? shipDefinition( ship->mType ) : nullptr;
            if( !definition )
                continue;
            ++counts[ ship->mType ];
            hitPoints += ship->mHitPoints;
            maximum += definition->mHitPoints;
            upkeep += definition->mUpkeep;
            speed = total == 0 ? ship->mSpeed : std::min( speed, ship->mSpeed );
            ++total;
        }
        InfoLines info( mRenderer, context.mBottomPanel.panelRect() );
        info.line( std::to_string( total ) + " ships", kOwnColor );
        info.gap();
        for( const auto& [ type, count ] : counts )
            info.valueLine( shipDefinition( type )->mName, std::to_string( count ) );
        info.gap();
        info.valueLine( "Hull", hitPointText( hitPoints ) + "/" + hitPointText( maximum ) );
        info.valueLine( "Slowest", decimal( speed ) );
        info.valueLine( "Credits", signedDecimal( -upkeep ) + "/s" );
    }

    void Renderer::drawSmallText( float x, float y, const std::string& text, SDL_Color color )
    {
        // The built-in pixel font loses whole rows when it is drawn at a smaller
        // scale, so draw it at full size first and shrink the result smoothly.
        constexpr float kScale = 0.85F;
        SDL_SetRenderTarget( mRenderer, mInterface.mSmallText );
        SDL_SetRenderDrawColor( mRenderer, 0, 0, 0, 0 );
        SDL_RenderClear( mRenderer );
        drawText( 0.0F, 0.0F, text, color );
        SDL_SetRenderTarget( mRenderer, nullptr );

        const SDL_FRect source{ 0.0F, 0.0F, std::min( textWidth( text ), kSmallTextMaxWidth ), kGlyphSize };
        const SDL_FRect destination{ x, y, source.w * kScale, source.h * kScale };
        SDL_RenderTexture( mRenderer, mInterface.mSmallText, &source, &destination );
    }

    void Renderer::drawText( float x, float y, const std::string& text, SDL_Color color )
    {
        SDL_SetRenderDrawColor( mRenderer, color.r, color.g, color.b, color.a );
        SDL_RenderDebugText( mRenderer, x, y, text.c_str() );
    }

    void Renderer::drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color )
    {
        const SDL_FRect rect{ button.mRect.mX, button.mRect.mY, button.mRect.mWidth, button.mRect.mHeight };
        if( hovered )
            SDL_SetRenderDrawColor( mRenderer, 60, 75, 150, 255 );
        else
            SDL_SetRenderDrawColor( mRenderer, 30, 36, 72, 255 );
        SDL_RenderFillRect( mRenderer, &rect );
        SDL_SetRenderDrawColor( mRenderer, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( mRenderer, &rect );
        drawText( std::round( rect.x + ( rect.w - textWidth( text ) ) * 0.5F ), std::round( rect.y + ( rect.h - kGlyphSize ) * 0.5F ), text,
                  color );
    }

    void Renderer::drawTopBar( const GameContext& context )
    {
        const UiRect& bar       = context.mBottomPanel.topBarRect();
        float         leftWidth = 0.0F;
        SDL_GetTextureSize( mInterface.mTop, &leftWidth, nullptr );
        const SDL_FRect left{ bar.mX, bar.mY, leftWidth, bar.mHeight };
        const SDL_FRect rest{ bar.mX + leftWidth, bar.mY, std::max( bar.mWidth - leftWidth, 0.0F ), bar.mHeight };
        SDL_RenderTexture( mRenderer, mInterface.mTopRight, nullptr, &rest );
        SDL_RenderTexture( mRenderer, mInterface.mTop, nullptr, &left );

        const Faction&              faction    = context.mWorld.localFaction();
        const economy::EmpireOutput output     = economy::empireOutput( context.mWorld, faction.mId );
        const double                income     = output.mCredits + trade::creditBalance( context.mWorld, faction.mId );
        const auto                  valueColor = []( double value ) { return value < 0.0 ? kWarningColor : kTextColor; };
        const auto                  drawSlot   = [ & ]( std::size_t slot, const std::string& text, SDL_Color color ) {
            drawOutlinedText( std::round( bar.mX + kTopSlotX[ slot ] + ( kTopSlotWidth - textWidth( text ) ) * 0.5F ), bar.mY + 6.0F, text,
                                                 color );
        };
        drawSlot( 0, credits( faction.mResources.mCredits ), faction.mResources.isExhausted() ? kWarningColor : kTextColor );
        drawSlot( 1, signedDecimal( income ) + "/s", valueColor( income ) );
        drawSlot( 2, std::to_string( static_cast<long>( faction.mResearchPoints ) ) + " RP", kTextColor );
        drawResearchButton( context );
    }

    void Renderer::drawTradeButtons( const GameContext& context )
    {
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            if( button.mAction != InterfaceAction::ToggleTrade )
                continue;
            // The second one appears in the panel while a trading partner is selected.
            const bool inTopBar = button.mRect.mY < context.mBottomPanel.topBarRect().mHeight;
            drawTextButton( button, inTopBar ? "Trade (T)" : "Trade with this planet", isHovered( context.mInterface, button ), kTextColor );
        }
    }

    void Renderer::drawTradeOffer( const GameContext& context, const TradeRow& row, float y )
    {
        const WorldState& world  = context.mWorld;
        const Planet*     planet = world.findPlanet( row.mPlanetId );
        const float       window = context.mBottomPanel.windowRect().mX;
        const double      offer  = planet ? planet->mIndustryOffer : world.localFaction().mResearchOffer;
        const double      price  = planet ? planet->mIndustryPrice : world.localFaction().mResearchPrice;
        const double      output = planet ? economy::colonyOutput( world, *planet ).mIndustry
                                          : economy::empireOutput( world, world.mLocalFactionId ).mResearch;
        const auto        centre = [ & ]( float x, float width, const std::string& text ) {
            drawText( std::round( window + x + ( width - textWidth( text ) ) * 0.5F ), y + 5.0F, text,
                      offer > 0.0 ? kTextColor : kLabelColor );
        };
        drawText( window + 10.0F, y, planet ? "Planet " + std::to_string( planet->mId ) : "Research",
                  planet && planet->mId == context.mInterface.mSelectedPlanetId ? kNoticeColor : kTextColor );
        drawText( window + 10.0F, y + 12.0F, "produces " + decimal( output ) + "/s", kLabelColor );
        centre( kTradeAmountX, kTradeAmountWidth, decimal( offer ) + "/s" );
        centre( kTradePriceX, kTradePriceWidth, decimal( price ) + " Cr" );

        std::size_t buyers   = 0;
        double      sold     = 0.0;
        std::string buyer    = "-";
        const auto  addBuyer = [ & ]( std::uint32_t factionId, double amount ) {
            const Faction* faction = world.findFaction( factionId );
            ++buyers;
            sold += amount;
            buyer = buyers == 1 && faction ? faction->mName : std::to_string( buyers ) + " factions";
        };
        const std::vector<trade::RouteState> states = planet ? trade::routeStates( world ) : trade::researchRouteStates( world );
        for( std::size_t i = 0; i < states.size(); ++i )
        {
            if( planet && world.mTradeRoutes[ i ].mSellerPlanetId == planet->mId )
                addBuyer( world.mTradeRoutes[ i ].mBuyerFactionId, states[ i ].mAmount );
            else if( !planet && world.mResearchRoutes[ i ].mSellerFactionId == row.mFactionId )
                addBuyer( world.mResearchRoutes[ i ].mBuyerFactionId, states[ i ].mAmount );
        }
        centre( kTradeReceiverX, kTradeReceiverWidth, buyer );
        if( offer <= 0.0 )
        {
            drawText( window + kTradeStateX, y + 5.0F, "Not for sale", kLabelColor );
            return;
        }
        drawText( window + kTradeStateX, y, decimal( sold ) + "/s for " + decimal( sold * price ), kTextColor );
        drawText( window + kTradeStateX, y + 12.0F,
                  sold > 0.0   ? "Running"
                  : buyers > 0 ? "Paused"
                               : "No buyer yet",
                  sold > 0.0 ? kOwnColor : kNoticeColor );
    }

    void Renderer::drawTradePages( const GameContext& context )
    {
        const BottomPanel& panel = context.mBottomPanel;
        const bool         sells = context.mInterface.mSellsIndustry;
        for( const InterfaceButton& button : panel.buttons() )
        {
            const bool hovered = isHovered( context.mInterface, button );
            if( button.mAction == InterfaceAction::ShowPurchases )
                drawTextButton( button, "Buy", hovered, sells ? kTextColor : kNoticeColor );
            else if( button.mAction == InterfaceAction::ShowOffers )
                drawTextButton( button, "Sell", hovered, sells ? kNoticeColor : kTextColor );
            else if( button.mAction == InterfaceAction::TurnTradePage )
                drawTextButton( button, button.mDirection < 0 ? "<" : ">", hovered, kTextColor );
        }
        if( panel.tradePageCount() < 2 )
            return;
        const std::string page = std::to_string( panel.tradePage() + 1 ) + " of " + std::to_string( panel.tradePageCount() );
        drawText( std::round( panel.windowRect().mX + kTradePageX + ( kTradePageWidth - textWidth( page ) ) * 0.5F ),
                  panel.windowRect().mY + 11.0F, page, kTextColor );
    }

    void Renderer::drawTradePurchase( const GameContext& context, const TradeRow& row, float y )
    {
        const WorldState&   world     = context.mWorld;
        const std::uint32_t factionId = world.mLocalFactionId;
        const Planet*       planet    = world.findPlanet( row.mPlanetId );
        const Faction*      seller    = world.findFaction( row.mFactionId );
        if( !seller )
            return;

        // What is ordered and offered, where it goes, and what the route does.
        double                           wanted = 0.0;
        double                           offer  = 0.0;
        double                           price  = seller->mResearchPrice;
        std::string                      goesTo = "Your empire";
        std::optional<trade::RouteState> state;
        if( planet )
        {
            const SetTradeRoute current = currentTrade( world, factionId, planet->mId );
            wanted                      = current.mAmount;
            offer                       = trade::offeredIndustry( world, *planet );
            price                       = planet->mIndustryPrice;
            goesTo                      = current.mReceiverPlanetId != 0 ? "Planet " + std::to_string( current.mReceiverPlanetId ) : "-";
            if( const TradeRoute* route = trade::findRoute( world, factionId, planet->mId ) )
                state = trade::routeStates( world )[ static_cast<std::size_t>( route - world.mTradeRoutes.data() ) ];
        }
        else
        {
            offer = trade::offeredResearch( world, *seller );
            if( const ResearchRoute* route = trade::findResearchRoute( world, factionId, seller->mId ) )
            {
                wanted = route->mAmount;
                state  = trade::researchRouteStates( world )[ static_cast<std::size_t>( route - world.mResearchRoutes.data() ) ];
            }
        }

        const float window = context.mBottomPanel.windowRect().mX;
        const auto  centre = [ & ]( float x, float width, const std::string& text ) {
            drawText( std::round( window + x + ( width - textWidth( text ) ) * 0.5F ), y + 5.0F, text,
                      wanted > 0.0 ? kTextColor : kLabelColor );
        };
        // Neutral factions of the same biome share their name, so the label has the planet.
        drawText( window + 10.0F, y, planet ? "Planet " + std::to_string( planet->mId ) + ", " + seller->mName : factionLabel( *seller ),
                  planet && planet->mId == context.mInterface.mSelectedPlanetId ? kNoticeColor : kTextColor );
        drawText( window + 10.0F, y + 12.0F, std::string( planet ? "industry " : "research " ) + decimal( offer ) + "/s", kLabelColor );
        centre( kTradeReceiverX, kTradeReceiverWidth, goesTo );
        centre( kTradeAmountX, kTradeAmountWidth, decimal( wanted ) + "/s" );
        centre( kTradePriceX, kTradePriceWidth, decimal( price ) + " Cr" );
        if( !state )
        {
            drawText( window + kTradeStateX, y + 5.0F, "No route", kLabelColor );
            return;
        }
        if( state->mLimit == trade::RouteLimit::Price )
        {
            drawText( window + kTradeStateX, y, "Price has risen", kNoticeColor );
            drawText( window + kTradeStateX, y + 12.0F, "+ accepts " + decimal( price ) + " Cr", kNoticeColor );
            return;
        }
        const char* reason = "Running";
        switch( state->mLimit )
        {
            case trade::RouteLimit::None:
            case trade::RouteLimit::Price: break;
            case trade::RouteLimit::NoConstruction: reason = "Nothing to build"; break;
            case trade::RouteLimit::Offer: reason = "Offer used up"; break;
            case trade::RouteLimit::Receiver: reason = "Planet's limit"; break;
            case trade::RouteLimit::Credits: reason = "Few credits"; break;
            case trade::RouteLimit::NoResearch: reason = "No research"; break;
        }
        drawText( window + kTradeStateX, y, decimal( state->mAmount ) + "/s for " + decimal( state->mAmount * state->mPrice ), kTextColor );
        drawText( window + kTradeStateX, y + 12.0F, reason, state->mLimit == trade::RouteLimit::None ? kOwnColor : kNoticeColor );
    }

    void Renderer::drawTradeWindow( const GameContext& context )
    {
        if( context.mInterface.mMode != InterfaceMode::Trade )
            return;
        const WorldState&   world     = context.mWorld;
        const std::uint32_t factionId = world.mLocalFactionId;
        const UiRect&       window    = context.mBottomPanel.windowRect();
        drawWindowFrame( window );

        const float left = window.mX + 10.0F;
        drawText( left, window.mY + 11.0F, "Trade", kTextColor );
        drawTradePages( context );
        const bool        sells = context.mInterface.mSellsIndustry;
        const std::string total = signedDecimal( trade::creditBalance( world, factionId ) ) + " Cr/s";
        drawText( window.mX + window.mWidth - 10.0F - textWidth( total ), window.mY + 11.0F, total, kTextColor );
        const float bottom = window.mY + window.mHeight;
        drawText( left, bottom - 30.0F,
                  sells ? "Friends can buy what you offer. If you raise a price, they have to accept it first."
                        : "Industry speeds up construction on one planet, up to twice its own speed.",
                  kLabelColor );
        drawText( left, bottom - 17.0F,
                  sells ? "What you sell is missing for your own construction or research."
                        : "Research helps your whole empire. You only pay for what you can use or sell.",
                  kLabelColor );

        bool empty = true;
        for( const InterfaceButton& button : context.mBottomPanel.buttons() )
        {
            // A step that would change nothing is greyed out.
            const int   steps  = button.mDirection;
            const char* symbol = steps < 0 ? "-" : "+";
            bool        usable = false;
            switch( button.mAction )
            {
                case InterfaceAction::ChangeResearchAmount:
                    usable = adjustedResearchTrade( world, factionId, button.mFactionId, steps ).has_value();
                    break;
                case InterfaceAction::ChangeResearchOffer: usable = adjustedResearchOffer( world, factionId, steps ).has_value(); break;
                case InterfaceAction::ChangeTradeAmount:
                    usable = adjustedTrade( world, factionId, button.mPlanetId, steps, 0 ).has_value();
                    break;
                case InterfaceAction::ChangeTradeOffer:
                    usable = adjustedOffer( world, factionId, button.mPlanetId, steps ).has_value();
                    break;
                case InterfaceAction::ChangeTradePrice:
                    usable = adjustedPrice( world, factionId, button.mPlanetId, steps ).has_value();
                    break;
                case InterfaceAction::ChangeResearchPrice: usable = adjustedResearchPrice( world, factionId, steps ).has_value(); break;
                case InterfaceAction::ChangeTradeReceiver:
                    usable = adjustedTrade( world, factionId, button.mPlanetId, 0, steps ).has_value();
                    symbol = steps < 0 ? "<" : ">";
                    break;
                default: continue;
            }
            empty = false;
            drawTextButton( button, symbol, usable && isHovered( context.mInterface, button ), usable ? kTextColor : kDisabledColor );
            // The first button for the amount draws the texts of its row.
            if( button.mAction == InterfaceAction::ChangeTradeReceiver || button.mAction == InterfaceAction::ChangeTradePrice
                || button.mAction == InterfaceAction::ChangeResearchPrice || steps > 0 )
                continue;
            const TradeRow row{ button.mFactionId, button.mPlanetId };
            if( sells )
                drawTradeOffer( context, row, button.mRect.mY );
            else
                drawTradePurchase( context, row, button.mRect.mY );
        }
        const float titleY = window.mY + 32.0F;
        if( empty )
        {
            drawText( left, window.mY + kTradeHeader + 7.0F, sells ? "You have no planet." : "Nobody sells to you yet.", kTextColor );
            drawText( left, window.mY + kTradeHeader + 21.0F,
                      sells ? "" : "Factions sell once you are friends and one has found the other's planet. Press F for that.",
                      kLabelColor );
            return;
        }
        drawText( left, titleY, sells ? "Your goods" : "Seller", kLabelColor );
        drawText( window.mX + kTradeReceiverX, titleY, sells ? "Buyer" : "Goes to", kLabelColor );
        drawText( window.mX + kTradeAmountX, titleY, sells ? "Offered" : "Wanted", kLabelColor );
        drawText( window.mX + kTradePriceX, titleY, "Price", kLabelColor );
        drawText( window.mX + kTradeStateX, titleY, sells ? "Sold, Cr/s" : "Traded, Cr/s", kLabelColor );
    }

    void Renderer::drawWindowFrame( const UiRect& window )
    {
        const SDL_FRect frame{ window.mX, window.mY, window.mWidth, window.mHeight };
        SDL_SetRenderDrawColor( mRenderer, 12, 14, 34, 255 );
        SDL_RenderFillRect( mRenderer, &frame );
        SDL_SetRenderDrawColor( mRenderer, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( mRenderer, &frame );
    }

    bool Renderer::loadInterface()
    {
        const auto loadTexture = [ & ]( const std::string& name, SDL_Texture*& texture, std::optional<SDL_Color> colorKey = std::nullopt ) {
            const std::string path    = "data/Images/Interface/" + name;
            SDL_Surface*      surface = SDL_LoadBMP( path.c_str() );
            if( !surface )
            {
                SDL_Log( "Could not load interface image %s: %s", path.c_str(), SDL_GetError() );
                return false;
            }
            if( colorKey )
            {
                SDL_SetSurfaceColorKey( surface, true, SDL_MapSurfaceRGB( surface, colorKey->r, colorKey->g, colorKey->b ) );
            }
            texture = SDL_CreateTextureFromSurface( mRenderer, surface );
            SDL_DestroySurface( surface );
            if( !texture )
            {
                SDL_Log( "Could not create interface texture %s: %s", path.c_str(), SDL_GetError() );
                return false;
            }
            SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
            return true;
        };

        mInterface.mSmallText = SDL_CreateTexture( mRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                                                   static_cast<int>( kSmallTextMaxWidth ), static_cast<int>( kGlyphSize ) );
        if( !mInterface.mSmallText )
        {
            SDL_Log( "Could not create small text texture: %s", SDL_GetError() );
            return false;
        }
        SDL_SetTextureBlendMode( mInterface.mSmallText, SDL_BLENDMODE_BLEND );
        SDL_SetTextureScaleMode( mInterface.mSmallText, SDL_SCALEMODE_LINEAR );

        return loadTexture( "interface_top.bmp", mInterface.mTop ) && loadTexture( "interface_topright.bmp", mInterface.mTopRight )
               && loadTexture( "interface_minimap.bmp", mInterface.mBottomLeft )
               && loadTexture( "interface_bottommiddle.bmp", mInterface.mBottomMiddle )
               && loadTexture( "interface_bottomright.bmp", mInterface.mBottomRight )
               && loadTexture( "button_rahmen.bmp", mInterface.mButtonFrame )
               && loadTexture( "PlanetSelection.bmp", mInterface.mPlanetSelection, SDL_Color{ 255, 0, 255, 255 } )
               && loadTexture( "Selection.bmp", mInterface.mBuildingSelection, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_left_normal.bmp", mInterface.mArrowLeft, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_left_hover.bmp", mInterface.mArrowLeftHover, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_right_normal.bmp", mInterface.mArrowRight, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_right_hover.bmp", mInterface.mArrowRightHover, SDL_Color{ 0, 0, 0, 255 } );
    }

    SDL_Color Renderer::standingColor( const WorldState& world, std::uint32_t factionId )
    {
        switch( diplomacy::standing( world, world.mLocalFactionId, factionId ) )
        {
            case diplomacy::Standing::WarDeclared:
            case diplomacy::Standing::War: return kWarningColor;
            case diplomacy::Standing::Friendly: return kFriendColor;
            default: return kNoticeColor;
        }
    }

    void Renderer::unloadInterface()
    {
        for( SDL_Texture* texture :
             { mInterface.mTop, mInterface.mTopRight, mInterface.mBottomLeft, mInterface.mBottomMiddle, mInterface.mBottomRight,
               mInterface.mButtonFrame, mInterface.mPlanetSelection, mInterface.mBuildingSelection, mInterface.mArrowLeft,
               mInterface.mArrowLeftHover, mInterface.mArrowRight, mInterface.mArrowRightHover, mInterface.mSmallText } )
        {
            if( texture )
                SDL_DestroyTexture( texture );
        }
        mInterface = {};
    }

} // namespace gm
