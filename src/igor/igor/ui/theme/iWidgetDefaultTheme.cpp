// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/theme/iWidgetDefaultTheme.h>
#include <igor/resources/iResourceManager.h>

#include <igor/resources/shader/iShader.h>
#include <igor/renderer/iRenderer.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

#define DEBUG_OUTPUT 0

#if DEBUG_OUTPUT == 1
iaColor4f MOUSEOVER(1, 1, 1, 0.5f);
iaColor4f MOUSEPRESSED(1, 0, 0, 1);
iaColor4f MOUSECLICKED(1, 1, 0, 1);
iaColor4f MOUSEDOUBLECLICKED(1, 1, 1, 1);
iaColor4f MOUSECONTEXT(0, 1, 0, 1);
iaColor4f STANDBY(0, 0, 1, 0.5f);

#define DRAW_DEBUG_OUTPUT_OLD(rect, state)                                \
    switch (state)                                                        \
    {                                                                     \
    case iWidgetState::Highlighted:                                       \
        iRenderer::getInstance().drawRectangle(rect, MOUSEOVER);          \
        break;                                                            \
                                                                          \
    case iWidgetState::Pressed:                                           \
        iRenderer::getInstance().drawRectangle(rect, MOUSEPRESSED);       \
        break;                                                            \
                                                                          \
    case iWidgetState::Clicked:                                           \
        iRenderer::getInstance().drawRectangle(rect, MOUSECLICKED);       \
        break;                                                            \
                                                                          \
    case iWidgetState::DoubleClicked:                                     \
        iRenderer::getInstance().drawRectangle(rect, MOUSEDOUBLECLICKED); \
        break;                                                            \
                                                                          \
    case iWidgetState::Standby:                                           \
        iRenderer::getInstance().drawRectangle(rect, STANDBY);            \
        break;                                                            \
    }

#define DRAW_DEBUG_OUTPUT(rect, id, state)                                \
    switch (state)                                                        \
    {                                                                     \
    case iWidgetState::Highlighted:                                       \
        iRenderer::getInstance().drawRectangle(rect, MOUSEOVER);          \
        drawText(rect, iaString::toString(id), 0);                        \
        break;                                                            \
                                                                          \
    case iWidgetState::Pressed:                                           \
        iRenderer::getInstance().drawRectangle(rect, MOUSEPRESSED);       \
        break;                                                            \
                                                                          \
    case iWidgetState::Clicked:                                           \
        iRenderer::getInstance().drawRectangle(rect, MOUSECLICKED);       \
        break;                                                            \
                                                                          \
    case iWidgetState::DoubleClicked:                                     \
        iRenderer::getInstance().drawRectangle(rect, MOUSEDOUBLECLICKED); \
        break;                                                            \
                                                                          \
    case iWidgetState::Standby:                                           \
        iRenderer::getInstance().drawRectangle(rect, STANDBY);            \
        break;                                                            \
    }

#else
#define DRAW_DEBUG_OUTPUT_OLD
#define DRAW_DEBUG_OUTPUT
#endif



    static const iaColor4f COLOR_BACKGROUND = {0.118f, 0.118f, 0.118f, 1.0f};
static const iaColor4f COLOR_PANEL = {0.145f, 0.145f, 0.149f, 1.0f};
static const iaColor4f COLOR_TITLE = {0.196f, 0.196f, 0.204f, 1.0f};
static const iaColor4f COLOR_FIELD = {0.176f, 0.176f, 0.188f, 1.0f};
static const iaColor4f COLOR_BUTTON = {0.227f, 0.227f, 0.243f, 1.0f};
static const iaColor4f COLOR_BUTTON_HOVER = {0.290f, 0.290f, 0.314f, 1.0f};
static const iaColor4f COLOR_BUTTON_PRESSED = {0.173f, 0.173f, 0.188f, 1.0f};
static const iaColor4f COLOR_BUTTON_DISABLED = {0.165f, 0.165f, 0.173f, 1.0f};
static const iaColor4f COLOR_BORDER = {0.271f, 0.271f, 0.302f, 1.0f};
static const iaColor4f COLOR_ACCENT = {0.216f, 0.580f, 1.000f, 1.0f};
static const iaColor4f COLOR_ACCENT_FILL = {0.216f, 0.580f, 1.000f, 0.32f};
static const iaColor4f COLOR_TEXT = {0.902f, 0.902f, 0.902f, 1.0f};
static const iaColor4f COLOR_TEXT_DISABLED = {0.541f, 0.541f, 0.573f, 1.0f};
static const iaColor4f COLOR_TEXT_MUTED = {0.690f, 0.690f, 0.710f, 1.0f};
static const iaColor4f COLOR_WHITE = {1.0f, 1.0f, 1.0f, 1.0f};
static const iaColor4f COLOR_TRACK = {0.165f, 0.165f, 0.173f, 1.0f};

namespace igor

{
    extern const iaColor4f IGOR_THEME_BACKGROUND = {0.118f, 0.118f, 0.118f, 1.0f};
    extern const iaColor4f IGOR_THEME_PANEL = {0.145f, 0.145f, 0.149f, 1.0f};
    extern const iaColor4f IGOR_THEME_FIELD = {0.176f, 0.176f, 0.188f, 1.0f};
    extern const iaColor4f IGOR_THEME_BUTTON = {0.227f, 0.227f, 0.243f, 1.0f};
    extern const iaColor4f IGOR_THEME_BUTTON_HOVER = {0.290f, 0.290f, 0.314f, 1.0f};
    extern const iaColor4f IGOR_THEME_BUTTON_PRESSED = {0.173f, 0.173f, 0.188f, 1.0f};
    extern const iaColor4f IGOR_THEME_BUTTON_DISABLED = {0.165f, 0.165f, 0.173f, 1.0f};
    extern const iaColor4f IGOR_THEME_ACCENT = {0.216f, 0.580f, 1.000f, 1.0f};
    extern const iaColor4f IGOR_THEME_TEXT = {0.902f, 0.902f, 0.902f, 1.0f};

    IGOR_DISABLE_WARNING(4100)


