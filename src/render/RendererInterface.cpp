// Interface part of Renderer: top bar, planet info, build menu and research window.

// library includes
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

// project includes
#include "core/Economy.hpp"
#include "core/WorldRules.hpp"
#include "render/Renderer.hpp"
#include "world/Buildings.hpp"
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
        constexpr SDL_Color kNoticeColor{ 255, 210, 70, 255 };

        float textWidth( const std::string& text )
        {
            return static_cast<float>( text.size() ) * kGlyphSize;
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

        std::string percent( double value )
        {
            return std::to_string( std::lround( value * 100.0 ) ) + "%";
        }

        std::string signedDecimal( double value )
        {
            const std::string text = decimal( value );
            return text.front() == '-' ? text : "+" + text;
        }

        bool isHovered( const InterfaceState& interface, const InterfaceButton& button )
        {
            return interface.hoveredButton && interface.hoveredButton->action == button.action
                   && interface.hoveredButton->buildingType == button.buildingType
                   && interface.hoveredButton->technology == button.technology && interface.hoveredButton->orderId == button.orderId;
        }

        // Writes the lines of the info box from top to bottom.
        class InfoLines
        {
         public:
            InfoLines( SDL_Renderer* renderer, const UiRect& panel )
            : renderer_( renderer )
            , left_( panel.x + kInfoLeft )
            , right_( panel.x + kInfoRight )
            , y_( panel.y + kInfoTop )
            {
            }

            void line( const std::string& text, SDL_Color color )
            {
                draw( left_, text, color );
                y_ += kInfoLineHeight;
            }
            void valueLine( const std::string& label, const std::string& value, SDL_Color color = kTextColor )
            {
                draw( right_ - textWidth( value ), value, color );
                line( label, kLabelColor );
            }
            void gap()
            {
                y_ += 3.0F;
            }

         private:
            void draw( float x, const std::string& text, SDL_Color color )
            {
                SDL_SetRenderDrawColor( renderer_, color.r, color.g, color.b, color.a );
                SDL_RenderDebugText( renderer_, x, y_, text.c_str() );
            }

            SDL_Renderer* renderer_;
            float         left_;
            float         right_;
            float         y_;
        };

        std::string researchProgress( const Faction& faction, const TechnologyDefinition& definition )
        {
            // Rounded down, so 100% only appears once the technology is complete.
            const double share = std::clamp( faction.researchPoints / definition.researchRequired, 0.0, 0.99 );
            return std::to_string( static_cast<int>( share * 100.0 ) ) + "%";
        }

        std::string describeBuilding( const BuildingDefinition& definition )
        {
            std::string text = definition.name + ":";
            const auto  add  = [ & ]( const std::string& part ) { text += "  " + part; };
            if( definition.energySupply > 0 )
            {
                add( "+" + std::to_string( definition.energySupply ) + " energy" );
            }
            const BuildingOutput& output = definition.output;
            if( output.industry > 0.0 )
                add( "+" + decimal( output.industry ) + " industry/s" );
            if( output.research > 0.0 )
                add( "+" + decimal( output.research ) + " research/s" );
            if( output.credits > 0.0 )
                add( "+" + decimal( output.credits ) + " Cr/s" );
            if( definition.energyDemand > 0 )
            {
                add( "uses " + std::to_string( definition.energyDemand ) + " energy" );
            }
            if( definition.upkeep > 0.0 )
            {
                char upkeep[ 32 ];
                SDL_snprintf( upkeep, sizeof( upkeep ), "costs %.2f Cr/s", definition.upkeep );
                add( upkeep );
            }
            return text;
        }

    } // namespace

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
            texture = SDL_CreateTextureFromSurface( renderer_, surface );
            SDL_DestroySurface( surface );
            if( !texture )
            {
                SDL_Log( "Could not create interface texture %s: %s", path.c_str(), SDL_GetError() );
                return false;
            }
            SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
            return true;
        };

        interface_.smallText = SDL_CreateTexture( renderer_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET,
                                                  static_cast<int>( kSmallTextMaxWidth ), static_cast<int>( kGlyphSize ) );
        if( !interface_.smallText )
        {
            SDL_Log( "Could not create small text texture: %s", SDL_GetError() );
            return false;
        }
        SDL_SetTextureBlendMode( interface_.smallText, SDL_BLENDMODE_BLEND );
        SDL_SetTextureScaleMode( interface_.smallText, SDL_SCALEMODE_LINEAR );

        return loadTexture( "interface_top.bmp", interface_.top ) && loadTexture( "interface_topright.bmp", interface_.topRight )
               && loadTexture( "interface_minimap.bmp", interface_.bottomLeft )
               && loadTexture( "interface_bottommiddle.bmp", interface_.bottomMiddle )
               && loadTexture( "interface_bottomright.bmp", interface_.bottomRight )
               && loadTexture( "button_rahmen.bmp", interface_.buttonFrame ) && loadTexture( "commandcentre.bmp", interface_.colonizeIcon )
               && loadTexture( "PlanetSelection.bmp", interface_.planetSelection, SDL_Color{ 255, 0, 255, 255 } )
               && loadTexture( "Selection.bmp", interface_.buildingSelection, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_left_normal.bmp", interface_.arrowLeft, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_left_hover.bmp", interface_.arrowLeftHover, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_right_normal.bmp", interface_.arrowRight, SDL_Color{ 0, 0, 0, 255 } )
               && loadTexture( "button_right_hover.bmp", interface_.arrowRightHover, SDL_Color{ 0, 0, 0, 255 } );
    }

    void Renderer::unloadInterface()
    {
        for( SDL_Texture* texture :
             { interface_.top, interface_.topRight, interface_.bottomLeft, interface_.bottomMiddle, interface_.bottomRight,
               interface_.buttonFrame, interface_.colonizeIcon, interface_.planetSelection, interface_.buildingSelection,
               interface_.arrowLeft, interface_.arrowLeftHover, interface_.arrowRight, interface_.arrowRightHover, interface_.smallText } )
        {
            if( texture )
                SDL_DestroyTexture( texture );
        }
        interface_ = {};
    }

    void Renderer::drawText( float x, float y, const std::string& text, SDL_Color color )
    {
        SDL_SetRenderDrawColor( renderer_, color.r, color.g, color.b, color.a );
        SDL_RenderDebugText( renderer_, x, y, text.c_str() );
    }

    void Renderer::drawSmallText( float x, float y, const std::string& text, SDL_Color color )
    {
        // The built-in pixel font loses whole rows when it is drawn at a smaller
        // scale, so draw it at full size first and shrink the result smoothly.
        constexpr float kScale = 0.85F;
        SDL_SetRenderTarget( renderer_, interface_.smallText );
        SDL_SetRenderDrawColor( renderer_, 0, 0, 0, 0 );
        SDL_RenderClear( renderer_ );
        drawText( 0.0F, 0.0F, text, color );
        SDL_SetRenderTarget( renderer_, nullptr );

        const SDL_FRect source{ 0.0F, 0.0F, std::min( textWidth( text ), kSmallTextMaxWidth ), kGlyphSize };
        const SDL_FRect destination{ x, y, source.w * kScale, source.h * kScale };
        SDL_RenderTexture( renderer_, interface_.smallText, &source, &destination );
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

    void Renderer::drawPlanetSelection( const GameContext& context )
    {
        const Camera& camera = context.presentation.camera;
        // The ring belongs to the galaxy overview; hide it once zooming in starts.
        if( camera.zoom > kMinCameraZoom )
            return;
        const Planet* planet = context.world.findPlanet( context.interface.selectedPlanetId );
        if( !planet )
            return;
        const Vec2      screen = camera.worldToScreen( planet->position );
        const float     size   = static_cast<float>( planet->radius * 2.0 * camera.zoom * 1.2 );
        const SDL_FRect ring{ static_cast<float>( screen.x ) - size * 0.5F, static_cast<float>( screen.y ) - size * 0.5F, size, size };
        SDL_RenderTexture( renderer_, interface_.planetSelection, nullptr, &ring );
    }

    void Renderer::drawBuildingSelection( const GameContext& context )
    {
        const Camera& camera = context.presentation.camera;
        if( !camera.allowsBuildingPlacement() )
            return;
        const std::uint32_t      planetId   = context.interface.selectedPlanetId;
        const std::uint32_t      buildingId = context.interface.selectedBuildingId;
        const Planet*            planet     = context.world.findPlanet( planetId );
        const auto               mapIt      = context.world.planetMaps.find( planetId );
        const ConstructionOrder* order      = context.world.findOrder( planetId, buildingId );
        const BuildingInstance*  building   = order ? &order->building : context.world.findBuilding( planetId, buildingId );
        if( !planet || !building || mapIt == context.world.planetMaps.end() )
            return;
        const float tileSize = static_cast<float>( planet->radius * 2.0 / mapIt->second.size * camera.zoom );
        drawBuildingInstance( *planet, mapIt->second, *building, camera, tileSize, 1.0F, interface_.buildingSelection, std::nullopt );
    }

    void Renderer::drawPlanetOverviews( const GameContext& context )
    {
        const Camera& camera = context.presentation.camera;
        // Like the selection ring, this belongs to the galaxy overview only.
        if( camera.zoom > kMinCameraZoom )
            return;
        constexpr float kLineHeight = 11.0F;
        constexpr float kPadding    = 4.0F;
        constexpr float kWidth      = 12.0F * kGlyphSize + 2.0F * kPadding;
        constexpr float kHeight     = 4.0F * kLineHeight + 2.0F * kPadding - 3.0F;

        for( const Planet& planet : context.world.galaxy.planets() )
        {
            if( planet.ownerFactionId != context.world.localFactionId )
                continue;
            const Vec2      screen = camera.worldToScreen( planet.position );
            const SDL_FRect plate{ std::round( static_cast<float>( screen.x ) - kWidth * 0.5F ),
                                   std::round( static_cast<float>( screen.y ) - kHeight * 0.5F ), kWidth, kHeight };
            SDL_SetRenderDrawBlendMode( renderer_, SDL_BLENDMODE_BLEND );
            SDL_SetRenderDrawColor( renderer_, 8, 10, 28, 170 );
            SDL_RenderFillRect( renderer_, &plate );
            SDL_SetRenderDrawBlendMode( renderer_, SDL_BLENDMODE_NONE );

            const economy::ColonyOutput output = economy::colonyOutput( context.world, planet );
            const SDL_Color             color  = output.efficiency < 1.0 ? kWarningColor : kTextColor;
            float                       y      = plate.y + kPadding;
            const auto                  line   = [ & ]( const std::string& label, const std::string& value ) {
                drawText( plate.x + kPadding, y, label, kLabelColor );
                drawText( plate.x + kWidth - kPadding - textWidth( value ), y, value, color );
                y += kLineHeight;
            };
            line( "Cr", signedDecimal( output.credits - output.upkeep ) );
            line( "Ind", decimal( output.industry ) );
            line( "Res", decimal( output.research ) );
            line( "En", std::to_string( output.energyDemand ) + "/" + std::to_string( output.energySupply ) );
        }
    }

    void Renderer::drawInterface( const GameContext& context )
    {
        drawTopBar( context );

        const UiRect& panel      = context.bottomPanel.panelRect();
        float         leftWidth  = 0.0F;
        float         rightWidth = 0.0F;
        SDL_GetTextureSize( interface_.bottomLeft, &leftWidth, nullptr );
        SDL_GetTextureSize( interface_.bottomRight, &rightWidth, nullptr );
        const SDL_FRect left{ panel.x, panel.y, leftWidth, panel.height };
        const SDL_FRect middle{ panel.x + leftWidth, panel.y, std::max( panel.width - leftWidth - rightWidth, 0.0F ), panel.height };
        const SDL_FRect right{ panel.x + panel.width - rightWidth, panel.y, rightWidth, panel.height };
        SDL_RenderTexture( renderer_, interface_.bottomMiddle, nullptr, &middle );
        SDL_RenderTexture( renderer_, interface_.bottomRight, nullptr, &right );
        SDL_RenderTexture( renderer_, interface_.bottomLeft, nullptr, &left );

        drawInfoBox( context );
        drawBuildMenu( context );
        drawActionHint( context );
        drawResearchWindow( context );
    }

    // Explains what a click on the world would do. Hovered buttons describe
    // themselves in the same place, so they take precedence.
    void Renderer::drawActionHint( const GameContext& context )
    {
        const InterfaceState& interface = context.interface;
        for( const InterfaceButton& button : context.bottomPanel.buttons() )
        {
            if( button.action != InterfaceAction::Demolish )
                continue;
            drawTextButton( button, "Demolish", isHovered( interface, button ),
                            interface.mode == InterfaceMode::Demolish ? kNoticeColor : kTextColor );
        }

        const bool describedByButton = interface.hoveredButton
                                       && ( interface.hoveredButton->action == InterfaceAction::Colonize
                                            || interface.hoveredButton->action == InterfaceAction::CancelConstruction
                                            || interface.hoveredButton->action == InterfaceAction::PlaceBuilding );
        if( describedByButton )
            return;

        if( interface.mode == InterfaceMode::Demolish )
        {
            if( !context.presentation.camera.allowsBuildingPlacement() )
            {
                drawDetails( context, "Zoom in to demolish a building" );
            }
            else if( !interface.demolitionTarget )
            {
                drawDetails( context, "Click one of your buildings to demolish it" );
            }
            else if( interface.demolitionTarget->type == BuildingType::CommandCenter )
            {
                drawDetails( context, "The Command Centre cannot be demolished" );
            }
            else if( const BuildingDefinition* definition = buildingDefinition( interface.demolitionTarget->type ) )
            {
                drawDetails( context, "Click to demolish " + definition->name + " (no refund)" );
            }
        }
        else if( interface.cancellableBuilding )
        {
            const BuildingDefinition* definition = buildingDefinition( *interface.cancellableBuilding );
            if( definition )
            {
                drawDetails( context, "Right-click to cancel " + definition->name + " (progress is lost)" );
            }
        }
    }

    void Renderer::drawResearchButton( const GameContext& context )
    {
        const Faction&                           faction      = context.world.localFaction();
        const std::vector<TechnologyDefinition>& technologies = technologyDefinitions();
        std::string                              text         = "Choose research";
        SDL_Color                                color        = kNoticeColor;
        if( faction.technologies.size() == technologies.size() )
        {
            text  = "All research completed";
            color = kLabelColor;
        }
        else if( faction.currentResearch )
        {
            const TechnologyDefinition* definition = technologyDefinition( *faction.currentResearch );
            if( !definition )
                return;
            text  = "Research: " + definition->name + " " + researchProgress( faction, *definition );
            color = kTextColor;
        }
        for( const InterfaceButton& button : context.bottomPanel.buttons() )
        {
            if( button.action != InterfaceAction::ToggleResearch )
                continue;
            drawTextButton( button, text, isHovered( context.interface, button ), color );
        }
    }

    void Renderer::drawResearchWindow( const GameContext& context )
    {
        if( context.interface.mode != InterfaceMode::Research )
            return;
        const UiRect&   window = context.bottomPanel.researchRect();
        const SDL_FRect frame{ window.x, window.y, window.width, window.height };
        SDL_SetRenderDrawColor( renderer_, 12, 14, 34, 255 );
        SDL_RenderFillRect( renderer_, &frame );
        SDL_SetRenderDrawColor( renderer_, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( renderer_, &frame );

        const Faction& faction = context.world.localFaction();
        drawText( window.x + 10.0F, window.y + 11.0F, "Research", kTextColor );
        const std::string rate = "+" + decimal( economy::empireOutput( context.world, faction.id ).research ) + "/s";
        drawText( window.x + window.width - 10.0F - textWidth( rate ), window.y + 11.0F, rate, kTextColor );

        for( const InterfaceButton& button : context.bottomPanel.buttons() )
        {
            if( button.action != InterfaceAction::SelectResearch || !button.technology )
                continue;
            const TechnologyDefinition* definition = technologyDefinition( *button.technology );
            if( !definition )
                continue;
            const bool current   = faction.currentResearch == button.technology;
            const bool available = canResearch( faction, *button.technology );

            std::string status      = std::to_string( definition->researchRequired ) + " RP";
            SDL_Color   statusColor = kTextColor;
            if( hasTechnology( faction, *button.technology ) )
            {
                status      = "Researched";
                statusColor = kOwnColor;
            }
            else if( current )
            {
                status      = researchProgress( faction, *definition ) + " of " + status;
                statusColor = kNoticeColor;
            }
            else if( !available && definition->prerequisite )
            {
                const TechnologyDefinition* needed = technologyDefinition( *definition->prerequisite );
                if( needed )
                    status += ", needs " + needed->name;
                statusColor = kLabelColor;
            }

            // Only rows that can be picked react to the pointer.
            drawTextButton( button, "", available && isHovered( context.interface, button ), kTextColor );
            const float left  = button.rect.x + 8.0F;
            const float right = button.rect.x + button.rect.width - 8.0F;
            drawText( left, button.rect.y + 7.0F, definition->name, available ? kTextColor : kLabelColor );
            drawText( right - textWidth( status ), button.rect.y + 7.0F, status, statusColor );
            drawText( left, button.rect.y + 21.0F, definition->description, kLabelColor );
        }
    }

    void Renderer::drawTopBar( const GameContext& context )
    {
        const UiRect& bar       = context.bottomPanel.topBarRect();
        float         leftWidth = 0.0F;
        SDL_GetTextureSize( interface_.top, &leftWidth, nullptr );
        const SDL_FRect left{ bar.x, bar.y, leftWidth, bar.height };
        const SDL_FRect rest{ bar.x + leftWidth, bar.y, std::max( bar.width - leftWidth, 0.0F ), bar.height };
        SDL_RenderTexture( renderer_, interface_.topRight, nullptr, &rest );
        SDL_RenderTexture( renderer_, interface_.top, nullptr, &left );

        const Faction&              faction    = context.world.localFaction();
        const economy::EmpireOutput output     = economy::empireOutput( context.world, faction.id );
        const auto                  valueColor = []( double value ) { return value < 0.0 ? kWarningColor : kTextColor; };
        const auto                  drawSlot   = [ & ]( std::size_t slot, const std::string& text, SDL_Color color ) {
            drawOutlinedText( std::round( bar.x + kTopSlotX[ slot ] + ( kTopSlotWidth - textWidth( text ) ) * 0.5F ), bar.y + 6.0F, text,
                                                 color );
        };
        drawSlot( 0, credits( faction.resources.credits ), valueColor( faction.resources.credits ) );
        drawSlot( 1, signedDecimal( output.credits ) + "/s", valueColor( output.credits ) );
        drawSlot( 2, std::to_string( static_cast<long>( faction.researchPoints ) ) + " RP", kTextColor );
        drawResearchButton( context );
    }

    void Renderer::drawInfoBox( const GameContext& context )
    {
        const WorldState& world  = context.world;
        const Planet*     planet = world.findPlanet( context.interface.selectedPlanetId );
        if( !planet )
            return;

        const std::uint32_t      buildingId = context.interface.selectedBuildingId;
        const ConstructionOrder* order      = world.findOrder( planet->id, buildingId );
        const BuildingInstance*  building   = order ? &order->building : world.findBuilding( planet->id, buildingId );
        if( building )
        {
            drawBuildingInfo( context, *planet, *building, order );
            return;
        }
        drawPlanetInfo( context, *planet );
        if( planet->ownerFactionId == world.localFactionId )
        {
            drawBuildQueue( context, *planet );
        }
    }

    void Renderer::drawPlanetInfo( const GameContext& context, const Planet& planet )
    {
        const WorldState& world = context.world;
        InfoLines         info( renderer_, context.bottomPanel.panelRect() );
        const bool        own     = planet.ownerFactionId == world.localFactionId;
        const Species&    species = world.localFaction().species;
        info.line( "Planet " + std::to_string( planet.id ), own ? kOwnColor : kTextColor );
        info.line( planetTypeName( planet.type ), kLabelColor );
        if( planet.ownerFactionId == 0 )
        {
            info.line( "Unclaimed", kTextColor );
            info.gap();
            info.valueLine( "Fit", economy::suitabilityName( economy::suitability( species, planet.type ) ) );
            // How well buildings would work here compared with an average homeworld.
            const economy::PlanetYield yield = economy::planetYield( species, planet );
            info.valueLine( "Industry", percent( yield.industry ) );
            info.valueLine( "Research", percent( yield.research ) );
            info.valueLine( "Credits", percent( yield.credits ) );
            info.valueLine( "Energy", std::to_string( planet.baseEnergy ) );
            return;
        }
        if( !own )
        {
            // What a rival planet reveals is an open design question; show no numbers.
            info.line( "Rival planet", kWarningColor );
            return;
        }
        const economy::ColonyOutput output = economy::colonyOutput( world, planet );
        info.valueLine( "Credits", signedDecimal( output.credits - output.upkeep ) + "/s",
                        output.efficiency < 1.0 ? kWarningColor : kTextColor );

        info.gap();
        // An energy shortage slows all output, so mark every line.
        const SDL_Color color = output.efficiency < 1.0 ? kWarningColor : kTextColor;
        info.valueLine( "Industry", decimal( output.industry ) + "/s", color );
        info.valueLine( "Energy", std::to_string( output.energyDemand ) + "/" + std::to_string( output.energySupply ), color );
        info.valueLine( "Research", decimal( output.research ) + "/s", color );
    }

    void Renderer::drawBuildingInfo( const GameContext& context, const Planet& planet, const BuildingInstance& building,
                                     const ConstructionOrder* order )
    {
        const BuildingDefinition* definition = buildingDefinition( building.type );
        if( !definition )
            return;
        InfoLines info( renderer_, context.bottomPanel.panelRect() );
        info.line( definition->name, kOwnColor );
        if( order )
        {
            // The first order in the queue is the one being built.
            const bool inProgress = context.world.constructionQueues.at( planet.id ).front().id == order->id;
            info.line( inProgress ? "In construction" : "Waiting", kNoticeColor );
        }
        else
        {
            info.line( "Planet " + std::to_string( planet.id ), kLabelColor );
        }
        info.gap();

        // Actual output here, so planet yield and energy shortages are included.
        const BuildingOutput output = economy::buildingOutput( context.world, planet, *definition );
        const SDL_Color      color  = economy::colonyOutput( context.world, planet ).efficiency < 1.0 ? kWarningColor : kOwnColor;
        if( output.industry > 0.0 )
        {
            info.valueLine( "Industry", signedDecimal( output.industry ) + "/s", color );
        }
        if( output.research > 0.0 )
        {
            info.valueLine( "Research", signedDecimal( output.research ) + "/s", color );
        }
        if( output.credits > 0.0 )
        {
            info.valueLine( "Credits", signedDecimal( output.credits ) + "/s", color );
        }
        if( definition->energySupply > 0 )
        {
            info.valueLine( "Energy", "+" + std::to_string( definition->energySupply ), kOwnColor );
        }
        if( definition->energyDemand > 0 )
        {
            info.valueLine( "Energy", "-" + std::to_string( definition->energyDemand ) );
        }
        if( definition->upkeep > 0.0 )
        {
            char upkeep[ 32 ];
            SDL_snprintf( upkeep, sizeof( upkeep ), "-%.2f/s", definition->upkeep );
            info.valueLine( "Credits", upkeep );
        }
    }

    void Renderer::drawBuildQueue( const GameContext& context, const Planet& planet )
    {
        const WorldState& world   = context.world;
        const UiRect&     panel   = context.bottomPanel.panelRect();
        const float       left    = panel.x + kInfoLeft;
        const auto        orderIt = world.constructionQueues.find( planet.id );
        if( orderIt == world.constructionQueues.end() || orderIt->second.empty() )
        {
            drawText( left, panel.y + kQueueTop, "No construction", kLabelColor );
            return;
        }
        const std::vector<ConstructionOrder>& queue = orderIt->second;
        for( const InterfaceButton& button : context.bottomPanel.buttons() )
        {
            if( button.action != InterfaceAction::CancelConstruction )
                continue;
            const auto order = std::find_if( queue.begin(), queue.end(),
                                             [ & ]( const ConstructionOrder& candidate ) { return candidate.id == button.orderId; } );
            if( order == queue.end() )
                continue; // Completed since the last layout.
            const BuildingDefinition* definition = buildingDefinition( order->buildingType );
            const std::string         name       = definition ? definition->name : "Building";
            const float               textY      = button.rect.y + 2.0F;
            if( order == queue.begin() )
                drawText( left, textY, name, kTextColor );
            else
                drawSmallText( left, textY + 1.0F, name, kLabelColor );
            const bool hovered = isHovered( context.interface, button );
            drawTextButton( button, "x", hovered, kWarningColor );
            if( hovered )
            {
                drawDetails( context, "Cancel " + name + " (progress is lost)" );
            }
        }
        if( queue.size() > 2 )
        {
            drawSmallText( left, panel.y + 124.0F, "+" + std::to_string( queue.size() - 2 ) + " more", kLabelColor );
        }
    }

    void Renderer::drawTextButton( const InterfaceButton& button, const std::string& text, bool hovered, SDL_Color color )
    {
        const SDL_FRect rect{ button.rect.x, button.rect.y, button.rect.width, button.rect.height };
        if( hovered )
            SDL_SetRenderDrawColor( renderer_, 60, 75, 150, 255 );
        else
            SDL_SetRenderDrawColor( renderer_, 30, 36, 72, 255 );
        SDL_RenderFillRect( renderer_, &rect );
        SDL_SetRenderDrawColor( renderer_, kLabelColor.r, kLabelColor.g, kLabelColor.b, 255 );
        SDL_RenderRect( renderer_, &rect );
        drawText( std::round( rect.x + ( rect.w - textWidth( text ) ) * 0.5F ), std::round( rect.y + ( rect.h - kGlyphSize ) * 0.5F ), text,
                  color );
    }

    void Renderer::drawDetails( const GameContext& context, const std::string& text )
    {
        const UiRect& panel = context.bottomPanel.panelRect();
        drawOutlinedText( panel.x + 160.0F, panel.y + 10.0F, text, kTextColor );
    }

    void Renderer::drawBuildMenu( const GameContext& context )
    {
        const InterfaceState& interface = context.interface;
        const UiRect&         panel     = context.bottomPanel.panelRect();
        if( interface.constructionMenu == ConstructionMenu::None )
        {
            drawText( panel.x + 172.0F, panel.y + 64.0F, "Zoom in and click a Command Centre to construct buildings,", kLabelColor );
            drawText( panel.x + 172.0F, panel.y + 80.0F, "or a Starport for ships.", kLabelColor );
        }
        else if( interface.constructionMenu == ConstructionMenu::Ships )
        {
            drawText( panel.x + 260.0F, panel.y + 64.0F, "Colonize a planet. Ships will follow here.", kLabelColor );
        }
        const ResourceStock& resources = context.world.localFaction().resources;
        const bool           queueFull = WorldRules::isBuildQueueFull( context.world, interface.selectedPlanetId );

        const bool tooFarAway = !context.presentation.camera.allowsBuildingPlacement();

        for( const InterfaceButton& button : context.bottomPanel.buttons() )
        {
            const bool colonize = button.action == InterfaceAction::Colonize;
            if( !colonize && button.action != InterfaceAction::PlaceBuilding )
                continue;
            const bool                active  = colonize ? interface.mode == InterfaceMode::Colonize
                                                         : button.buildingType && interface.buildingPlacementType == button.buildingType;
            const bool                hovered = isHovered( interface, button );
            const SDL_FRect           frame{ button.rect.x, button.rect.y, button.rect.width, button.rect.height };
            const BuildingDefinition* definition = button.buildingType ? buildingDefinition( *button.buildingType ) : nullptr;
            const bool                locked     = !colonize && definition && !isUnlocked( context.world.localFaction(), *definition );
            const bool                disabled   = !colonize && ( locked || queueFull || resources.inDebt() || tooFarAway );
            SDL_RenderTexture( renderer_, interface_.buttonFrame, nullptr, &frame );

            SDL_Texture* icon = colonize ? interface_.colonizeIcon : button.buildingType ? buildingImage( *button.buildingType ) : nullptr;
            if( icon )
            {
                float iconWidth  = 1.0F;
                float iconHeight = 1.0F;
                SDL_GetTextureSize( icon, &iconWidth, &iconHeight );
                const float     scale = ( frame.w - 14.0F ) / std::max( iconWidth, iconHeight );
                const SDL_FRect iconRect{ frame.x + ( frame.w - iconWidth * scale ) * 0.5F,
                                          frame.y + ( frame.h - iconHeight * scale ) * 0.5F, iconWidth * scale, iconHeight * scale };
                const float     brightness = disabled ? 0.35F : 1.0F;
                SDL_SetTextureColorModFloat( icon, brightness, brightness, brightness );
                SDL_RenderTexture( renderer_, icon, nullptr, &iconRect );
                SDL_SetTextureColorModFloat( icon, 1.0F, 1.0F, 1.0F );
            }
            if( active || hovered )
            {
                if( active )
                    SDL_SetRenderDrawColor( renderer_, 255, 210, 70, 255 );
                else
                    SDL_SetRenderDrawColor( renderer_, 110, 130, 220, 255 );
                const SDL_FRect outline{ frame.x - 1.0F, frame.y - 1.0F, frame.w + 2.0F, frame.h + 2.0F };
                SDL_RenderRect( renderer_, &outline );
            }

            std::string price;
            SDL_Color   priceColor = disabled ? kLabelColor : kTextColor;
            if( colonize )
            {
                price = credits( economy::kColonyCost );
                if( !resources.canAfford( { economy::kColonyCost } ) )
                    priceColor = kWarningColor;
            }
            else if( locked )
            {
                price = "locked";
            }
            else if( definition )
            {
                price = std::to_string( definition->industryRequired ) + " ind";
            }
            drawText( std::round( frame.x + ( frame.w - textWidth( price ) ) * 0.5F ), frame.y + frame.h + 5.0F, price, priceColor );

            if( !hovered )
                continue;
            if( colonize )
            {
                drawDetails( context, "Colonize an unclaimed planet: " + credits( economy::kColonyCost ) );
            }
            else if( locked )
            {
                const TechnologyDefinition* needed = technologyDefinition( *definition->requiredTechnology );
                drawDetails( context, definition->name + ": requires the technology " + ( needed ? needed->name : "unknown" ) );
            }
            else if( queueFull )
            {
                drawDetails( context, "Build queue of planet " + std::to_string( interface.selectedPlanetId ) + " is full" );
            }
            else if( resources.inDebt() )
            {
                drawDetails( context, "No new buildings while you are in debt" );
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

} // namespace gm
