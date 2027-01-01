// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetTabs.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

#include <utility>

namespace igor
{
    iWidgetTabs::iWidgetTabs(const iWidgetPtr parent)
        : iWidget(iWidgetType::iWidgetTabs, iWidgetKind::Widget, parent)
    {
        setHorizontalAlignment(iHorizontalAlignment::Stretch);
        setVerticalAlignment(iVerticalAlignment::Stretch);
    }

    int32 iWidgetTabs::addPage(const iaString &title, iWidgetPtr page)
    {
        con_assert(page != nullptr, "zero pointer");

        if (page == nullptr)
        {
            return -1;
        }

        Page entry;
        entry._title = title;
        entry._page = page;
        entry._button = new iWidgetButton(this);
        entry._button->setText(title);
        entry._button->setCheckable(true);
        entry._button->getClickEvent().add(iClickDelegate(this, &iWidgetTabs::onTabButtonClick));

        if (page->getParent() != this)
        {
            addWidget(page);
        }

        _pages.push_back(entry);

        if (_currentIndex == -1)
        {
            _currentIndex = 0;
        }

        updatePageVisibility();

        return static_cast<int32>(_pages.size()) - 1;
    }

    void iWidgetTabs::setCurrentIndex(int32 index)
    {
        if (index < 0 ||
            index >= static_cast<int32>(_pages.size()) ||
            index == _currentIndex)
        {
            return;
        }

        _currentIndex = index;
        updatePageVisibility();

        _change(this);
    }

    int32 iWidgetTabs::getCurrentIndex() const
    {
        return _currentIndex;
    }

    int32 iWidgetTabs::getPageCount() const
    {
        return static_cast<int32>(_pages.size());
    }

    iWidgetPtr iWidgetTabs::getPage(int32 index) const
    {
        if (index < 0 ||
            index >= static_cast<int32>(_pages.size()))
        {
            return nullptr;
        }

        return _pages[index]._page;
    }

    iWidgetPtr iWidgetTabs::getCurrentPage() const
    {
        return getPage(_currentIndex);
    }

    const iaString &iWidgetTabs::getPageTitle(int32 index) const
    {
        static const iaString empty;

        if (index < 0 ||
            index >= static_cast<int32>(_pages.size()))
        {
            return empty;
        }

        return _pages[index]._title;
    }

    iWidgetButtonPtr iWidgetTabs::getTabButton(int32 index) const
    {
        if (index < 0 ||
            index >= static_cast<int32>(_pages.size()))
        {
            return nullptr;
        }

        return _pages[index]._button;
    }

    int32 iWidgetTabs::getTabBarHeight() const
    {
        int32 height = 0;
        for (const auto &page : _pages)
        {
            height = std::max(height, page._button->getMinHeight());
        }

        return height;
    }

    void iWidgetTabs::onTabButtonClick(iWidgetPtr source)
    {
        for (int32 i = 0; i < static_cast<int32>(_pages.size()); ++i)
        {
            if (_pages[i]._button == source)
            {
                setCurrentIndex(i);
                break;
            }
        }
        updatePageVisibility();
    }

    void iWidgetTabs::updatePageVisibility()
    {
        for (int32 i = 0; i < static_cast<int32>(_pages.size()); ++i)
        {
            _pages[i]._page->setVisible(i == _currentIndex);
            _pages[i]._page->setEnabled(i == _currentIndex);
            _pages[i]._button->setChecked(i == _currentIndex);
        }
    }

    void iWidgetTabs::calcContentMinSize(iWidgetPtr widget)
    {
        for (const auto child : widget->_children)
        {
            calcContentMinSize(child);
        }

        widget->calcMinSize();
    }

    void iWidgetTabs::calcHiddenPageMinSize(iWidgetPtr page)
    {
        std::vector<iWidgetPtr> hiddenAncestors;
        for (iWidgetPtr widget = page; widget != nullptr; widget = widget->_parent)
        {
            if (!widget->_visible)
            {
                hiddenAncestors.push_back(widget);
                widget->_visible = true;
            }
        }

        calcContentMinSize(page);

        for (const auto widget : hiddenAncestors)
        {
            widget->_visible = false;
        }
    }

    void iWidgetTabs::calcMinSize()
    {
        int32 tabsWidth = 0;
        int32 pageWidth = 0;
        int32 pageHeight = 0;
        const int32 border = static_cast<int32>(_border * getScale());

        for (const auto &page : _pages)
        {
            if (!page._page->isVisible())
            {
                calcHiddenPageMinSize(page._page);
            }

            tabsWidth += page._button->getMinWidth();
            pageWidth = std::max(pageWidth, page._page->getMinWidth());
            pageHeight = std::max(pageHeight, page._page->getMinHeight());
        }

        setClientArea(border, border, getTabBarHeight() + border, border);
        updateMinSize(std::max(tabsWidth, pageWidth + border * 2), getTabBarHeight() + pageHeight + border * 2);
    }

    void iWidgetTabs::calcChildOffsets(std::vector<iaRectanglef> &offsets)
    {
        offsets.clear();

        const int32 border = static_cast<int32>(_border * getScale());
        const int32 tabBarHeight = getTabBarHeight();
        const iaRectanglef clientRect = getActualClientRect();
        int32 tabX = 0;

        for (const auto child : getChildren())
        {
            bool isButton = false;
            for (const auto &page : _pages)
            {
                if (page._button == child)
                {
                    isButton = true;
                    break;
                }
            }

            if (isButton)
            {
                offsets.push_back(iaRectanglef(tabX, 0, child->getMinWidth(), tabBarHeight));
                tabX += child->getMinWidth();
            }
            else
            {
                offsets.push_back(iaRectanglef(border, tabBarHeight + border, clientRect._width, clientRect._height));
            }
        }
    }

    void iWidgetTabs::draw()
    {
        if (!isVisible())
        {
            return;
        }

        iWidgetManager::getInstance().getTheme()->draw(this);

        for (const auto child : getChildren())
        {
            bool inactivePage = false;
            for (const auto &page : _pages)
            {
                if (page._page == child &&
                    child != getCurrentPage())
                {
                    inactivePage = true;
                    break;
                }
            }

            if (!inactivePage)
            {
                child->draw();
            }
        }
    }

} // namespace igor