    iWidgetDefaultTheme::iWidgetDefaultTheme(iTexturePtr fontTexture)
    {
        _font = iTextureFont::create(fontTexture);

        iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                           {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Cache},
                           {IGOR_RESOURCE_PARAM_GENERATE, true},
                           {IGOR_RESOURCE_PARAM_TEXTURE_PATTERN, iTexturePattern::CheckerBoard},
                           {IGOR_RESOURCE_PARAM_PRIMARY_COLOR, iaColor4f::gray},
                           {IGOR_RESOURCE_PARAM_SECONDARY_COLOR, iaColor4f::lightGray},
                           {IGOR_RESOURCE_PARAM_TEXTURE_WIDTH, 128},
                           {IGOR_RESOURCE_PARAM_TEXTURE_HEIGHT, 128}});

        _checkerBoardTexture = iResourceManager::getInstance().loadResource<iTexture>(param);
    }

    void iWidgetDefaultTheme::draw(iWidgetPicturePtr widget)
    {
        const auto &background = widget->getBackground();
        const auto &foreground = widget->getForeground();
        const auto rect = widget->getActualRect();
        const bool enabled = widget->isEnabled();
        const auto state = widget->getState();
        const auto texture = widget->getTexture();
        const auto checkerBoard = widget->isCheckerBoardEnabled();

        if (!checkerBoard && background._a != 0.0f)
        {
            iRenderer::getInstance().drawFilledRectangle(rect, background);
        }

        const iaColor4f &color = enabled ? foreground : COLOR_TEXT_DISABLED;
        if (texture != nullptr)
        {
            if (texture->hasTransparency() &&
                checkerBoard)
            {
                const float32 scale = static_cast<float32>(texture->getWidth()) / 128.0f;
                const float32 aspect = static_cast<float32>(texture->getHeight()) / static_cast<float32>(texture->getWidth());
                iRenderer::getInstance().drawTexturedRectangle(rect, _checkerBoardTexture, iaColor4f::white, false, iaVector2f(scale, aspect * scale));
            }

            iRenderer::getInstance().drawTexturedRectangle(rect, texture, color, texture->hasTransparency());
        }
        else
        {
            iRenderer::getInstance().drawFilledRectangle(rect, COLOR_FIELD);
            iRenderer::getInstance().drawRectangle(rect, COLOR_BORDER);
            iRenderer::getInstance().drawLine(rect.getTopLeft(), rect.getBottomRight(), COLOR_BORDER);
            iRenderer::getInstance().drawLine(rect.getTopRight(), rect.getBottomLeft(), COLOR_BORDER);
        }

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetSpacerPtr widget)
    {
        iRenderer::getInstance().drawFilledRectangle(widget->getActualRect(), widget->isEnabled() ? widget->getBackground() : COLOR_BUTTON_DISABLED);
    }

    void iWidgetDefaultTheme::draw(iWidgetTabsPtr widget)
    {
        const auto rect = widget->getActualRect();
        const int32 tabBarHeight = widget->getTabBarHeight();
        const iaRectanglef contentRect(rect._x, rect._y + tabBarHeight, rect._width, rect._height - tabBarHeight);

        iRenderer::getInstance().drawFilledRectangle(contentRect, COLOR_PANEL);
        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawRectangle(contentRect, COLOR_BORDER);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), widget->getState());
    }

    void iWidgetDefaultTheme::draw(iWidgetLabelPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto &text = widget->getText();
        const auto maxTextWidth = static_cast<int32>(widget->getMaxTextWidth() * iWidget::getScale());
        const auto state = widget->getState();

        drawText(rect, text, maxTextWidth);

        DRAW_DEBUG_OUTPUT_OLD(rect, state);
    }

    void iWidgetDefaultTheme::draw(iWidgetButtonPtr widget)
    {
        const auto scale = iWidget::getScale();
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();
        const auto &background = widget->getBackground();
        const auto &foreground = widget->getForeground();
        const bool checked = widget->isCheckable() && widget->isChecked();
        const float32 offset = state == iWidgetState::Pressed ? scale : 0;
        iTexturePtr texture = widget->getBackgroundTexture();
        iTexturePtr icon = widget->getIcon();
        const auto &text = widget->getText();
        const auto halign = widget->getHorizontalTextAlignment();
        const auto valign = widget->getVerticalTextAlignment();
        const bool selected = widget->isSelectable() && widget->isSelected();
        const auto borderStyle = widget->getBorderStyle();

        const bool flat = borderStyle == iWidgetButtonBorderStyle::None || background._a == 0.0f;

        if (texture == nullptr)
        {
            if (flat)
            {
                if (enabled && state == iWidgetState::Pressed)
                {
                    iRenderer::getInstance().drawFilledRectangle(rect, COLOR_BUTTON_PRESSED);
                }
                else if (enabled && (state == iWidgetState::Highlighted ||
                                     state == iWidgetState::Clicked ||
                                     state == iWidgetState::DoubleClicked))
                {
                    iRenderer::getInstance().drawFilledRectangle(rect, COLOR_BUTTON_HOVER);
                }
            }
            else
            {
                drawButtonFrame(rect, state, enabled, {COLOR_BUTTON});
            }
        }
        else
        {
            if (state == iWidgetState::Highlighted ||
                state == iWidgetState::Pressed)
            {
                iRenderer::getInstance().drawFilledRectangle(rect, state == iWidgetState::Pressed ? COLOR_BUTTON_PRESSED : COLOR_BUTTON_HOVER);
            }

            const iaRectanglef picRect(rect._x + offset, rect._y + offset, rect._width, rect._height);
            const iaColor4f color = !enabled ? COLOR_TEXT_DISABLED : (background._a == 0.0f || background == iaColor4f::white ? COLOR_TEXT : background);
            iRenderer::getInstance().drawTexturedRectangle(picRect, texture, color, texture->hasTransparency());
        }

        if (icon != nullptr)
        {
            float32 maxIconSize = std::min(rect._width, rect._height);
            iaRectanglef picRect;

            switch (halign)
            {
            case iHorizontalAlignment::Left:
                picRect.set(rect.getRight() - offset - rect._height, rect._y + offset, rect._height, rect._height);
                break;

            case iHorizontalAlignment::Center:
                picRect.set(rect._x + offset + rect._width * 0.5 - maxIconSize * 0.5, rect._y + offset, rect._height, rect._height);
                break;

            case iHorizontalAlignment::Right:
                picRect.set(rect._x + offset, rect._y + offset, rect._height, rect._height);
                break;
            };

            const iaColor4f &color = enabled ? foreground : COLOR_TEXT_DISABLED;
            iRenderer::getInstance().drawTexturedRectangle(picRect, icon, enabled ? (foreground == iaColor4f::black ? COLOR_TEXT : foreground) : COLOR_TEXT_DISABLED, icon->hasTransparency());
        }

        const bool checkBox = widget->hasCheckBox();
        if (checkBox)
        {
            const float32 size = 14.0f * scale;
            const float32 x = rect._x + 6.0f * scale + offset;
            const float32 y = rect._y + (rect._height - size) * 0.5f + offset;
            const iaRectanglef box(x, y, size, size);

            iRenderer::getInstance().drawFilledRectangle(box, !enabled ? COLOR_BUTTON_DISABLED : (checked ? COLOR_ACCENT : COLOR_FIELD));
            iRenderer::getInstance().setLineWidth(_defaultLineWidth);
            iRenderer::getInstance().drawRectangle(box, COLOR_BORDER);

            if (checked)
            {
                const iaColor4f &color = enabled ? COLOR_WHITE : COLOR_TEXT_DISABLED;
                iRenderer::getInstance().drawLine(x + size * 0.2f, y + size * 0.5f, x + size * 0.43f, y + size * 0.75f, color);
                iRenderer::getInstance().drawLine(x + size * 0.43f, y + size * 0.75f, x + size * 0.82f, y + size * 0.25f, color);
            }
        }

        if (!text.isEmpty())
        {
            float32 textwidth = _font->measureWidth(text, getFontSize());
            int32 textX = rect._x;
            int32 textY = rect._y;
            switch (halign)
            {
            case iHorizontalAlignment::Left:
                textX += 2 * scale;
                if (checkBox)
                {
                    textX += 24 * scale;
                }
                break;

            case iHorizontalAlignment::Center:
                textX += (rect._width - textwidth) * 0.5f;
                break;

            case iHorizontalAlignment::Right:
                textX += rect._width - 2 * scale - textwidth;
                break;
            };

            switch (valign)
            {
            case iVerticalAlignment::Top:
                textY += 2 * scale;
                break;

            case iVerticalAlignment::Center:
                textY += static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f);
                break;

            case iVerticalAlignment::Bottom:
                textY += rect._height - 2 * scale - static_cast<int32>(getFontSize());
                break;
            };

            const iaRectanglef textRect(textX + offset, textY + offset, 0, 0);
            drawButtonText(textRect, text, enabled);
        }

        // comes last since it is semi transparent
        if (checked && !checkBox)
        {
            iRenderer::getInstance().drawFilledRectangle(rect, COLOR_ACCENT_FILL);
            iRenderer::getInstance().drawRectangle(rect, COLOR_ACCENT);
        }
        else if (selected)
        {
            iRenderer::getInstance().drawFilledRectangle(rect, COLOR_ACCENT_FILL);
            iRenderer::getInstance().drawRectangle(rect, COLOR_ACCENT);
        }

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::drawSelection(const iaRectanglef &rect)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_ACCENT_FILL);
        iRenderer::getInstance().drawRectangle(rect, COLOR_ACCENT);
    }

    void iWidgetDefaultTheme::drawDrag(const iaVector2f &pos, const iDrag &drag)
    {
        iTexturePtr texture = drag.getTexture();
        if (texture == nullptr)
        {
            return;
        }

        const float32 srcHeight = texture->getHeight();
        const float32 srcWidth = texture->getWidth();
        const float32 aspect = srcHeight / srcWidth;

        const float32 scale = iWidget::getScale();

        float32 newHeight = 64 * scale;
        float32 newWidth = 64 * scale;

        if (srcWidth > srcHeight)
        {
            newHeight = newWidth * aspect;
        }
        else
        {
            newWidth = newHeight * (1.0 / aspect);
        }

        const iaRectanglef rect(pos._x, pos._y, newWidth, newHeight);
        iRenderer::getInstance().drawTexturedRectangle(rect, texture, iaColor4f::white, true);

        iRenderer::getInstance().setLineWidth(4 * scale);

        const iaColor4f green(0.0, 0.75, 0.0, 0.75);
        const iaColor4f red(0.75, 0.0, 0.0, 0.75);

        switch (drag.getDragState())
        {
        case iDragState::Accepted:
            iRenderer::getInstance().drawLine(rect.getBottomRight() + iaVector2f(-6, -6) * scale,
                                              rect.getBottomRight() + iaVector2f(2, 6) * scale, green);
            iRenderer::getInstance().drawLine(rect.getBottomRight() + iaVector2f(2, 6) * scale,
                                              rect.getBottomRight() + iaVector2f(6, -2) * scale, green);
            break;
        case iDragState::Rejected:
            iRenderer::getInstance().drawLine(rect.getBottomRight() + iaVector2f(-6, -6) * scale,
                                              rect.getBottomRight() + iaVector2f(6, 6) * scale, red);
            iRenderer::getInstance().drawLine(rect.getBottomRight() + iaVector2f(-6, 6) * scale,
                                              rect.getBottomRight() + iaVector2f(6, -6) * scale, red);
            break;
        case iDragState::Neutral:
        default:
            break;
        }

        iRenderer::getInstance().setLineWidth(1);
    }

    void iWidgetDefaultTheme::draw(iWidgetCheckBoxPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();
        const bool checked = widget->isChecked();

        iaColor4f fill = enabled ? COLOR_FIELD : COLOR_BUTTON_DISABLED;
        if (checked && enabled)
        {
            fill = COLOR_ACCENT;
        }
        else if (enabled && state == iWidgetState::Pressed)
        {
            fill = COLOR_BUTTON_PRESSED;
        }
        else if (enabled && state != iWidgetState::Standby)
        {
            fill = COLOR_BUTTON_HOVER;
        }

        iRenderer::getInstance().drawFilledRectangle(rect, fill);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawLine(rect._x, rect._y + rect._height, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x + rect._width, rect._y, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);

        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x + rect._width, rect._y, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x, rect._y + rect._height, COLOR_BORDER);

        if (checked)
        {
            const iaColor4f &color = enabled ? COLOR_WHITE : COLOR_TEXT_DISABLED;

            iRenderer::getInstance().drawLine(rect._x + 4, rect._y + 8, rect._x + rect._width / 2, rect._y + rect._height - 5, color);
            iRenderer::getInstance().drawLine(rect._x + 5, rect._y + 8, rect._x + rect._width / 2 + 1, rect._y + rect._height - 5, color);

            iRenderer::getInstance().drawLine(rect._x + rect._width - 5, rect._y + 4, rect._x + rect._width / 2, rect._y + rect._height - 5, color);
            iRenderer::getInstance().drawLine(rect._x + rect._width - 4, rect._y + 4, rect._x + rect._width / 2 + 1, rect._y + rect._height - 5, color);
        }

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetTextEditPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();
        const auto &text = widget->getText();

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        // draw stencil pattern
        iRenderer::getInstance().setStencilTestActive(true);
        iRenderer::getInstance().setStencilFunction(iStencilFunction::Always, 1, 0xff);
        iRenderer::getInstance().setStencilOperation(iStencilOperation::Keep, iStencilOperation::Keep, iStencilOperation::Replace);
        iRenderer::getInstance().setStencilMask(0xff);

        iRenderer::getInstance().drawFilledRectangle(rect, enabled ? COLOR_FIELD : COLOR_BUTTON_DISABLED);

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        iRenderer::getInstance().setStencilMask(0xff);
        iRenderer::getInstance().setStencilFunction(iStencilFunction::Equal, 1, 0xff);

        // render text
        iRenderer::getInstance().setFont(_font);
        iRenderer::getInstance().setFontSize(getFontSize());
        iRenderer::getInstance().setFontLineHeight(_fontLineHeight);

        iRenderer::getInstance().drawString(rect._x, rect._y, text, enabled ? COLOR_TEXT : COLOR_TEXT_DISABLED);

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        iRenderer::getInstance().setStencilTestActive(false);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawRectangle(rect, widget->hasKeyboardFocus() && enabled ? COLOR_ACCENT : COLOR_BORDER);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iDialogPtr dialog)
    {
        const auto rect = dialog->getActualRect();
        const auto clientRect = dialog->getActualClientRect();
        const auto &title = dialog->getTitle();
        const auto state = dialog->getState();

        if (!dialog->isDocked())
        {
            drawShadowRect(rect);
        }

        if (dialog->hasHeader())
        {
            iRenderer::getInstance().drawFilledRectangle(rect._x, rect._y, rect._width, getDialogTitleHeight(), COLOR_TITLE);

            if (!title.isEmpty())
            {
                iaRectanglef titleRect = rect;
                titleRect.adjust(5 * iWidget::getScale(), (getDialogTitleHeight() - getFontSize()) * 0.5, 0, 0);
                drawText(titleRect, title, 0.0f);
            }
        }

        iRenderer::getInstance().drawFilledRectangle(clientRect, COLOR_BACKGROUND);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawRectangle(rect, COLOR_BORDER);

        DRAW_DEBUG_OUTPUT(rect, dialog->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetColorPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto &color = widget->getColor();

        const iaVector2f tiling(rect._width / _checkerBoardTexture->getWidth() * 4,
                                rect._height / _checkerBoardTexture->getHeight() * 4);
        iRenderer::getInstance().drawTexturedRectangle(rect._x, rect._y, rect._width, rect._height, _checkerBoardTexture, iaColor4f::white, false, tiling);

        iaRectanglef rectLeft = rect;
        rectLeft._width = rect._width * 0.5;
        iRenderer::getInstance().drawFilledRectangle(rectLeft, color);

        iaColor4f colorNoAlpha = color;
        colorNoAlpha._a = 1.0f;
        rectLeft._x += rectLeft._width;
        iRenderer::getInstance().drawFilledRectangle(rectLeft, colorNoAlpha);

        iRenderer::getInstance().drawRectangle(rect, COLOR_BORDER);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetGroupBoxPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto &text = widget->getText();

        float32 x = static_cast<float32>(rect._x);
        float32 y = static_cast<float32>(rect._y);
        float32 w = static_cast<float32>(rect._width);
        float32 h = static_cast<float32>(rect._height);

        if (widget->isCollapsible())
        {
            const float32 fontSize = getFontSize();
            const float32 padding = 4.0f * iWidget::getScale();
            const float32 headerHeight = static_cast<float32>(widget->getHeaderHeight()) - padding;
            const float32 centerY = y + headerHeight * 0.5f;
            const iaColor4f background = (state == iWidgetState::Highlighted || state == iWidgetState::Pressed) ? COLOR_FIELD : COLOR_TITLE;

            iRenderer::getInstance().drawFilledRectangle(iaRectanglef(x, y, w, headerHeight), background);

            const float32 arrowX = x + fontSize * 0.65f;
            const float32 arrow = fontSize * 0.25f;
            iRenderer::getInstance().setLineWidth(_defaultLineWidth);
            if (widget->isCollapsed())
            {
                iRenderer::getInstance().drawLine(arrowX - arrow * 0.5f, centerY - arrow, arrowX + arrow * 0.5f, centerY, COLOR_TEXT);
                iRenderer::getInstance().drawLine(arrowX + arrow * 0.5f, centerY, arrowX - arrow * 0.5f, centerY + arrow, COLOR_TEXT);
            }
            else
            {
                iRenderer::getInstance().drawLine(arrowX - arrow, centerY - arrow * 0.5f, arrowX, centerY + arrow * 0.5f, COLOR_TEXT);
                iRenderer::getInstance().drawLine(arrowX, centerY + arrow * 0.5f, arrowX + arrow, centerY - arrow * 0.5f, COLOR_TEXT);
            }

            drawText(iaRectanglef(static_cast<int32>(x + fontSize * 1.5f), static_cast<int32>(centerY - fontSize * 0.5f)), text, 0);

            if (!widget->isHeaderOnly() &&
                !widget->isCollapsed())
            {
                iRenderer::getInstance().drawRectangle(iaRectanglef(x, y, w, h), COLOR_BORDER);
            }

            DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
            return;
        }

        if (!text.isEmpty())
        {
            y += getFontSize() * 0.5f;
            h -= getFontSize() * 0.5f;
        }

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);

        if (text == "")
        {
            iRenderer::getInstance().drawLine(x, y, x + w, y, COLOR_BORDER);
        }
        else
        {
            iRenderer::getInstance().drawLine(x, y, x + getFontSize(), y, COLOR_BORDER);
            iRenderer::getInstance().drawLine(x + _font->measureWidth(text, getFontSize()) + getFontSize() * 2.0f, y, x + w, y, COLOR_BORDER);
        }

        if (!widget->isHeaderOnly())
        {
            iRenderer::getInstance().drawLine(x, y, x, y + h, COLOR_BORDER);
            iRenderer::getInstance().drawLine(x, y + h, x + w, y + h, COLOR_BORDER);
            iRenderer::getInstance().drawLine(x + w, y, x + w, y + h, COLOR_BORDER);
        }

        drawText(iaRectanglef(static_cast<int32>(rect._x + getFontSize() * 1.5f), static_cast<int32>(rect._y + getFontSize() * 0.1f)), text, 0);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetLineTextEditPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto &text = widget->getText();
        const auto textwidth = _font->measureWidth(text, getFontSize());
        const auto enabled = widget->isEnabled();
        const auto hTextAlign = widget->getHorizontalTextAlignment();
        const auto vTextAlign = widget->getVerticalTextAlignment();
        const auto cursorPos = widget->getCursorPosPix();
        const auto keyboardFocus = widget->hasKeyboardFocus();

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        // draw stencil pattern
        iRenderer::getInstance().setStencilTestActive(true);
        iRenderer::getInstance().setStencilFunction(iStencilFunction::Always, 1, 0xff);
        iRenderer::getInstance().setStencilOperation(iStencilOperation::Keep, iStencilOperation::Keep, iStencilOperation::Replace);
        iRenderer::getInstance().setStencilMask(0xff);

        iRenderer::getInstance().drawFilledRectangle(rect, enabled ? COLOR_FIELD : COLOR_BUTTON_DISABLED);

        int32 relativeTextPosX = 0;
        int32 relatoveTextPosY = 0;

        switch (hTextAlign)
        {
        case iHorizontalAlignment::Left:
            relativeTextPosX += 2;
            break;

        case iHorizontalAlignment::Right:
            relativeTextPosX += rect._width - 2 - static_cast<int32>(textwidth);
            break;

        case iHorizontalAlignment::Center:
            relativeTextPosX += static_cast<int32>((static_cast<float32>(rect._width) - textwidth) * 0.5f);
            break;
        };

        switch (vTextAlign)
        {
        case iVerticalAlignment::Top:
            relatoveTextPosY += rect._height - 2 - static_cast<int32>(getFontSize());
            break;

        case iVerticalAlignment::Bottom:
            relatoveTextPosY += 2;
            break;

        case iVerticalAlignment::Center:
            relatoveTextPosY += static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f);
            break;
        };

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        iRenderer::getInstance().setStencilMask(0xff);
        iRenderer::getInstance().setStencilFunction(iStencilFunction::Equal, 1, 0xff);

        if (keyboardFocus)
        {
            int scrollOffset = 0;

            if (relativeTextPosX + cursorPos > rect._width)
            {
                scrollOffset = rect._width - (relativeTextPosX + cursorPos) - 5;
            }
            else if (relativeTextPosX + cursorPos < 0)
            {
                scrollOffset = 5 - relativeTextPosX;
            }

            relativeTextPosX += scrollOffset;

            iRenderer::getInstance().drawFilledRectangle(rect._x + relativeTextPosX + cursorPos, rect._y + relatoveTextPosY, 2.0f, getFontSize(), COLOR_ACCENT);
        }

        // render text
        iRenderer::getInstance().setFont(_font);
        iRenderer::getInstance().setFontSize(getFontSize());
        iRenderer::getInstance().setFontLineHeight(_fontLineHeight);

        iRenderer::getInstance().drawString(rect._x + relativeTextPosX, rect._y + relatoveTextPosY, text, enabled ? COLOR_TEXT : COLOR_TEXT_DISABLED);

        // force draw call before changing the stencil settings
        iRenderer::getInstance().flush();

        iRenderer::getInstance().setStencilTestActive(false);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        const iaColor4f &border = keyboardFocus && enabled ? COLOR_ACCENT : COLOR_BORDER;
        iRenderer::getInstance().drawRectangle(rect, border);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetNumberChooserPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();
        const auto buttonUpState = widget->getButtonUpState();
        const auto buttonDownState = widget->getButtonDownState();

        iRenderer::getInstance().drawFilledRectangle(rect, enabled ? COLOR_FIELD : COLOR_BUTTON_DISABLED);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawLine(rect._x, rect._y + rect._height, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x + rect._width, rect._y, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);

        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x + rect._width, rect._y, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x, rect._y + rect._height, COLOR_BORDER);

        drawButton(iaRectanglef(rect._x + rect._width - rect._height - 1, rect._y + 1, rect._height, rect._height / 2 - 1),
                   "+", iHorizontalAlignment::Center, iVerticalAlignment::Center, nullptr, nullptr, buttonUpState, enabled, false);
        drawButton(iaRectanglef(rect._x + rect._width - rect._height - 1, rect._y + rect._height / 2, rect._height, rect._height / 2 - 1),
                   "-", iHorizontalAlignment::Center, iVerticalAlignment::Center, nullptr, nullptr, buttonDownState, enabled, false);

        const auto text = iaString::toString(widget->getValue(), widget->getAfterPoint()) + widget->getPostFix();
        iaRectanglef textRect(rect._x + static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f),
                              rect._y + static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f), 0, 0);
        drawText(textRect, text, 0);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetSelectBoxPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();

        iRenderer::getInstance().drawFilledRectangle(rect, enabled ? COLOR_FIELD : COLOR_BUTTON_DISABLED);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawLine(rect._x, rect._y + rect._height, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x + rect._width, rect._y, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);

        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x + rect._width, rect._y, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x, rect._y + rect._height, COLOR_BORDER);

        const iaRectanglef buttonRect(rect._x + rect._width - rect._height, rect._y + 1, rect._height - 1, rect._height - 2);
        drawButton(buttonRect, "V", iHorizontalAlignment::Center, iVerticalAlignment::Center, nullptr, nullptr, widget->getButtonState(), enabled, false);

        iaString text = widget->getSelectedValue();
        const iaRectanglef textRect(rect._x + static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f),
                                    rect._y + static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f) + 1, 0, 0);
        if (widget->isElidingText() && _font != nullptr)
        {
            const float32 available = buttonRect._x - textRect._x - 2.0f * iWidget::getScale();
            if (_font->measureWidth(text, getFontSize()) > available)
            {
                const iaString full = text;
                const iaString ellipsis("...");
                text = iaString();
                if (_font->measureWidth(ellipsis, getFontSize()) <= available)
                {
                    int32 low = 0;
                    int32 high = static_cast<int32>(full.getLength()) - 1;
                    while (low < high)
                    {
                        const int32 mid = (low + high + 1) / 2;
                        if (_font->measureWidth(full.getSubString(0, mid) + ellipsis, getFontSize()) <= available)
                        {
                            low = mid;
                        }
                        else
                        {
                            high = mid - 1;
                        }
                    }
                    text = full.getSubString(0, low) + ellipsis;
                }
            }
        }
        drawText(textRect, text, 0);

        DRAW_DEBUG_OUTPUT(rect, widget->getID(), state);
    }

    void iWidgetDefaultTheme::draw(iWidgetSliderPtr widget)
    {
        const auto rect = widget->getActualRect();
        const auto state = widget->getState();
        const auto enabled = widget->isEnabled();
        const auto max = widget->getMaxValue();
        const auto min = widget->getMinValue();
        const auto value = widget->getValue();
        const auto backgroundTexture = widget->getBackgroundTexture();
        const auto texture = widget->getTexture();

        if (texture != nullptr)
        {
            drawPicture(iaRectanglef(rect._x, rect._y + rect._height / 4, rect._width, rect._height / 2), texture, state, enabled);
        }

        if (backgroundTexture == nullptr &&
            texture == nullptr)
        {
            const float32 scale = iWidget::getScale();
            const float32 trackHeight = 4.0f * scale;
            const iaRectanglef trackRect(rect._x, rect._y + rect._height * 0.5f - trackHeight * 0.5f, rect._width, trackHeight);
            iRenderer::getInstance().drawFilledRectangle(trackRect, COLOR_TRACK);
            iRenderer::getInstance().drawRectangle(trackRect, COLOR_BORDER);
            const float32 fillFactor = (max - min) != 0.0f ? value / (max - min) : 0.0f;
            iaRectanglef fillRect = trackRect;
            fillRect._width = trackRect._width * fillFactor;
            iRenderer::getInstance().drawFilledRectangle(fillRect, enabled ? COLOR_ACCENT : COLOR_TEXT_DISABLED);
        }

        const float32 factor = value / (max - min);
        const float32 offset = (rect._width - 9) * factor;

        iaRectanglef buttonRect;

        buttonRect.setHeight(rect._height);
        buttonRect.setWidth(9);
        buttonRect.setY(rect._y);
        buttonRect.setX(rect._x + static_cast<int32>(offset));

        drawButton(buttonRect, "", iHorizontalAlignment::Center, iVerticalAlignment::Center, nullptr, nullptr, iWidgetState::Highlighted, enabled, false);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // TODO create new interfaces like the one above
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    void iWidgetDefaultTheme::drawTooltip(const iaVector2f &pos, const iaString &text)
    {
        const float32 scale = iWidget::getScale();
        float32 textWidth = std::min(600.0f * scale, _font->measureWidth(text, getFontSize()));
        float32 textHeight = _font->measureHeight(text, getFontSize(), textWidth);

        iaRectanglef rect(pos._x, pos._y, textWidth + 10 * scale, textHeight + 10 * scale);
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_FIELD);
        iRenderer::getInstance().drawRectangle(rect, COLOR_BORDER);

        rect.adjust(5 * scale, 5 * scale, 0, 0);
        drawText(rect, text, textWidth);
    }

    void iWidgetDefaultTheme::drawGradient(const iaRectanglef &rect, const iaKeyFrameGraphColor4f &gradient)
    {
        iRenderer::getInstance().setLineWidth(1);

        iaColor4f color;

        for (int i = 0; i < rect._width; ++i)
        {
            float32 indexPosX = static_cast<float32>(rect._x + i) + 0.5f;
            float32 halfHeight = static_cast<float32>(rect._height) * 0.5f;

            color = gradient.getValue(static_cast<float32>(i) / static_cast<float32>(rect._width));
            // TODO iRenderer::getInstance().setMaterial TODO(true);
            iRenderer::getInstance().drawLine(indexPosX, static_cast<float32>(rect._y) + halfHeight + 0.5f, indexPosX, static_cast<float32>(rect._y + rect._height) + 0.5f, color);
            // TODO iRenderer::getInstance().setMaterial TODO(false);
            color._a = 1.0;
            iRenderer::getInstance().drawLine(indexPosX, static_cast<float32>(rect._y) + 0.5f, indexPosX, static_cast<float32>(rect._y) + halfHeight + 0.5f, color);
        }
    }

    void iWidgetDefaultTheme::drawGridHighlight(const iaRectanglef &rect)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_BUTTON_HOVER);
    }

    void iWidgetDefaultTheme::drawGridSelection(const iaRectanglef &rect)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_ACCENT_FILL);
        iRenderer::getInstance().drawRectangle(rect, COLOR_ACCENT);
    }

    void iWidgetDefaultTheme::drawGridCell(const iaRectanglef &rect, iWidgetState state)
    {
        DRAW_DEBUG_OUTPUT_OLD(rect, state);
    }

    void iWidgetDefaultTheme::drawGraphFrame(const iaRectanglef &rect, iWidgetState state, bool enabled)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_PANEL);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);

        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x + rect._width, rect._y, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x, rect._y, rect._x, rect._y + rect._height, COLOR_BORDER);

        iRenderer::getInstance().drawLine(rect._x, rect._y + rect._height, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);
        iRenderer::getInstance().drawLine(rect._x + rect._width, rect._y, rect._x + rect._width, rect._y + rect._height, COLOR_BORDER);
    }

    void iWidgetDefaultTheme::drawBackgroundFrame(const iaRectanglef &rect, iWidgetState state, bool enabled)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_PANEL);

        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawRectangle(rect, COLOR_BORDER);
    }

    static void drawChecked(const iaRectanglef &rect)
    {
        iRenderer::getInstance().drawFilledRectangle(rect, COLOR_ACCENT_FILL);
        iRenderer::getInstance().drawRectangle(rect, COLOR_ACCENT);
    }

    void iWidgetDefaultTheme::drawButton(const iaRectanglef &rect, const iaColor4f &color, iWidgetState state, bool enabled, bool checked)
    {
        drawButtonFrame(rect, state, enabled, {color});

        if (checked)
        {
            drawChecked(rect);
        }
    }

    void iWidgetDefaultTheme::drawButton(const iaRectanglef &rect, const iaString &text, iHorizontalAlignment align, iVerticalAlignment valign, iTexturePtr texture, iTexturePtr icon, iWidgetState state, bool enabled, bool checked)
    {
        int32 offset = 0;
        if (state == iWidgetState::Pressed)
        {
            offset = +1;
        }

        if (texture == nullptr)
        {
            drawButtonFrame(rect, state, enabled, {COLOR_BUTTON});
        }
        else
        {
            if (state == iWidgetState::Highlighted ||
                state == iWidgetState::Pressed)
            {
                iRenderer::getInstance().drawFilledRectangle(rect, COLOR_BUTTON_HOVER);
            }
        }

        if (texture != nullptr)
        {
            iaRectanglef picRect(rect._x + offset, rect._y + offset, rect._width, rect._height);
            drawPicture(picRect, texture, state, enabled);
        }

        if (!text.isEmpty())
        {
            float32 textwidth = _font->measureWidth(text, getFontSize());
            int32 textX = rect._x;
            int32 textY = rect._y;
            switch (align)
            {
            case iHorizontalAlignment::Left:
                textX += 2;
                break;

            case iHorizontalAlignment::Center:
                textX += (rect._width - textwidth) * 0.5f;
                break;

            case iHorizontalAlignment::Right:
                textX += rect._width - 2 - textwidth;
                break;
            };

            switch (valign)
            {
            case iVerticalAlignment::Top:
                textY += 2;
                break;

            case iVerticalAlignment::Center:
                textY += static_cast<int32>((static_cast<float32>(rect._height) - getFontSize()) * 0.5f);
                break;

            case iVerticalAlignment::Bottom:
                textY += rect._height - 2 - static_cast<int32>(getFontSize());
                break;
            };

            iaRectanglef textRect(textX + offset, textY + offset, 0, 0);
            drawButtonText(textRect, text, enabled);
        }

        if (icon != nullptr)
        {
            float32 maxIconSize = std::min(rect._width, rect._height);

            switch (align)
            {
            case iHorizontalAlignment::Left:
            {
                iaRectanglef picRect(rect.getRight() - offset - rect._height, rect._y + offset, rect._height, rect._height);
                drawPicture(picRect, icon, state, enabled);
            }
            break;

            case iHorizontalAlignment::Center:
                if (text.isEmpty())
                {
                    iaRectanglef picRect(rect._x + offset + rect._width * 0.5 - maxIconSize * 0.5, rect._y + offset, rect._height, rect._height);
                    drawPicture(picRect, icon, state, enabled);
                }
                break;

            case iHorizontalAlignment::Right:
            {
                iaRectanglef picRect(rect._x + offset, rect._y + offset, rect._height, rect._height);
                drawPicture(picRect, icon, state, enabled);
            }
            break;
            };
        }

        if (checked)
        {
            drawChecked(rect);
        }

        DRAW_DEBUG_OUTPUT_OLD(rect, state);
    }

    float32 iWidgetDefaultTheme::getDialogTitleHeight() const
    {
        return _fontSize * 1.5 * iWidget::getScale();
    }

    float32 iWidgetDefaultTheme::getDialogFrameWidth() const
    {
        return _frameWidth * iWidget::getScale();
    }

    float32 iWidgetDefaultTheme::getFontSize() const
    {
        return _fontSize * iWidget::getScale();
    }

    iTextureFontPtr iWidgetDefaultTheme::getFont() const
    {
        return _font;
    }

    void iWidgetDefaultTheme::drawText(const iaRectanglef &rect, const iaString &text, int32 textwidth)
    {
        iRenderer::getInstance().setFont(_font);
        iRenderer::getInstance().setFontSize(getFontSize());
        iRenderer::getInstance().setFontLineHeight(_fontLineHeight);
        iRenderer::getInstance().drawString(rect._x, rect._y, text, COLOR_TEXT, textwidth);
    }

    void iWidgetDefaultTheme::drawGraphGridlines(const iaRectanglef &rect, float32 lineWidth, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled)
    {
        if (lineWidth > 0.0)
        {
            iRenderer::getInstance().setLineWidth(lineWidth);

            const iaColor4f &color = enabled ? COLOR_TEXT_MUTED : COLOR_TEXT_DISABLED;

            for (auto verticalLine : verticalLines)
            {
                iRenderer::getInstance().drawLine(rect._x + static_cast<int32>(verticalLine._x), rect._y, rect._x + static_cast<int32>(verticalLine._x), rect._y + rect._height, color);
            }

            for (auto horizontalLine : horizontalLines)
            {
                iRenderer::getInstance().drawLine(rect._x, rect._y + static_cast<int32>(horizontalLine._x), rect._x + rect._width, rect._y + static_cast<int32>(horizontalLine._x), color);
            }
        }
    }

    void iWidgetDefaultTheme::drawGraphLabels(const iaRectanglef &rect, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled)
    {

        const iaColor4f &color = enabled ? COLOR_TEXT_MUTED : COLOR_TEXT_DISABLED;
        const float32 fontSize = getFontSize() * 0.75f;

        iRenderer::getInstance().setFont(_font);
        iRenderer::getInstance().setFontSize(fontSize);
        iaString value;

        for (int i = 0; i < verticalLines.size(); ++i)
        {
            value = iaString::toString(verticalLines[i]._y, 2);

            if (i < verticalLines.size() - 1)
            {
                iRenderer::getInstance().drawString(rect._x + verticalLines[i]._x + 2, rect._y + rect._height - 2 - fontSize, value, color);
            }
            else
            {
                iRenderer::getInstance().drawString(rect._x + verticalLines[i]._x - fontSize - 2, rect._y + rect._height - 2 - fontSize, value, color);
            }
        }

        bool first = true;
        for (auto horizontalLine : horizontalLines)
        {
            value = iaString::toString(horizontalLine._y, 2);

            if (first)
            {
                iRenderer::getInstance().drawString(rect._x + 2 + fontSize, rect._y + horizontalLine._x + 2, value, color);
                first = false;
            }
            else
            {
                iRenderer::getInstance().drawString(rect._x + 2 + fontSize, rect._y + horizontalLine._x - fontSize, value, color);
            }
        }
    }

    void iWidgetDefaultTheme::drawGraph(const iaRectanglef &rect, const iaColor4f &lineColor, const iaColor4f &pointColor, float32 lineWidth, float32 pointSize, const std::vector<iaVector2f> &points)
    {
        iaVector2f currentPoint;
        iaVector2f lastPoint;

        if (lineWidth > 0.0)
        {
            iRenderer::getInstance().setLineWidth(lineWidth);

            for (int i = 0; i < points.size(); ++i)
            {
                currentPoint._x = points[i]._x + rect._x;
                currentPoint._y = points[i]._y + rect._y;

                if (i > 0)
                {
                    iRenderer::getInstance().drawLine(lastPoint, currentPoint, lineColor);
                }

                lastPoint = currentPoint;
            }
        }

        if (pointSize > 0.0)
        {
            iRenderer::getInstance().setPointSize(pointSize);

            for (int i = 0; i < points.size(); ++i)
            {
                currentPoint._x = points[i]._x + rect._x;
                currentPoint._y = points[i]._y + rect._y;

                iRenderer::getInstance().drawPoint(currentPoint, pointColor);
            }
        }

        DRAW_DEBUG_OUTPUT_OLD(rect, iWidgetState::Pressed);
    }

    void iWidgetDefaultTheme::drawPicture(const iaRectanglef &rect, iTexturePtr texture, iWidgetState state, bool enabled)
    {
        const iaColor4f &color = enabled ? COLOR_WHITE : COLOR_TEXT_DISABLED;
        iRenderer::getInstance().drawTexturedRectangle(static_cast<float32>(rect._x), static_cast<float32>(rect._y), static_cast<float32>(rect._width), static_cast<float32>(rect._height), texture, color, texture->hasTransparency());

        DRAW_DEBUG_OUTPUT_OLD(rect, state);
    }

    void iWidgetDefaultTheme::drawButtonText(const iaRectanglef &rect, const iaString &text, bool enabled)
    {
        iRenderer::getInstance().setFont(_font);
        iRenderer::getInstance().setFontSize(getFontSize());
        iRenderer::getInstance().setFontLineHeight(_fontLineHeight);
        iRenderer::getInstance().drawString(rect._x, rect._y, text, enabled ? COLOR_TEXT : COLOR_TEXT_DISABLED);
    }

    void iWidgetDefaultTheme::drawButtonFrame(const iaRectanglef &rect, iWidgetState state, bool enabled, const std::vector<iaColor4f> &colors)
    {
        con_assert(!colors.empty(), "need one color at least");

        const bool themed = colors[0]._r == COLOR_BUTTON._r && colors[0]._g == COLOR_BUTTON._g && colors[0]._b == COLOR_BUTTON._b;
        iaColor4f fill = colors[0];

        if (!enabled)
        {
            fill = themed ? COLOR_BUTTON_DISABLED : colors[0];
            if (!themed)
            {
                fill._r *= 0.7f;
                fill._g *= 0.7f;
                fill._b *= 0.7f;
            }
        }
        else if (state == iWidgetState::Pressed)
        {
            if (themed)
            {
                fill = COLOR_BUTTON_PRESSED;
            }
            else
            {
                fill._r *= 0.8f;
                fill._g *= 0.8f;
                fill._b *= 0.8f;
            }
        }
        else if (state == iWidgetState::Highlighted ||
                 state == iWidgetState::Clicked ||
                 state == iWidgetState::DoubleClicked)
        {
            if (themed)
            {
                fill = COLOR_BUTTON_HOVER;
            }
            else
            {
                fill._r = std::min(1.0f, fill._r * 1.15f);
                fill._g = std::min(1.0f, fill._g * 1.15f);
                fill._b = std::min(1.0f, fill._b * 1.15f);
            }
        }

        iRenderer::getInstance().drawFilledRectangle(rect, fill);
        iRenderer::getInstance().setLineWidth(_defaultLineWidth);
        iRenderer::getInstance().drawRectangle(rect, colors.size() == 2 ? colors[1] : COLOR_BORDER);
    }

    void iWidgetDefaultTheme::drawShadowRect(const iaRectanglef &rect)
    {
        // draw shadow
        iaRectanglef shadowRect = rect;
        iaColor4f color(0.0, 0.0, 0.0, 0.09);

        for (int i = 0; i < 10; ++i)
        {
            shadowRect.adjust(-1, -1, 2, 2);
            iRenderer::getInstance().drawRectangle(shadowRect, color);
            color._a -= 0.009;
        }
    }

    IGOR_ENABLE_WARNING(4100)
} // namespace igor
