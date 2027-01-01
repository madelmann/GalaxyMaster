// Options screen part of Renderer.

// library includes
#include <cmath>
#include <string>
#include <vector>

// project includes
#include "render/Renderer.hpp"

namespace gm
{

    void Renderer::drawOptionsRow( const OptionsScreenState& state, const OptionsRow& row, const OptionsRowPlace& place )
    {
        const UiRect& rect    = place.mRect;
        const auto    centerY = [ &rect ]( TextSize size ) { return rect.mY + ( rect.mHeight - textHeight( size ) ) * 0.5F; };
        if( row.mKind == OptionsRowKind::Heading )
        {
            drawText( rect.mX, centerY( TextSize::Small ), row.mName, kAccentColor, TextSize::Small );
            return;
        }

        constexpr float kIndent   = 10.0F;
        const float     textY     = centerY( TextSize::Normal );
        const bool      isChosen  = row.mKeyAction && state.mKeyChoice && state.mKeyChoice->mAction == *row.mKeyAction;
        const SDL_Color textColor = row.mIsPlaceholder ? kDisabledColor : kTextColor;
        const SDL_Color mainColor = row.mIsPlaceholder ? kPanelLineColor : kAccentColor;
        if( isChosen || ( state.mHoveredRow == place.mRow && !row.mIsPlaceholder ) )
            drawFilledRect( { rect.mX, rect.mY, rect.mWidth, rect.mHeight }, kButtonMutedColor );
        drawFilledRect( { rect.mX, rect.mY + rect.mHeight - 1.0F, rect.mWidth, 1.0F }, kButtonMutedColor );
        drawText( rect.mX + kIndent, textY, row.mName, textColor );
        if( row.mIsPlaceholder )
            drawSoonTag( rect.mX + kIndent + textWidth( row.mName ) + 8.0F, rect.mY + rect.mHeight * 0.5F );

        const auto isHovered = [ & ]( OptionsAction action, int direction, std::size_t slot ) {
            const std::optional<OptionsButton>& button = state.mHoveredButton;
            return button && button->mAction == action && button->mRow == place.mRow && button->mDirection == direction
                   && button->mSlot == slot;
        };
        switch( row.mKind )
        {
            case OptionsRowKind::Heading: break;
            case OptionsRowKind::Choice: {
                constexpr float kArrowSize = 16.0F;
                for( const int direction : { -1, 1 } )
                {
                    const UiRect    arrow = OptionsScreen::arrowRect( rect, direction );
                    const SDL_Color color = isHovered( OptionsAction::Step, direction, 0 ) ? kTextColor : mainColor;
                    drawIcon( direction < 0 ? Icon::Previous : Icon::Next, arrow.mX + ( arrow.mWidth - kArrowSize ) * 0.5F,
                              arrow.mY + ( arrow.mHeight - kArrowSize ) * 0.5F, kArrowSize, color );
                }
                const UiRect previous = OptionsScreen::arrowRect( rect, -1 );
                const UiRect next     = OptionsScreen::arrowRect( rect, 1 );
                drawCenteredText( ( previous.mX + next.mX + next.mWidth ) * 0.5F, textY, row.mValue, textColor );
                break;
            }
            case OptionsRowKind::Slider: {
                constexpr float kHandleWidth  = 8.0F;
                constexpr float kHandleHeight = 16.0F;
                const UiRect    line          = OptionsScreen::sliderRect( rect );
                const float     x             = std::round( line.mX + line.mWidth * row.mShare );
                drawFilledRect( { line.mX, line.mY, line.mWidth, line.mHeight }, kButtonColor );
                drawFilledRect( { line.mX, line.mY, x - line.mX, line.mHeight }, mainColor );
                drawFilledRect( { x - kHandleWidth * 0.5F, line.mY + ( line.mHeight - kHandleHeight ) * 0.5F, kHandleWidth, kHandleHeight },
                                isHovered( OptionsAction::MoveSlider, 1, 0 ) ? kAccentColor : textColor );
                drawText( rect.mX + rect.mWidth - kIndent - textWidth( row.mValue ), textY, row.mValue, textColor );
                break;
            }
            case OptionsRowKind::Switch: {
                constexpr float kMargin    = 3.0F;
                constexpr float kKnobWidth = 16.0F;
                const UiRect    area       = OptionsScreen::switchRect( rect );
                const SDL_FRect frame{ area.mX, area.mY, area.mWidth, area.mHeight };
                drawFilledRect( frame, row.mIsPlaceholder ? kButtonMutedColor : row.mIsOn ? kButtonHoverColor : kButtonColor );
                const SDL_Color lineColor = isHovered( OptionsAction::Step, 1, 0 ) || row.mIsOn ? mainColor : kButtonLineColor;
                SDL_SetRenderDrawColor( mRenderer, lineColor.r, lineColor.g, lineColor.b, 255 );
                SDL_RenderRect( mRenderer, &frame );
                const float knobX = row.mIsOn ? area.mX + area.mWidth - kMargin - kKnobWidth : area.mX + kMargin;
                drawFilledRect( { knobX, area.mY + kMargin, kKnobWidth, area.mHeight - 2.0F * kMargin }, row.mIsPlaceholder ? kDisabledColor
                                                                                                         : row.mIsOn        ? kAccentColor
                                                                                                                            : kLabelColor );
                break;
            }
            case OptionsRowKind::Keys:
                for( std::size_t slot = 0; slot < row.mKeys.size(); ++slot )
                {
                    const UiRect    area = OptionsScreen::keyRect( rect, slot );
                    const SDL_FRect frame{ area.mX, area.mY, area.mWidth, area.mHeight };
                    const float     keyY = area.mY + ( area.mHeight - textHeight( TextSize::Normal ) ) * 0.5F;
                    if( isChosen && state.mKeyChoice->mSlot == slot )
                    {
                        drawButtonShape( frame, kEmphasisColor, kEmphasisHoverColor );
                        drawCenteredText( area.mX + area.mWidth * 0.5F, keyY, "Press a key", kEmphasisTextColor );
                        continue;
                    }
                    const bool hovered = isHovered( OptionsAction::ChangeKey, 1, slot );
                    // Keys that cannot be changed have no frame.
                    if( row.mKeyAction )
                        drawButtonShape( frame,
                                         hovered                     ? kButtonHoverColor
                                         : row.mKeys[ slot ].empty() ? kPanelColor
                                                                     : kButtonColor,
                                         hovered ? kAccentColor : kButtonLineColor );
                    const bool isEmpty = row.mKeys[ slot ].empty();
                    drawCenteredText( area.mX + area.mWidth * 0.5F, keyY, isEmpty && row.mKeyAction ? "-" : row.mKeys[ slot ],
                                      row.mKeyAction && !isEmpty ? kTextColor : kLabelColor );
                }
                break;
        }
    }

