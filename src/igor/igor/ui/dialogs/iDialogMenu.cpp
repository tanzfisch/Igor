// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/dialogs/iDialogMenu.h>

#include <igor/ui/widgets/iWidgetMenu.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetLabel.h>
#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/ui/widgets/iWidgetSpacer.h>
#include <igor/ui/widgets/iWidgetButton.h>
#include <igor/ui/widgets/iWidgetMenuCheckItem.h>
#include <igor/ui/actions/iActionManager.h>

#include <igor/data/iIntersection.h>

#include <iaux/system/iaConsole.h>

#include <algorithm>
using namespace iaux;

namespace igor
{

    iDialogMenu::iDialogMenu(const iWidgetPtr parent)
        : iDialog(iWidgetType::iDialogMenu, parent)
    {
        init();
    }

    void iDialogMenu::open(iDialogCloseDelegate dialogCloseDelegate, bool modal, bool reset)
    {
        _dropDown = false;
        _anchor = IGOR_INVALID_ID;

        iWidgetPtr parent = iWidgetManager::getInstance().getWidget(_parentMenuDialog);
        if (parent != nullptr)
        {
            _dropDown = static_cast<iDialogMenuPtr>(parent)->_dropDown;
        }

        iDialog::open(dialogCloseDelegate, modal, reset);
        putInFront();
    }

    void iDialogMenu::openBelow(iWidgetPtr anchor, iDialogCloseDelegate dialogCloseDelegate)
    {
        if (anchor == nullptr)
        {
            return;
        }

        for (auto subMenu : getSubMenus())
        {
            if (subMenu->_dialogMenu->isOpen())
            {
                subMenu->_dialogMenu->setReturnState(iDialogReturnState::Cancel);
                subMenu->_dialogMenu->close();
            }
        }

        setReturnState(iDialogReturnState::Cancel);
        open(dialogCloseDelegate);
        _dropDown = true;
        _anchor = anchor->getID();

        prepareDropDown();
    }

    void iDialogMenu::prepareDropDown()
    {
        for (auto subMenu : getSubMenus())
        {
            if (iWidgetManager::getInstance().getWidget(subMenu->_menuParent) == nullptr)
            {
                subMenu->setMenuParent(this);
                subMenu->update();
            }
            subMenu->_dialogMenu->prepareDropDown();
        }
    }

    std::vector<iWidgetMenuPtr> iDialogMenu::getSubMenus() const
    {
        std::vector<iWidgetMenuPtr> subMenus;
        if (_vboxLayout != nullptr)
        {
            for (auto child : _vboxLayout->getChildren())
            {
                if (child->getWidgetType() == iWidgetType::iWidgetMenu)
                {
                    subMenus.push_back(static_cast<iWidgetMenuPtr>(child));
                }
            }
        }
        return subMenus;
    }

    void iDialogMenu::close()
    {
        if (_dropDown)
        {
            for (auto subMenu : getSubMenus())
            {
                iDialogMenuPtr dialog = subMenu->_dialogMenu;
                if (dialog->isOpen())
                {
                    dialog->setReturnState(iDialogReturnState::Cancel);
                    dialog->close();
                }
                dialog->_dropDown = false;
            }
        }

        iDialog::close();
    }

    void iDialogMenu::updateAlignment(int32 clientWidth, int32 clientHeight)
    {
        if (_dropDown)
        {
            auto &manager = iWidgetManager::getInstance();
            const int32 width = getMinWidth();
            const int32 height = getMinHeight();
            const int32 desktopWidth = static_cast<int32>(manager.getDesktopWidth());
            const int32 desktopHeight = static_cast<int32>(manager.getDesktopHeight());
            int32 x = static_cast<int32>(getPos()._x);
            int32 y = static_cast<int32>(getPos()._y);

            iWidgetPtr parent = manager.getWidget(_parentMenuDialog);
            iWidgetPtr owner = manager.getWidget(_ownerMenu);
            iWidgetPtr anchor = manager.getWidget(_anchor);

            if (parent != nullptr && owner != nullptr)
            {
                x = parent->getActualPosX() + parent->getActualWidth();
                y = owner->getActualPosY() - 1;

                if (desktopWidth > 0 &&
                    x + width > desktopWidth &&
                    parent->getActualPosX() - width >= 0)
                {
                    x = parent->getActualPosX() - width;
                }
            }
            else if (anchor != nullptr)
            {
                x = anchor->getActualPosX();
                y = anchor->getActualPosY() + anchor->getActualHeight();

                if (desktopHeight > 0 &&
                    y + height > desktopHeight &&
                    anchor->getActualPosY() - height >= 0)
                {
                    y = anchor->getActualPosY() - height;
                }
            }

            if (desktopWidth > 0)
            {
                x = std::max(0, std::min(x, desktopWidth - width));
            }

            if (desktopHeight > 0)
            {
                y = std::max(0, std::min(y, desktopHeight - height));
            }

            setX(x);
            setY(y);
        }

        iDialog::updateAlignment(clientWidth, clientHeight);
    }

