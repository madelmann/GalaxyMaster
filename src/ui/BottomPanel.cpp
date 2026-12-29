// library includes
#include <algorithm>
#include <array>
#include <cmath>

// project includes
#include "ui/BottomPanel.hpp"
#include "world/Technologies.hpp"

namespace gm
{
    namespace
    {

        constexpr float kInterfaceHeight    = 150.0F;
        constexpr float kTopBarHeight       = 23.0F;
        constexpr float kFirstButtonX       = 160.0F;
        constexpr float kButtonSpacing      = 88.0F;
        constexpr float kButtonOffsetY      = 38.0F;
        constexpr float kButtonSize         = 80.0F;
        constexpr float kResearchWidth      = 420.0F;
        constexpr float kResearchTop        = 60.0F;
        constexpr float kResearchHeader     = 30.0F;
        constexpr float kResearchRowHeight  = 36.0F;
        constexpr float kResearchRowSpacing = 42.0F;
        constexpr float kResearchPadding    = 10.0F;
        constexpr float kMinimapWidth       = 208.0F;
        constexpr float kMinimapMargin      = 10.0F;

        // Barracks and repair facility return once ground units and ships exist.
        constexpr std::array<BuildingType, 7> kBuildMenu{
            BuildingType::Windtrap,    BuildingType::DrillingTower, BuildingType::IronMine,    BuildingType::Laboratory,
            BuildingType::TradingPost, BuildingType::Starport,      BuildingType::RocketTower,
        };

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.mX && x < rect.mX + rect.mWidth && y >= rect.mY && y < rect.mY + rect.mHeight;
        }

    } // namespace

    bool BottomPanel::containsPoint( float screenX, float screenY ) const
    {
        return contains( mPanelRect, screenX, screenY ) || contains( mTopBarRect, screenX, screenY )
               || researchWindowContains( screenX, screenY ) || minimapContains( screenX, screenY );
    }

    std::optional<InterfaceButton> BottomPanel::hitTest( float screenX, float screenY ) const
    {
        for( const InterfaceButton& button : mButtons )
        {
            if( contains( button.mRect, screenX, screenY ) )
                return button;
        }
        return std::nullopt;
    }

    void BottomPanel::layout( int screenWidth, int screenHeight, const std::vector<std::uint32_t>& orderIds, bool researchOpen,
                              ConstructionMenu constructionMenu, double minimapAspect )
    {
        const float panelY = static_cast<float>( screenHeight ) - kInterfaceHeight;
        mPanelRect         = { 0.0F, panelY, static_cast<float>( screenWidth ), kInterfaceHeight };
        mTopBarRect        = { 0.0F, 0.0F, static_cast<float>( screenWidth ), kTopBarHeight };

        mButtons.clear();
        // The current construction and the next one each get a button.
        const std::size_t shownOrders = std::min<std::size_t>( orderIds.size(), 2 );
        for( std::size_t i = 0; i < shownOrders; ++i )
        {
            mButtons.push_back( { InterfaceAction::CancelConstruction,
                                  { 127.0F, panelY + 93.0F + 14.0F * static_cast<float>( i ), 11.0F, 11.0F },
                                  std::nullopt,
                                  std::nullopt,
                                  orderIds[ i ] } );
        }

        const float right = static_cast<float>( screenWidth );
        mButtons.push_back( { InterfaceAction::Demolish, { right - 100.0F, panelY + 7.0F, 80.0F, 14.0F } } );
        mButtons.push_back( { InterfaceAction::ToggleResearch, { right - 240.0F, 4.0F, 232.0F, 15.0F } } );

        mMinimapRect = {};
        if( minimapAspect > 0.0 )
        {
            const float height = std::round( kMinimapWidth / static_cast<float>( minimapAspect ) );
            mMinimapRect       = { right - kMinimapWidth - kMinimapMargin, panelY - height - kMinimapMargin, kMinimapWidth, height };
        }

        mResearchRect = {};
        if( researchOpen )
        {
            const std::vector<TechnologyDefinition>& technologies = technologyDefinitions();
            mResearchRect = { std::round( ( right - kResearchWidth ) * 0.5F ), kResearchTop, kResearchWidth,
                              kResearchHeader + kResearchPadding + kResearchRowSpacing * static_cast<float>( technologies.size() ) };
            float y       = mResearchRect.mY + kResearchHeader;
            for( const TechnologyDefinition& definition : technologies )
            {
                mButtons.push_back(
                { InterfaceAction::SelectResearch,
                  { mResearchRect.mX + kResearchPadding, y, kResearchWidth - 2.0F * kResearchPadding, kResearchRowHeight },
                  std::nullopt,
                  definition.mTechnology } );
                y += kResearchRowSpacing;
            }
        }

        float      x         = kFirstButtonX;
        const auto addButton = [ & ]( InterfaceAction action, BuildingType type ) {
            mButtons.push_back( { action, { x, panelY + kButtonOffsetY, kButtonSize, kButtonSize }, type } );
            x += kButtonSpacing;
        };
        switch( constructionMenu )
        {
            case ConstructionMenu::None: break;
            case ConstructionMenu::Buildings:
                for( BuildingType type : kBuildMenu )
                {
                    addButton( InterfaceAction::PlaceBuilding, type );
                }
                break;
            case ConstructionMenu::Ships:
                for( ShipType type : { ShipType::Scout, ShipType::ColonyShip, ShipType::Warship } )
                {
                    mButtons.push_back( { InterfaceAction::BuildShip,
                                          { x, panelY + kButtonOffsetY, kButtonSize, kButtonSize },
                                          std::nullopt,
                                          std::nullopt,
                                          0,
                                          type } );
                    x += kButtonSpacing;
                }
                break;
        }
    }

    bool BottomPanel::minimapContains( float screenX, float screenY ) const
    {
        return contains( mMinimapRect, screenX, screenY );
    }

    bool BottomPanel::researchWindowContains( float screenX, float screenY ) const
    {
        return contains( mResearchRect, screenX, screenY );
    }

} // namespace gm
