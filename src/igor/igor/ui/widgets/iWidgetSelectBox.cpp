// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetSelectBox.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/ui/dialogs/iDialogDropDownMenu.h>
#include <igor/data/iIntersection.h>
#include <igor/data/iAny.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

#include <sstream>

namespace igor
{

    iWidgetSelectBox::iWidgetSelectBox(const iWidgetPtr parent)
        : iWidget(iWidgetType::iWidgetSelectBox, iWidgetKind::Widget, parent)
    {
        _reactOnMouseWheel = false;
    }

    iWidgetSelectBox::~iWidgetSelectBox()
    {
    }

    void iWidgetSelectBox::calcMinSize()
    {
        int32 minWidth = 0;
        int32 minHeight = 0;

        if (isGrowingByContent() &&
            !_entries.empty())
        {
            float32 fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
            int32 maxTextWidth = 0;
            for (auto text : _entries)
            {
                int32 textWidth = static_cast<int32>(iWidgetManager::getInstance().getTheme()->getFont()->measureWidth(text.first, fontSize));
                if (textWidth > maxTextWidth)
                {
                    maxTextWidth = textWidth;
                }
            }

            minHeight = static_cast<int32>(fontSize * 1.5f);
            maxTextWidth += static_cast<int32>(static_cast<float32>(minHeight) + fontSize);
            minWidth = maxTextWidth;
        }

        updateMinSize(minWidth, minHeight);
    }

    bool iWidgetSelectBox::onMouseKeyDown(const iEventMouseKeyDown &event)
    {
        if (!isEnabled() ||
            !isMouseOver())
        {
            return false;
        }

        _buttonState = iWidgetState::Pressed;

        return iWidget::onMouseKeyDown(event);
    }

    void iWidgetSelectBox::onMouseMove(const iEventMouseMove &event)
    {
        if (!isEnabled())
        {
            return;
        }

        iWidget::onMouseMove(event);

        if (!isMouseOver())
        {
            return;
        }

        if (!event.isConsumed())
        {
            _buttonState = iWidgetState::Highlighted;
        }
        else
        {
            _buttonState = iWidgetState::Standby;
        }
    }

    bool iWidgetSelectBox::onMouseKeyUp(const iEventMouseKeyUp &event)
    {
        if (!isEnabled() ||
            !isMouseOver())
        {
            return false;
        }

        if (iWidgetManager::getInstance().inDrag())
        {
            return iWidget::onMouseKeyUp(event);
        }

        if (event.getKey() == iKeyCode::MouseLeft)
        {
            _buttonState = iWidgetState::Standby;
            _open(this);

            _selectBox = std::make_unique<iDialogDropDownMenu>();
            _selectBox->setMinWidth(static_cast<int32>(getActualWidth() / getScale())); // min width is given unscaled
            _selectBox->setX(getActualPosX() + 2);
            _selectBox->setY(getActualPosY() + getActualHeight() + 2);

            std::vector<iaString> entries;
            for (auto entry : _entries)
            {
                entries.push_back(entry.first);
            }

            _selectBox->open(iDialogCloseDelegate(this, &iWidgetSelectBox::onSelectBoxClosed), entries);
        }

        setKeyboardFocus();
        return true;
    }

    void iWidgetSelectBox::onSelectBoxClosed(iDialogPtr dialog)
    {
        iDialogDropDownMenuPtr dialogMenu = static_cast<iDialogDropDownMenuPtr>(dialog);
        auto index = dialogMenu->getSelectionIndex();

        if (index != -1)
        {
            _selectedIndex = index;
        }

        _change(this);
        _selectBox = nullptr;
    }

    void iWidgetSelectBox::setSelection(const std::any &userData)
    {
        uint32 index = 0;
        for(const auto &pair :_entries)   
        {
            if(iAny::compare(userData, pair.second))
            {
                setSelection(index);
                return;
            }

            index++;
        }
    }

    void iWidgetSelectBox::setSelection(uint32 key)
    {
        con_assert(key < _entries.size() || key == -1, "out of range");

        if (key < _entries.size() || key == -1)
        {
            _selectedIndex = key;
        }
    }

    uint32 iWidgetSelectBox::getItemCount() const
    {
        return static_cast<uint32>(_entries.size());
    }

    void iWidgetSelectBox::reset()
    {
        _selectedIndex = -1;
    }

    void iWidgetSelectBox::clear()
    {
        reset();
        _entries.clear();        
    }

    void iWidgetSelectBox::addItem(const iaString &entryText, const std::any &userData)
    {
        _entries.push_back({entryText, userData});
    }

    const std::any iWidgetSelectBox::getSelectedUserData() const
    {
        if (_selectedIndex != -1)
        {
            return _entries[_selectedIndex].second;
        }
        else
        {
            return "";
        }
    }

    uint32 iWidgetSelectBox::getSelectedIndex() const
    {
        return _selectedIndex;
    }

    iaString iWidgetSelectBox::getSelectedValue() const
    {
        if(_selectedIndex >= _entries.size())
        {
            return iaString();
        }

        return _entries[_selectedIndex].first;
    }

    iWidgetState iWidgetSelectBox::getButtonState() const
    {
        return _buttonState;
    }

    void iWidgetSelectBox::setElideText(bool elide)
    {
        _elideText = elide;
    }

    bool iWidgetSelectBox::isElidingText() const
    {
        return _elideText;
    }

    iChangeEvent &iWidgetSelectBox::getOpenEvent()
    {
        return _open;
    }

    void iWidgetSelectBox::draw()
    {
        if (!isVisible())
        {
            return;
        }

        iWidgetManager::getInstance().getTheme()->draw(this);
    }

} // namespace igor