    void iDialogMenu::onMouseMove(const iEventMouseMove &event)
    {
        iDialog::onMouseMove(event);

        if (!_dropDown ||
            !isOpen() ||
            !isMouseOver())
        {
            return;
        }

        for (auto child : _vboxLayout->getChildren())
        {
            if (!iIntersection::intersects(event.getPosition(), child->getActualRect()))
            {
                continue;
            }

            for (auto subMenu : getSubMenus())
            {
                if (subMenu != child &&
                    subMenu->_dialogMenu->isOpen())
                {
                    subMenu->_dialogMenu->setReturnState(iDialogReturnState::Cancel);
                    subMenu->_dialogMenu->close();
                }
            }

            if (child->getWidgetType() == iWidgetType::iWidgetMenu &&
                child->isEnabled())
            {
                iWidgetMenuPtr subMenu = static_cast<iWidgetMenuPtr>(child);
                if (!subMenu->_dialogMenu->isOpen())
                {
                    subMenu->onClick(child);
                }
            }
            break;
        }
    }

    bool iDialogMenu::onKeyDown(const iEventKeyDown &event)
    {
        if (_dropDown &&
            isOpen() &&
            event.getKey() == iKeyCode::ESC)
        {
            closeDropDown(iDialogReturnState::Cancel);
            return true;
        }

        return iDialog::onKeyDown(event);
    }

    void iDialogMenu::init()
    {
        setMinSize(100, 0);
        setAcceptOutOfBoundsClicks();
        getMouseOffClickEvent().add(iMouseOffClickDelegate(this, &iDialogMenu::onMouseOffClick));

        setIgnoreChildEventConsumption(false);
        setGrowingByContent(true);
        setHeaderEnabled(false);
        setResizeable(false);

        _vboxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
        _vboxLayout->setSpacing(0);
    }

    void iDialogMenu::clear()
    {
        for (auto subMenu : getSubMenus())
        {
            if (subMenu->_dialogMenu->isOpen())
            {
                subMenu->_dialogMenu->setReturnState(iDialogReturnState::Cancel);
                subMenu->_dialogMenu->close();
            }
        }

        iWidget::clear();
        _vboxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
        _vboxLayout->setSpacing(0);
        
        _hasEntries = false;
    }       

    bool iDialogMenu::containsDropDownPoint(const iaVector2f &position) const
    {
        if (!isOpen())
        {
            return false;
        }

        if (iIntersection::intersects(position, getActualRect()))
        {
            return true;
        }

        for (auto subMenu : getSubMenus())
        {
            if (subMenu->_dialogMenu->containsDropDownPoint(position))
            {
                return true;
            }
        }
        return false;
    }

    bool iDialogMenu::onMouseKeyUp(const iEventMouseKeyUp &event)
    {
        if (_dropDown &&
            isOpen() &&
            isEnabled() &&
            !iIntersection::intersects(event.getPosition(), getActualRect()))
        {
            iWidgetPtr parent = iWidgetManager::getInstance().getWidget(_parentMenuDialog);
            while (parent != nullptr &&
                   parent->getWidgetType() == iWidgetType::iDialogMenu)
            {
                iDialogMenuPtr parentMenu = static_cast<iDialogMenuPtr>(parent);
                if (!parentMenu->_dropDown ||
                    !parentMenu->isOpen())
                {
                    break;
                }

                if (iIntersection::intersects(event.getPosition(), parentMenu->getActualRect()) ||
                    containsDropDownPoint(event.getPosition()))
                {
                    return true;
                }

                parent = iWidgetManager::getInstance().getWidget(parentMenu->_parentMenuDialog);
            }
        }

        return iDialog::onMouseKeyUp(event);
    }

