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

        constexpr float kDetailsLeft     = 160.0F;
        constexpr float kInterfaceHeight = 150.0F;
        constexpr float kTopBarHeight    = 23.0F;
        // How far beside a button of the top bar the pointer still counts as aiming at it.
        constexpr float kTopButtonSlack  = 12.0F;
        constexpr float kFirstButtonX    = 160.0F;
        constexpr float kButtonSpacing   = 88.0F;
        constexpr float kButtonOffsetY   = 36.0F;
        constexpr float kButtonSize      = 80.0F;
        constexpr float kResearchWidth   = 420.0F;
        constexpr float kWindowTop       = 60.0F;
        constexpr float kWindowGap       = 3.0F; // To the panel.
        constexpr float kWindowHeader    = 30.0F;
        constexpr float kWindowRowHeight = 36.0F;
        constexpr float kWindowPadding   = 10.0F;
        constexpr float kTradeButtonSize = 18.0F;
        constexpr float kMinimapWidth    = 208.0F;
        // Messages begin beyond the border that scrolls the map.
        constexpr float kNoticeX         = 28.0F;
        constexpr float kNoticeTop       = 40.0F;
        constexpr float kNoticeWidth     = 260.0F;
        constexpr float kNoticeHeight    = 36.0F;
        constexpr float kDecisionHeight  = 58.0F; // With a row of buttons.
        constexpr float kNoticeGap       = 6.0F;
        constexpr float kAttitudeSpacing = 92.0F;
        constexpr float kAttitudeWidth   = 86.0F;
        constexpr float kMinimapMargin   = 10.0F;
        constexpr float kMenuWidth       = 96.0F;
        constexpr float kMenuGap         = 8.0F;
        constexpr float kTopValuesWidth  = 282.0F; // Credits, income and research points.

        constexpr std::array<Attitude, 3> kAttitudes{ Attitude::Friendly, Attitude::Neutral, Attitude::Hostile };

        bool contains( const UiRect& rect, float x, float y )
        {
            return x >= rect.mX && x < rect.mX + rect.mWidth && y >= rect.mY && y < rect.mY + rect.mHeight;
        }

    } // namespace

    bool BottomPanel::containsPoint( float screenX, float screenY ) const
    {
        return contains( mPanelRect, screenX, screenY ) || contains( mTopBarRect, screenX, screenY ) || windowContains( screenX, screenY )
               || minimapContains( screenX, screenY )
               || std::any_of( mNoticeRects.begin(), mNoticeRects.end(),
                               [ & ]( const UiRect& rect ) { return contains( rect, screenX, screenY ); } );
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

    bool BottomPanel::isInTopButtonColumn( float screenX ) const
    {
        return std::any_of( mButtons.begin(), mButtons.end(), [ & ]( const InterfaceButton& button ) {
            const UiRect& rect = button.mRect;
            return rect.mY < mTopBarRect.mHeight && screenX >= rect.mX - kTopButtonSlack
                   && screenX < rect.mX + rect.mWidth + kTopButtonSlack;
        } );
    }

    void BottomPanel::layout( int screenWidth, int screenHeight, const PanelContent& content )
    {
        const float panelY = static_cast<float>( screenHeight ) - kInterfaceHeight;
        mPanelRect         = { 0.0F, panelY, static_cast<float>( screenWidth ), kInterfaceHeight };
        mTopBarRect        = { 0.0F, 0.0F, static_cast<float>( screenWidth ), kTopBarHeight };

        mButtons.clear();
        // The current construction and the next one each get a button.
        const std::size_t shownOrders = std::min<std::size_t>( content.mOrderIds.size(), 2 );
        for( std::size_t i = 0; i < shownOrders; ++i )
        {
            mButtons.push_back( { InterfaceAction::CancelConstruction,
                                  { 127.0F, panelY + 93.0F + 14.0F * static_cast<float>( i ), 11.0F, 11.0F },
                                  std::nullopt,
                                  std::nullopt,
                                  content.mOrderIds[ i ] } );
        }

        const float right = static_cast<float>( screenWidth );
        mButtons.push_back( { InterfaceAction::Demolish, { right - 108.0F, panelY + 6.0F, 96.0F, 18.0F } } );
        mButtons.push_back( { InterfaceAction::Repair, { right - 192.0F, panelY + 6.0F, 78.0F, 18.0F } } );
        mDetailsRect = { kDetailsLeft, panelY + 5.0F, right - 198.0F - kDetailsLeft, 20.0F };
        mButtons.push_back( { InterfaceAction::ToggleResearch, { right - 240.0F, 2.0F, 232.0F, 18.0F } } );
        mButtons.push_back( { InterfaceAction::ToggleTrade, { right - 328.0F, 2.0F, 80.0F, 18.0F } } );
        if( content.mOffersTrade )
            mButtons.push_back( { InterfaceAction::ToggleTrade, { 172.0F, panelY + 98.0F, 200.0F, 18.0F } } );
        mButtons.push_back( { InterfaceAction::ToggleDiplomacy, { right - 448.0F, 2.0F, 112.0F, 18.0F } } );
        // In the middle of the top bar, or on a narrow screen in what is left between its
        // values and the other buttons.
        const float menuRight = std::min( std::round( ( right + kMenuWidth ) * 0.5F ), right - 448.0F - kMenuGap );
        const float menuLeft  = std::max( menuRight - kMenuWidth, kTopValuesWidth + kMenuGap );
        mButtons.push_back( { InterfaceAction::OpenMenu, { menuLeft, 2.0F, menuRight - menuLeft, 18.0F } } );
        if( content.mOffersDiplomacy )
            mButtons.push_back(
            { InterfaceAction::ToggleDiplomacy, { content.mOffersTrade ? 380.0F : 172.0F, panelY + 98.0F, 200.0F, 18.0F } } );

        mMinimapRect = {};
        if( content.mMinimapAspect > 0.0 )
        {
            const float height = std::round( kMinimapWidth / static_cast<float>( content.mMinimapAspect ) );
            mMinimapRect       = { right - kMinimapWidth - kMinimapMargin, panelY - height - kMinimapMargin, kMinimapWidth, height };
        }

        mWindowRect = {};
        if( content.mMode == InterfaceMode::Research )
            layoutResearchWindow();
        else if( content.mMode == InterfaceMode::Trade )
            layoutTradeWindow( content );
        else if( content.mMode == InterfaceMode::Diplomacy )
            layoutDiplomacyWindow( content.mDiplomacyRows );
        // The window covers the messages, so its buttons come first.
        layoutNotices( content.mNotices );

        float x = kFirstButtonX;
        // On a narrow screen the building buttons shrink until all of them fit.
        const float room    = ( right - kFirstButtonX ) / static_cast<float>( std::max<std::size_t>( content.mBuildingTypes.size(), 1 ) );
        const float spacing = std::min( kButtonSpacing, std::floor( room ) );
        const float size    = spacing - ( kButtonSpacing - kButtonSize );
        switch( content.mConstructionMenu )
        {
            case ConstructionMenu::None: break;
            case ConstructionMenu::Buildings:
                for( BuildingType type : content.mBuildingTypes )
                {
                    mButtons.push_back( { InterfaceAction::PlaceBuilding, { x, panelY + kButtonOffsetY, size, size }, type } );
                    x += spacing;
                }
                break;
            case ConstructionMenu::Ships:
                for( ShipType type : content.mShipTypes )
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

    void BottomPanel::layoutDiplomacyWindow( const std::vector<DiplomacyRow>& rows )
    {
        // Before the first contact, one row tells how to make it.
        const std::size_t count = std::max<std::size_t>( rows.size(), 1 );
        mWindowRect             = { std::round( ( mTopBarRect.mWidth - kDiplomacyWidth ) * 0.5F ), kWindowTop, kDiplomacyWidth,
                                    kDiplomacyHeader + kWindowRowSpacing * static_cast<float>( count ) + kDiplomacyFooter };
        const float left        = mWindowRect.mX + kDiplomacyButtonsX;
        float       y           = mWindowRect.mY + kDiplomacyHeader;
        for( const DiplomacyRow& row : rows )
        {
            const auto addButton = [ & ]( InterfaceAction action, float x, float width, int direction = 0,
                                          Attitude attitude = Attitude::Neutral ) {
                InterfaceButton button{ action, { left + x, y + 9.0F, width, kTradeButtonSize } };
                button.mFactionId = row.mFactionId;
                button.mDirection = direction;
                button.mAttitude  = attitude;
                mButtons.push_back( button );
            };
            const float offerX = kDiplomacyCreditWidth + 8.0F;
            if( row.mOffersPeace )
            {
                addButton( InterfaceAction::AcceptPeace, offerX, 70.0F );
                addButton( InterfaceAction::DeclinePeace, offerX + 74.0F, 70.0F );
            }
            else if( row.mStanding == diplomacy::Standing::War )
            {
                addButton( InterfaceAction::ChangePeaceCredits, 0.0F, kTradeButtonSize, -1 );
                addButton( InterfaceAction::ChangePeaceCredits, kDiplomacyCreditWidth - kTradeButtonSize, kTradeButtonSize, 1 );
                addButton( InterfaceAction::OfferPeace, offerX, 144.0F );
            }
            else if( row.mStanding != diplomacy::Standing::WarDeclared )
            {
                for( std::size_t i = 0; i < kAttitudes.size(); ++i )
                    addButton( InterfaceAction::ChooseAttitude, kAttitudeSpacing * static_cast<float>( i ), kAttitudeWidth, 0,
                               kAttitudes[ i ] );
            }
            y += kWindowRowSpacing;
        }
    }

    void BottomPanel::layoutNotices( const std::vector<Notice>& notices )
    {
        mNoticeRects.clear();
        float y = kNoticeTop;
        for( const Notice& notice : notices )
        {
            const bool  decides = notice.mType == NoticeType::FirstContact || notice.mType == NoticeType::PeaceOffer;
            const float height  = decides ? kDecisionHeight : kNoticeHeight;
            // The others follow as soon as there is room.
            if( y + height > mPanelRect.mY )
                break;
            const auto addButton = [ & ]( InterfaceAction action, const UiRect& rect, Attitude attitude = Attitude::Neutral ) {
                InterfaceButton button{ action, rect };
                button.mFactionId = notice.mSubject.mFactionId;
                button.mAttitude  = attitude;
                button.mNoticeId  = notice.mId;
                mButtons.push_back( button );
            };
            mNoticeRects.push_back( { kNoticeX, y, kNoticeWidth, height } );
            const float buttonY = y + 34.0F;
            if( notice.mType == NoticeType::FirstContact )
            {
                for( std::size_t i = 0; i < kAttitudes.size(); ++i )
                    addButton( InterfaceAction::ChooseAttitude,
                               { kNoticeX + 8.0F + 82.0F * static_cast<float>( i ), buttonY, 78.0F, kTradeButtonSize }, kAttitudes[ i ] );
            }
            else if( notice.mType == NoticeType::PeaceOffer )
            {
                addButton( InterfaceAction::AcceptPeace, { kNoticeX + 8.0F, buttonY, 78.0F, kTradeButtonSize } );
                addButton( InterfaceAction::DeclinePeace, { kNoticeX + 90.0F, buttonY, 78.0F, kTradeButtonSize } );
            }
            else
            {
                addButton( InterfaceAction::DismissNotice, mNoticeRects.back() );
            }
            y += height + kNoticeGap;
        }
    }

    void BottomPanel::layoutResearchWindow()
    {
        const std::vector<TechnologyDefinition>& technologies = technologyDefinitions();
        const float height = kWindowHeader + kWindowPadding + kWindowRowSpacing * static_cast<float>( technologies.size() );
        // On a small screen it moves up, so that it does not cover the panel.
        const float top = std::max( std::min( kWindowTop, mPanelRect.mY - kWindowGap - height ), mTopBarRect.mHeight );
        mWindowRect     = { std::round( ( mTopBarRect.mWidth - kResearchWidth ) * 0.5F ), top, kResearchWidth, height };
        float y         = mWindowRect.mY + kWindowHeader;
        for( const TechnologyDefinition& definition : technologies )
        {
            mButtons.push_back( { InterfaceAction::SelectResearch,
                                  { mWindowRect.mX + kWindowPadding, y, kResearchWidth - 2.0F * kWindowPadding, kWindowRowHeight },
                                  std::nullopt,
                                  definition.mTechnology } );
            y += kWindowRowSpacing;
        }
    }

    void BottomPanel::layoutTradeWindow( const PanelContent& content )
    {
        const std::vector<TradeRow>& tradeRows   = content.mTradeRows;
        const float                  room        = mPanelRect.mY - kWindowTop - kTradeHeader - kTradeFooter - kWindowPadding;
        const auto                   rowsPerPage = static_cast<std::size_t>( std::max( room / kWindowRowSpacing, 1.0F ) );
        mTradePageCount                          = std::max<std::size_t>( ( tradeRows.size() + rowsPerPage - 1 ) / rowsPerPage, 1 );
        mTradePage                               = std::min( content.mTradePage, mTradePageCount - 1 );
        const std::size_t first                  = mTradePage * rowsPerPage;
        const std::size_t last                   = std::min( first + rowsPerPage, tradeRows.size() );
        // Without partners, one row tells how to find them. All pages are equally high.
        const std::size_t rows = std::clamp<std::size_t>( tradeRows.size(), 1, rowsPerPage );
        mWindowRect            = { std::round( ( mTopBarRect.mWidth - kTradeWidth ) * 0.5F ), kWindowTop, kTradeWidth,
                                   kTradeHeader + kWindowRowSpacing * static_cast<float>( rows ) + kTradeFooter };

        const float titleY = mWindowRect.mY + 6.0F;
        mButtons.push_back( { InterfaceAction::ShowPurchases, { mWindowRect.mX + 64.0F, titleY, 60.0F, kTradeButtonSize } } );
        mButtons.push_back( { InterfaceAction::ShowOffers, { mWindowRect.mX + 128.0F, titleY, 60.0F, kTradeButtonSize } } );
        const auto addButton = [ & ]( InterfaceAction action, float x, float y, const TradeRow& row, int direction ) {
            InterfaceButton button{ action, { mWindowRect.mX + x, y, kTradeButtonSize, kTradeButtonSize } };
            button.mFactionId = row.mFactionId;
            button.mPlanetId  = row.mPlanetId;
            button.mDirection = direction;
            mButtons.push_back( button );
        };
        if( mTradePageCount > 1 )
        {
            addButton( InterfaceAction::TurnTradePage, kTradePageX, titleY, {}, -1 );
            addButton( InterfaceAction::TurnTradePage, kTradePageX + kTradePageWidth - kTradeButtonSize, titleY, {}, 1 );
        }
        float y = mWindowRect.mY + kTradeHeader + 9.0F;
        for( std::size_t i = first; i < last; ++i )
        {
            const TradeRow& row        = tradeRows[ i ];
            const bool      isResearch = row.mPlanetId == 0;
            if( !content.mSellsIndustry && !isResearch )
            {
                addButton( InterfaceAction::ChangeTradeReceiver, kTradeReceiverX, y, row, -1 );
                addButton( InterfaceAction::ChangeTradeReceiver, kTradeReceiverX + kTradeReceiverWidth - kTradeButtonSize, y, row, 1 );
            }
            const InterfaceAction offer  = isResearch ? InterfaceAction::ChangeResearchOffer : InterfaceAction::ChangeTradeOffer;
            const InterfaceAction wanted = isResearch ? InterfaceAction::ChangeResearchAmount : InterfaceAction::ChangeTradeAmount;
            const InterfaceAction amount = content.mSellsIndustry ? offer : wanted;
            addButton( amount, kTradeAmountX, y, row, -1 );
            addButton( amount, kTradeAmountX + kTradeAmountWidth - kTradeButtonSize, y, row, 1 );
            if( content.mSellsIndustry )
            {
                const InterfaceAction price = isResearch ? InterfaceAction::ChangeResearchPrice : InterfaceAction::ChangeTradePrice;
                addButton( price, kTradePriceX, y, row, -1 );
                addButton( price, kTradePriceX + kTradePriceWidth - kTradeButtonSize, y, row, 1 );
            }
            y += kWindowRowSpacing;
        }
    }

    bool BottomPanel::minimapContains( float screenX, float screenY ) const
    {
        return contains( mMinimapRect, screenX, screenY );
    }

    bool BottomPanel::windowContains( float screenX, float screenY ) const
    {
        return contains( mWindowRect, screenX, screenY );
    }

} // namespace gm