    void Renderer::drawOptionsScreen( const OptionsScreen& screen, const OptionsScreenState& state, const std::vector<OptionsRow>& rows,
                                      PlanetType planetType, int screenWidth, int screenHeight )
    {
        constexpr float kPadding = 20.0F;
        const UiRect&   window   = screen.windowRect();
        drawMenuWindow( window, planetType, screenWidth, screenHeight );
        drawText( window.mX + kPadding, window.mY + 16.0F, "Options", kTextColor, TextSize::Large );

        const auto tabIcon = []( OptionsTab tab ) {
            switch( tab )
            {
                case OptionsTab::Gameplay: return Icon::Gameplay;
                case OptionsTab::Audio: return Icon::Audio;
                case OptionsTab::Video: return Icon::Video;
                case OptionsTab::Controls: return Icon::Controls;
                case OptionsTab::Multiplayer: return Icon::Multiplayer;
                case OptionsTab::Debug: return Icon::Debug;
            }
            return Icon::Gameplay;
        };
        for( const OptionsTabPlace& place : screen.tabs() )
        {
            constexpr float kIconSize = 16.0F;
            constexpr float kGap      = 7.0F;
            const bool      isOpen    = place.mTab == state.mTab;
            const bool      isHovered = state.mHoveredButton && state.mHoveredButton->mAction == OptionsAction::ShowTab
                                   && state.mHoveredButton->mTab == place.mTab;
            const SDL_Color mark = isLocked( place.mTab )            ? kPanelLineColor
                                   : place.mTab == OptionsTab::Debug ? kEmphasisColor
                                                                     : kAccentColor;
            const SDL_FRect frame{ place.mRect.mX, place.mRect.mY, place.mRect.mWidth, place.mRect.mHeight };
            drawFilledRect( frame, isOpen ? kButtonColor : isHovered ? kButtonHoverColor : kButtonMutedColor );
            const SDL_Color lineColor = isOpen ? mark : kPanelLineColor;
            SDL_SetRenderDrawColor( mRenderer, lineColor.r, lineColor.g, lineColor.b, 255 );
            SDL_RenderRect( mRenderer, &frame );
            if( isOpen )
                drawFilledRect( { frame.x, frame.y, frame.w, 3.0F }, mark );

            const std::string name     = optionsTabName( place.mTab );
            const float       tagWidth = isLocked( place.mTab ) ? kGap + kSoonTagWidth : 0.0F;
            float             x        = frame.x + ( frame.w - kIconSize - kGap - textWidth( name ) - tagWidth ) * 0.5F;
            drawIcon( tabIcon( place.mTab ), x, frame.y + ( frame.h - kIconSize ) * 0.5F, kIconSize, mark );
            x += kIconSize + kGap;
            drawText( x, frame.y + ( frame.h - textHeight( TextSize::Normal ) ) * 0.5F, name,
                      isLocked( place.mTab ) ? kDisabledColor
                      : isOpen || isHovered  ? kTextColor
                                             : kLabelColor );
            if( isLocked( place.mTab ) )
                drawSoonTag( x + textWidth( name ) + kGap, frame.y + frame.h * 0.5F );
        }
        const UiRect& firstTab = screen.tabs().front().mRect;
        drawFilledRect( { window.mX, firstTab.mY + firstTab.mHeight, window.mWidth, 1.0F }, kButtonLineColor );

        for( const OptionsRowPlace& place : screen.rows() )
            drawOptionsRow( state, rows[ place.mRow ], place );
        const UiRect& scroll = screen.scrollRect();
        const UiRect& handle = screen.scrollHandleRect();
        if( scroll.mHeight > 0.0F )
        {
            drawFilledRect( { scroll.mX, scroll.mY, scroll.mWidth, scroll.mHeight }, kButtonMutedColor );
            drawFilledRect( { handle.mX, handle.mY, handle.mWidth, handle.mHeight },
                            state.mHoveredButton && state.mHoveredButton->mAction == OptionsAction::Scroll ? kAccentColor
                                                                                                           : kButtonLineColor );
        }

        // What the pointer is on explains itself beside the buttons.
        drawFilledRect( { window.mX, screen.footerTop(), window.mWidth, 1.0F }, kPanelLineColor );
        std::string hint;
        SDL_Color   hintColor = kLabelColor;
        if( !state.mMessage.empty() )
        {
            hint      = state.mMessage;
            hintColor = kNoticeColor;
        }
        else if( state.mKeyChoice )
        {
            hint = "Press the new key, or Escape to keep the old one.";
        }
        else if( state.mHoveredRow && *state.mHoveredRow < rows.size() )
        {
            const OptionsRow& row = rows[ *state.mHoveredRow ];
            hint                  = row.mIsPlaceholder ? "The game cannot do this yet." : row.mDescription;
        }
        for( const OptionsButton& button : screen.buttons() )
        {
            if( button.mAction != OptionsAction::Back && button.mAction != OptionsAction::Defaults )
                continue;
            drawMenuButton( button.mRect, button.mAction == OptionsAction::Back ? "Back" : "Defaults", TextSize::Normal,
                            state.mHoveredButton == button, kTextColor );
            if( button.mAction == OptionsAction::Defaults && state.mHoveredButton == button )
                hint = "Puts everything on this tab back to the way it was.";
        }
        drawText( window.mX + kPadding,
                  screen.footerTop() + ( window.mY + window.mHeight - screen.footerTop() - textHeight( TextSize::Normal ) ) * 0.5F, hint,
                  hintColor );
        SDL_RenderPresent( mRenderer );
    }

    void Renderer::drawSoonTag( float x, float centerY )
    {
        constexpr float kHeight = 15.0F;
        const SDL_FRect frame{ std::round( x ), std::round( centerY - kHeight * 0.5F ), kSoonTagWidth, kHeight };
        SDL_SetRenderDrawColor( mRenderer, kNoticeColor.r, kNoticeColor.g, kNoticeColor.b, 255 );
        SDL_RenderRect( mRenderer, &frame );
        drawCenteredText( frame.x + frame.w * 0.5F, frame.y + ( frame.h - textHeight( TextSize::Small ) ) * 0.5F, "SOON", kNoticeColor,
                          TextSize::Small );
    }

} // namespace gm