    void iDialogMenu::onMouseOffClick(const iWidgetPtr source)
    {
        setReturnState(iDialogReturnState::Cancel);
        close();
    }

    void iDialogMenu::onActionClick(const iWidgetPtr source)
    {
        if (_dropDown)
        {
            closeDropDown(iDialogReturnState::Ok);
            return;
        }

        setReturnState(iDialogReturnState::Ok);
        close();
    }

    void iDialogMenu::closeDropDown(iDialogReturnState returnState)
    {
        iDialogMenuPtr root = this;
        while (root->_dropDown)
        {
            iWidgetPtr parent = iWidgetManager::getInstance().getWidget(root->_parentMenuDialog);
            if (parent == nullptr ||
                !static_cast<iDialogMenuPtr>(parent)->_dropDown)
            {
                break;
            }
            root = static_cast<iDialogMenuPtr>(parent);
        }

        root->setReturnState(returnState);
        root->close();
    }

    void iDialogMenu::addSeparator()
    {
        iWidgetSpacerPtr spacer = new iWidgetSpacer(10, 1, true);
        spacer->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        _vboxLayout->addWidget(spacer);
    }

    void iDialogMenu::addMenu(const iWidgetMenuPtr menu)
    {
        menu->_dialogMenu->_parentMenuDialog = getID();
        menu->_dialogMenu->_ownerMenu = menu->getID();

        _vboxLayout->addWidget(menu);
        
        _hasEntries = true;
    }

    bool iDialogMenu::hasEntries() const
    {
        return _hasEntries;
    }

    void iDialogMenu::addAction(const iActionPtr action, const iActionContextPtr context, bool enabled)
    {
        if (!iActionManager::getInstance().isRegistered(action))
        {
            con_err("can't add unregistered actions");
            return;
        }

        if (!action->isCompatible(*context))
        {
            return;
        }

        iWidgetButtonPtr button = new iWidgetButton();
        button->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        button->setMinHeight(25);
        button->setAction(action, context);
        button->setHorizontalTextAlignment(iHorizontalAlignment::Left);
        button->getClickEvent().add(iClickDelegate(this, &iDialogMenu::onActionClick));
        button->setEnabled(enabled);
        button->setBorderStyle(iWidgetButtonBorderStyle::None);

        _vboxLayout->addWidget(button);

        _hasEntries = true;
    }

    void iDialogMenu::addCallback(iClickDelegate delegate, const iaString &title, const iaString &description, const iaString &iconAlias, bool enabled, const iActionContextPtr context)
    {
        addCallbackButton(new iWidgetButton(), delegate, title, description, iconAlias, enabled, context);
    }

    iWidgetButtonPtr iDialogMenu::addCheckableCallback(iClickDelegate delegate, const iaString &title, bool checked, const iaString &description, const iaString &iconAlias, bool enabled, const iActionContextPtr context)
    {
        iWidgetButtonPtr button = new iWidgetMenuCheckItem(checked);
        addCallbackButton(button, delegate, title, description, iconAlias, enabled, context);
        return button;
    }

    void iDialogMenu::addCallbackButton(iWidgetButtonPtr button, iClickDelegate delegate, const iaString &title, const iaString &description, const iaString &iconAlias, bool enabled, const iActionContextPtr context)
    {
        button->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        button->setMinHeight(25);
        button->setText(title);
        button->setTooltip(description);
        button->setIcon(iconAlias);
        button->setHorizontalTextAlignment(iHorizontalAlignment::Left);
        button->getClickEvent().add(iClickDelegate(this, &iDialogMenu::onActionClick));
        button->getClickEvent().add(delegate);
        button->setActionContext(context);
        button->setEnabled(enabled);
        button->setBorderStyle(iWidgetButtonBorderStyle::None);

        _vboxLayout->addWidget(button);

        _hasEntries = true;
    }

    void iDialogMenu::addAction(const iaString &actionName, const iActionContextPtr context, bool enabled)
    {
        addAction(iActionManager::getInstance().getAction(actionName), context, enabled);
    }

} // namespace igor