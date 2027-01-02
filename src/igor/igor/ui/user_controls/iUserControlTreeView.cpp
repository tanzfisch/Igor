// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/user_controls/iUserControlTreeView.h>

#include <igor/resources/iResourceManager.h>
#include <igor/system/iKeyboard.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/iDrag.h>
#include <igor/system/iMouse.h>
#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/ui/widgets/iWidgetSpacer.h>

#include <algorithm>

namespace igor
{
    static const int32 DEFAULT_ROW_HEIGHT = 22;
    static const int32 DEFAULT_VIEWPORT_HEIGHT = 400;
    static const int32 OVERSCAN_ROWS = 4;
    static const int32 INDENT_WIDTH = 16;
    static const size_t AUTO_EXPAND_MAX_CHILDREN = 32;

    namespace
    {
        /*! spacer whose height is given in pixels, independent of the ui scale
         */
        class TreeViewPixelSpacer : public iWidgetSpacer
        {
        public:
            /*! sets the height of the spacer

            \param height height in pixels
            */
            void setPixelHeight(int32 height)
            {
                _pixelHeight = height;
            }

        protected:
            /*! updates size to the given height in pixels
             */
            void calcMinSize() override
            {
                updateMinSize(0, _pixelHeight);
            }

        private:
            /*! height in pixels
             */
            int32 _pixelHeight = 0;
        };

        /*! item button that starts dragging its tree item
         */
        class TreeViewItemButton : public iWidgetButton
        {
        public:
            /*! called when the item is pressed with the left mouse button
             */
            std::function<void(const iWidgetPtr)> _pressedHandler;

            /*! called when the pressed item is dragged
             */
            std::function<void(const iWidgetPtr)> _dragHandler;

        private:
            /*! true while the left mouse button is held after pressing this item
             */
            bool _pressed = false;

            /*! true if the current press started a drag
             */
            bool _dragged = false;

            /*! records the press

            \param event mouse key down event
            \returns true if the event was consumed
            */
            bool onMouseKeyDown(const iEventMouseKeyDown &event) override
            {
                const bool result = iWidgetButton::onMouseKeyDown(event);
                if (result && _dragHandler && event.getKey() == iKeyCode::MouseLeft)
                {
                    _pressed = true;
                    _dragged = false;
                    _pressedHandler(this);
                }
                return result;
            }

            /*! starts a drag when the pressed mouse moves, even if it leaves the row at once

            \param event mouse move event
            */
            void onMouseMove(const iEventMouseMove &event) override
            {
                if (_pressed)
                {
                    if (!isEnabled() || !_dragHandler || !iMouse::getInstance().getLeftButton())
                    {
                        _pressed = false;
                    }
                    else if (_lastMousePressPos.distance(event.getPosition()) > 3.0)
                    {
                        _pressed = false;
                        if (!iWidgetManager::getInstance().inDrag())
                        {
                            _dragged = true;
                            _dragHandler(this);
                        }
                    }
                }

                iWidgetButton::onMouseMove(event);
            }

            /*! suppresses the click when a drag ends

            \param event mouse key up event
            \returns true if the event was consumed
            */
            bool onMouseKeyUp(const iEventMouseKeyUp &event) override
            {
                if (event.getKey() == iKeyCode::MouseLeft)
                {
                    _pressed = false;
                    if (_dragged)
                    {
                        _dragged = false;
                        return isEnabled() && isMouseOver();
                    }
                }
                return iWidgetButton::onMouseKeyUp(event);
            }
        };
    }

    iUserControlTreeView::iUserControlTreeView(const iWidgetPtr parent)
        : iUserControl(iWidgetType::iUserControlTreeView, parent)
    {
        setMinSize(30, 30);

        initUI();
    }

    iUserControlTreeView::~iUserControlTreeView()
    {
    }

    void iUserControlTreeView::initUI()
    {
        _expandIcon = iResourceManager::getInstance().loadResource<iTexture>("igor_icon_right_small");
        _collapseIcon = iResourceManager::getInstance().loadResource<iTexture>("igor_icon_down_small");

        _scroll = new iWidgetScroll(this);
        _scroll->getClickEvent().add(iClickDelegate(this, &iUserControlTreeView::onClick));
        _scroll->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
        _scroll->getChangeEvent().add(iChangeDelegate(this, &iUserControlTreeView::onScrollChanged));

        _vboxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
        _vboxLayout->setSpacing(0);
        _scroll->addWidget(_vboxLayout);
        _vboxLayout->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));

        _topSpacer = new TreeViewPixelSpacer();
        _rowsLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
        _rowsLayout->setSpacing(0);
        _bottomSpacer = new TreeViewPixelSpacer();

        _vboxLayout->addWidget(_topSpacer);
        _vboxLayout->addWidget(_rowsLayout);
        _vboxLayout->addWidget(_bottomSpacer);
        _topSpacer->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
        _rowsLayout->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
        _bottomSpacer->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
    }

    iClickTreeViewEvent &iUserControlTreeView::getClickEvent()
    {
        return _clickEvent;
    }

    bool iUserControlTreeView::matchesFilter(const iItem *item) const
    {
        if (_filters.empty())
        {
            return true;
        }

        for (const auto &pair : _filters)
        {
            if (item->hasValue(pair.first))
            {
                std::vector<iaString> matches;
                const auto &value = item->getValue<iaString>(pair.first);
                for (const auto &filterValue : pair.second)
                {
                    iaString::searchRegex(value, filterValue, matches);
                    if (!matches.empty())
                    {
                        return true;
                    }
                }
            }
        }

        return false;
    }

    bool iUserControlTreeView::hasMatchingChildren(const iItem *item) const
    {
        const auto children = item->getItems();
        if (children.empty())
        {
            return false;
        }

        if (_filters.empty())
        {
            return true;
        }

        for (const auto child : children)
        {
            if (matchesFilter(child) || hasMatchingChildren(child))
            {
                return true;
            }
        }

        return false;
    }

    bool iUserControlTreeView::resolveExpanded(const iaString &pathKey, int32 indentation, size_t childCount) const
    {
        const auto iter = _expandedItems.find(pathKey);
        if (iter != _expandedItems.end())
        {
            return iter->second;
        }

        return indentation == 0 && childCount <= AUTO_EXPAND_MAX_CHILDREN;
    }

    void iUserControlTreeView::appendFlatRows(iItem *item, const iItemPath &parentPath, int32 indentation)
    {
        iItemPath path = parentPath;
        path += item->getID();

        if (matchesFilter(item))
        {
            FlatRow row;
            row._item = item;
            row._path = path;
            row._pathKey = path.toString();
            row._displayName = item->hasValue(IGOR_ITEM_DATA_NAME)
                                   ? item->getValue<iaString>(IGOR_ITEM_DATA_NAME)
                                   : item->getID();
            if (item->hasValue(IGOR_ITEM_DATA_ICON))
            {
                row._icon = item->getValue<iaString>(IGOR_ITEM_DATA_ICON);
            }
            if (item->hasValue(IGOR_ITEM_DATA_ENABLED))
            {
                row._enabled = item->getValue<bool>(IGOR_ITEM_DATA_ENABLED);
            }
            row._indentation = indentation;
            row._hasChildren = hasMatchingChildren(item);
            row._expanded = row._hasChildren && resolveExpanded(row._pathKey, indentation, item->getItems().size());

            _flatRows.push_back(row);

            if (!row._expanded)
            {
                return;
            }

            ++indentation;
        }

        for (const auto subItem : item->getItems())
        {
            appendFlatRows(subItem, path, indentation);
        }
    }

    void iUserControlTreeView::rebuildFlatRows()
    {
        _flatRows.clear();

        if (_itemData == nullptr)
        {
            return;
        }

        for (const auto item : _itemData->getItems())
        {
            appendFlatRows(item, iItemPath(), 0);
        }
    }

    int32 iUserControlTreeView::getRowHeight() const
    {
        const auto theme = iWidgetManager::getInstance().getTheme();
        if (theme != nullptr)
        {
            const float32 fontSize = theme->getFontSize();
            if (fontSize > 0.0f)
            {
                return static_cast<int32>(fontSize * 1.5f);
            }
        }

        return static_cast<int32>(DEFAULT_ROW_HEIGHT * getScale());
    }

    iTexturePtr iUserControlTreeView::getIconTexture(const iaString &iconAlias)
    {
        if (iconAlias.isEmpty())
        {
            return nullptr;
        }

        const auto iter = _iconCache.find(iconAlias);
        if (iter != _iconCache.end())
        {
            return iter->second;
        }

        iTexturePtr texture = iResourceManager::getInstance().loadResource<iTexture>(iconAlias);
        _iconCache[iconAlias] = texture;
        return texture;
    }

    void iUserControlTreeView::addTrailingColumn(const std::function<iTreeViewColumnCell(iItemPtr, const iItemPath &)> &provider,
                                                 const std::function<void(const iItemPath &)> &clicked)
    {
        TrailingColumn column;
        column._provider = provider;
        column._clicked = clicked;
        _columns.push_back(column);

        _rowsLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        for (auto &rowWidget : _rowPool)
        {
            createColumnButtons(rowWidget);
        }

        refreshColumns();
        updateColumnLayout();
    }

    void iUserControlTreeView::createColumnButtons(RowWidget &rowWidget)
    {
        if (_columns.empty())
        {
            return;
        }

        if (rowWidget._columnButtons.empty())
        {
            auto spacer = new iWidgetSpacer(0, 0);
            spacer->setHorizontalAlignment(iHorizontalAlignment::Stretch);
            spacer->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
            rowWidget._layout->addWidget(spacer);
        }

        rowWidget._layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        rowWidget._layout->setStretchIndex(3);

        while (rowWidget._columnButtons.size() < _columns.size())
        {
            auto button = new iWidgetButton();
            button->setBackground(iaColor4f::transparent);
            button->setBorderStyle(iWidgetButtonBorderStyle::None);
            button->setSelectable(false);
            button->setHorizontalAlignment(iHorizontalAlignment::Right);
            button->setVerticalAlignment(iVerticalAlignment::Center);
            button->setMinSize(20, 0);
            button->getClickEvent().add(iClickDelegate(this, &iUserControlTreeView::onColumnClick));
            rowWidget._layout->addWidget(button);
            button->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));
            rowWidget._columnButtons.push_back(button);
        }
    }

    void iUserControlTreeView::bindColumns(RowWidget &rowWidget)
    {
        if (_columns.empty() || rowWidget._rowIndex >= _flatRows.size())
        {
            return;
        }

        const FlatRow &row = _flatRows[rowWidget._rowIndex];
        for (size_t i = 0; i < _columns.size(); ++i)
        {
            iTreeViewColumnCell cell;
            if (_columns[i]._provider)
            {
                cell = _columns[i]._provider(row._item, row._path);
            }

            auto button = rowWidget._columnButtons[i];
            button->setIcon(getIconTexture(cell._icon));
            button->setText(cell._text);
            if (button->getTooltip() != cell._tooltip)
            {
                button->setTooltip(cell._tooltip);
            }
            button->setVisible(cell._visible);
            button->setEnabled(cell._enabled);
        }
    }

    void iUserControlTreeView::refreshColumns()
    {
        for (size_t i = 0; i < _activeRowCount; ++i)
        {
            bindColumns(_rowPool[i]);
        }
    }

    iWidgetButtonPtr iUserControlTreeView::getColumnButton(size_t rowIndex, size_t column) const
    {
        for (size_t i = 0; i < _activeRowCount; ++i)
        {
            const RowWidget &rowWidget = _rowPool[i];
            if (rowWidget._rowIndex == rowIndex && column < rowWidget._columnButtons.size())
            {
                return rowWidget._columnButtons[column];
            }
        }

        return nullptr;
    }

    void iUserControlTreeView::onColumnClick(const iWidgetPtr source)
    {
        if (source == nullptr || !source->isEnabled() || !source->isVisible())
        {
            return;
        }

        for (size_t i = 0; i < _activeRowCount; ++i)
        {
            const auto &buttons = _rowPool[i]._columnButtons;
            for (size_t column = 0; column < buttons.size(); ++column)
            {
                if (buttons[column] == source)
                {
                    const size_t rowIndex = _rowPool[i]._rowIndex;
                    if (rowIndex < _flatRows.size() && _columns[column]._clicked)
                    {
                        const iItemPath path = _flatRows[rowIndex]._path;
                        const auto clicked = _columns[column]._clicked;
                        clicked(path);
                        refreshColumns();
                    }
                    return;
                }
            }
        }
    }

    void iUserControlTreeView::updateColumnLayout()
    {
        if (_columns.empty() || _scroll == nullptr)
        {
            return;
        }

        const int32 viewportHeight = _scroll->getActualHeight();
        const int32 contentHeight = static_cast<int32>(_flatRows.size()) * getRowHeight();
        int32 width = _scroll->getActualWidth() - 4;
        if (contentHeight > viewportHeight - 4)
        {
            width -= _scroll->getScollbarWidth();
        }

        const float32 scale = getScale();
        if (scale > 0.0f)
        {
            _vboxLayout->setMinWidth(width > 0 ? static_cast<int32>(width / scale) : 0);
        }
    }
    void iUserControlTreeView::createRowWidget()
    {
        RowWidget rowWidget;
        rowWidget._layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal);
        rowWidget._layout->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));

        rowWidget._indentSpacer = new iWidgetSpacer(0, 0);
        rowWidget._indentSpacer->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));

        rowWidget._toggleButton = new iWidgetButton();
        rowWidget._toggleButton->setBackground(iaColor4f::transparent);
        rowWidget._toggleButton->setSelectable(false);
        rowWidget._toggleButton->setMinSize(0, 0);
        rowWidget._toggleButton->getClickEvent().add(iClickDelegate(this, &iUserControlTreeView::onToggleClick));
        rowWidget._toggleButton->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));

        TreeViewItemButton *itemButton = new TreeViewItemButton();
        rowWidget._button = itemButton;
        if (_dragProvider)
        {
            itemButton->_pressedHandler = [this](const iWidgetPtr source)
            {
                onItemPressed(source);
            };
            itemButton->_dragHandler = [this](const iWidgetPtr source)
            {
                onItemDrag(source);
            };
        }
        rowWidget._button->setHorizontalAlignment(iHorizontalAlignment::Left);
        rowWidget._button->setBackground(iaColor4f::transparent);
        rowWidget._button->setSelectable(true);
        rowWidget._button->getClickEvent().add(iClickDelegate(this, &iUserControlTreeView::onClick));
        rowWidget._button->getDoubleClickEvent().add(iDoubleClickDelegate(this, &iUserControlTreeView::onDoubleClick));
        rowWidget._button->getContextMenuEvent().add(iContextMenuDelegate(this, &iUserControlTreeView::onContextMenu));

        rowWidget._layout->addWidget(rowWidget._indentSpacer);
        rowWidget._layout->addWidget(rowWidget._toggleButton);
        rowWidget._layout->addWidget(rowWidget._button);

        createColumnButtons(rowWidget);
        _rowsLayout->addWidget(rowWidget._layout);
        _rowPool.push_back(rowWidget);
    }

    void iUserControlTreeView::bindRowWidget(RowWidget &rowWidget, size_t rowIndex)
    {
        const FlatRow &row = _flatRows[rowIndex];
        rowWidget._rowIndex = rowIndex;

        rowWidget._layout->setVisible(true);

        rowWidget._indentSpacer->setMinSize(INDENT_WIDTH * row._indentation, 0);

        // keep the icon on hidden toggles as well so leaf items stay aligned with their siblings
        rowWidget._toggleButton->setVisible(row._hasChildren);
        rowWidget._toggleButton->setEnabled(row._hasChildren);
        rowWidget._toggleButton->setIcon(row._hasChildren && row._expanded ? _collapseIcon : _expandIcon);

        rowWidget._button->setText(row._displayName);
        rowWidget._button->setUserData(row._path);
        rowWidget._button->setSelect(isPathSelected(row._path));
        rowWidget._button->setEnabled(row._enabled);

        if (!row._icon.isEmpty())
        {
            rowWidget._button->setIcon(getIconTexture(row._icon));
            rowWidget._button->setHorizontalTextAlignment(iHorizontalAlignment::Right);
        }
        else
        {
            rowWidget._button->setIcon(iTexturePtr());
            rowWidget._button->setHorizontalTextAlignment(iHorizontalAlignment::Center);
        }
        bindColumns(rowWidget);
    }

    void iUserControlTreeView::updateVisibleRows(bool force)
    {
        if (_updatingVisibleRows)
        {
            return;
        }
        _updatingVisibleRows = true;

        const int32 rowHeight = getRowHeight();
        const int32 viewportHeight = _scroll->getActualHeight() > 0 ? _scroll->getActualHeight() : DEFAULT_VIEWPORT_HEIGHT;
        const size_t totalRows = _flatRows.size();
        const int32 totalHeight = static_cast<int32>(totalRows) * rowHeight;

        if (totalHeight <= viewportHeight && _scroll->getVerticalScroll() > 0.0f)
        {
            _scroll->setVerticalScroll(0.0f);
        }

        int32 scrollY = 0;
        if (totalHeight > viewportHeight)
        {
            const int32 maxScrollY = std::max(0, totalHeight - viewportHeight + 4);
            scrollY = static_cast<int32>(_scroll->getVerticalScroll() * static_cast<float32>(maxScrollY));
        }

        const int32 firstVisibleSigned = std::max(0, scrollY / rowHeight - OVERSCAN_ROWS);
        const int32 visibleWindow = (viewportHeight + rowHeight - 1) / rowHeight + 1 + 2 * OVERSCAN_ROWS;
        const size_t firstVisible = std::min(totalRows, static_cast<size_t>(firstVisibleSigned));
        const size_t lastVisible = std::min(totalRows, firstVisible + static_cast<size_t>(visibleWindow));
        const size_t activeCount = lastVisible - firstVisible;

        if (!force &&
            firstVisible == _firstVisibleRow &&
            activeCount == _activeRowCount &&
            viewportHeight == _lastViewportHeight &&
            rowHeight == _lastRowHeight &&
            totalRows == _lastTotalRows)
        {
            _updatingVisibleRows = false;
            return;
        }

        _firstVisibleRow = firstVisible;
        _activeRowCount = activeCount;
        _lastViewportHeight = viewportHeight;
        _lastRowHeight = rowHeight;
        _lastTotalRows = totalRows;

        while (_rowPool.size() < activeCount)
        {
            createRowWidget();
        }

        for (size_t i = 0; i < activeCount; ++i)
        {
            bindRowWidget(_rowPool[i], firstVisible + i);
        }

        for (size_t i = activeCount; i < _rowPool.size(); ++i)
        {
            _rowPool[i]._layout->setVisible(false);
            _rowPool[i]._layout->setMinHeight(0);
            _rowPool[i]._button->setSelect(false);
            _rowPool[i]._button->setUserData(iAny());
        }

        const int32 topHeight = static_cast<int32>(firstVisible) * rowHeight;
        const int32 bottomHeight = static_cast<int32>(totalRows - lastVisible) * rowHeight;
        static_cast<TreeViewPixelSpacer *>(_topSpacer)->setPixelHeight(topHeight);
        static_cast<TreeViewPixelSpacer *>(_bottomSpacer)->setPixelHeight(bottomHeight);

        _updatingVisibleRows = false;
    }

    void iUserControlTreeView::syncRowSelection()
    {
        for (size_t i = 0; i < _activeRowCount; ++i)
        {
            const iItemPath &path = _flatRows[_rowPool[i]._rowIndex]._path;
            _rowPool[i]._button->setSelect(isPathSelected(path));
        }
    }

    bool iUserControlTreeView::isPathSelected(const iItemPath &path) const
    {
        return std::find(_selectedItemPaths.begin(), _selectedItemPaths.end(), path) != _selectedItemPaths.end();
    }

    void iUserControlTreeView::onClick(const iWidgetPtr source)
    {
        const bool lshift = iKeyboard::getInstance().keyPressed(iKeyCode::LShift);
        const bool lctrl = iKeyboard::getInstance().keyPressed(iKeyCode::LControl);
        const bool isItemButton = source != nullptr &&
                                  source->getWidgetType() == iWidgetType::iWidgetButton &&
                                  source->getUserData().hasValue() &&
                                  source->getUserData().getType() == iAnyType::iItemPath;
        const bool multiSelect = isMultiSelectionEnabled();
        const bool previousSelection = !_selectedItemPaths.empty();

        if (previousSelection && multiSelect && lshift && isItemButton) // shift overrides ctrl
        {
            const iItemPath targetPath = source->getUserData().getValue<iItemPath>();
            size_t anchorIndex = _flatRows.size();
            size_t targetIndex = _flatRows.size();

            for (size_t i = 0; i < _flatRows.size(); ++i)
            {
                if (anchorIndex == _flatRows.size() && isPathSelected(_flatRows[i]._path))
                {
                    anchorIndex = i;
                }
                if (_flatRows[i]._path == targetPath)
                {
                    targetIndex = i;
                }
            }

            _selectedItemPaths.clear();
            if (targetIndex < _flatRows.size())
            {
                if (anchorIndex >= _flatRows.size())
                {
                    anchorIndex = targetIndex;
                }

                const size_t from = std::min(anchorIndex, targetIndex);
                const size_t to = std::max(anchorIndex, targetIndex);
                for (size_t i = from; i <= to; ++i)
                {
                    _selectedItemPaths.push_back(_flatRows[i]._path);
                }
            }
        }
        else if (multiSelect && lctrl && isItemButton)
        {
            const iItemPath itemPath = source->getUserData().getValue<iItemPath>();
            const auto iterItemPath = std::find(_selectedItemPaths.begin(), _selectedItemPaths.end(), itemPath);
            if (iterItemPath != _selectedItemPaths.end())
            {
                _selectedItemPaths.erase(iterItemPath);
            }
            else
            {
                _selectedItemPaths.push_back(itemPath);
            }
        }
        else
        {
            _selectedItemPaths.clear();
            if (isItemButton)
            {
                _selectedItemPaths.push_back(source->getUserData().getValue<iItemPath>());
            }
        }

        syncRowSelection();
        _selectionChanged(this);
    }

    iItemPtr iUserControlTreeView::getItemAt(const iaVector2f &position) const
    {
        if (_scroll == nullptr || !isVisible())
        {
            return nullptr;
        }

        const int32 scrollX = _scroll->getActualPosX();
        const int32 scrollY = _scroll->getActualPosY();
        if (position._x < scrollX || position._x >= scrollX + _scroll->getActualWidth() ||
            position._y < scrollY || position._y >= scrollY + _scroll->getActualHeight())
        {
            return nullptr;
        }

        for (size_t i = 0; i < _activeRowCount && i < _rowPool.size(); ++i)
        {
            const RowWidget &row = _rowPool[i];
            if (row._layout == nullptr || !row._layout->isVisible() || row._rowIndex >= _flatRows.size())
            {
                continue;
            }

            const int32 y = row._layout->getActualPosY();
            if (position._y >= y && position._y < y + row._layout->getActualHeight())
            {
                return _flatRows[row._rowIndex]._item;
            }
        }
        return nullptr;
    }

    void iUserControlTreeView::setDragProvider(const std::function<bool(iItemPtr, iMimeData &)> &provider)
    {
        _dragProvider = provider;

        for (auto &rowWidget : _rowPool)
        {
            auto *button = static_cast<TreeViewItemButton *>(rowWidget._button);
            if (_dragProvider)
            {
                button->_pressedHandler = [this](const iWidgetPtr source)
                {
                    onItemPressed(source);
                };
                button->_dragHandler = [this](const iWidgetPtr source)
                {
                    onItemDrag(source);
                };
            }
            else
            {
                button->_pressedHandler = nullptr;
                button->_dragHandler = nullptr;
            }
        }
    }

    void iUserControlTreeView::onItemPressed(const iWidgetPtr source)
    {
        if (source != nullptr &&
            source->getUserData().hasValue() &&
            source->getUserData().getType() == iAnyType::iItemPath)
        {
            _dragPressedPath = source->getUserData().getValue<iItemPath>();
        }
        else
        {
            _dragPressedPath = iItemPath();
        }
    }

    void iUserControlTreeView::onItemDrag(const iWidgetPtr source)
    {
        if (!_dragProvider ||
            _itemData == nullptr ||
            source == nullptr)
        {
            return;
        }

        iItemPtr item = _itemData->getItem(_dragPressedPath);
        if (item == nullptr ||
            item == _itemData->getItem(iItemPath()))
        {
            return;
        }

        iMimeData mimeData;
        if (!_dragProvider(item, mimeData))
        {
            return;
        }

        iDrag drag(source);
        drag.setMimeData(mimeData);
        iTexturePtr icon = static_cast<iWidgetButtonPtr>(source)->getIcon();
        if (icon == nullptr)
        {
            icon = getIconTexture("igor_icon_group");
        }
        drag.setTexture(icon);
        drag.execute();
    }

    void iUserControlTreeView::onDoubleClick(const iWidgetPtr source)
    {
        if (source == nullptr ||
            !source->getUserData().hasValue() ||
            source->getUserData().getType() != iAnyType::iItemPath)
        {
            return;
        }

        const iItemPath path = source->getUserData().getValue<iItemPath>();
        toggleExpanded(path);
    }

    void iUserControlTreeView::onToggleClick(const iWidgetPtr source)
    {
        for (size_t i = 0; i < _activeRowCount; ++i)
        {
            if (_rowPool[i]._toggleButton == source)
            {
                const size_t rowIndex = _rowPool[i]._rowIndex;
                if (rowIndex < _flatRows.size() && _flatRows[rowIndex]._hasChildren)
                {
                    toggleExpanded(_flatRows[rowIndex]._path);
                }
                return;
            }
        }
    }

    void iUserControlTreeView::onContextMenu(const iWidgetPtr source)
    {
        iWidgetPtr target = source;
        for (iWidgetPtr widget = source; widget != nullptr && widget != _rowsLayout; widget = widget->getParent())
        {
            bool found = false;
            for (size_t i = 0; i < _activeRowCount; ++i)
            {
                if (_rowPool[i]._layout == widget)
                {
                    target = _rowPool[i]._button;
                    found = true;
                    break;
                }
            }
            if (found || widget == this)
            {
                break;
            }
        }

        _contextMenuTreeViewEvent(target);
        onClick(target);
    }

    void iUserControlTreeView::onScrollChanged(const iWidgetPtr source)
    {
        updateVisibleRows(false);
    }

    void iUserControlTreeView::onUpdate()
    {
        updateColumnLayout();

        if (_scroll != nullptr && (_scroll->getActualHeight() != _lastViewportHeight || getRowHeight() != _lastRowHeight))
        {
            updateVisibleRows(false);
        }
    }

    void iUserControlTreeView::clear()
    {
        _itemData = nullptr;
        _flatRows.clear();
        updateVisibleRows(true);
    }

    void iUserControlTreeView::setItems(iItemData *itemData)
    {
        con_assert(itemData != nullptr, "zero pointer");
        _itemData = itemData;
        _scroll->setUserData(iaString(""));

        rebuildFlatRows();
        updateVisibleRows(true);
    }

    void iUserControlTreeView::setSelectedItemPaths(const std::vector<iItemPath> &itemPaths)
    {
        _selectedItemPaths = itemPaths;
        syncRowSelection();
        _selectionChanged(this);
    }

    const std::vector<iItemPath> &iUserControlTreeView::getSelectedItemPaths() const
    {
        return _selectedItemPaths;
    }

    iContextMenuTreeViewEvent &iUserControlTreeView::getContextMenuTreeViewEvent()
    {
        return _contextMenuTreeViewEvent;
    }

    void iUserControlTreeView::clearFilter()
    {
        _filters.clear();
    }

    void iUserControlTreeView::setFilter(const iaString &key, const iaString &value)
    {
        if (_filters.end() == _filters.find(key))
        {
            _filters[key] = std::vector<iaString>();
        }

        auto &values = _filters[key];
        auto iterValue = std::find(values.begin(), values.end(), value);

        if (iterValue == values.end())
        {
            values.push_back(value);
        }
    }

    void iUserControlTreeView::setExpanded(const iItemPath &itemPath, bool expanded)
    {
        const iaString key = itemPath.toString();
        const auto iter = _expandedItems.find(key);
        if (iter != _expandedItems.end() && iter->second == expanded)
        {
            return;
        }

        _expandedItems[key] = expanded;
        if (_itemData != nullptr)
        {
            rebuildFlatRows();
            updateVisibleRows(true);
        }
    }

    bool iUserControlTreeView::isExpanded(const iItemPath &itemPath) const
    {
        const iaString key = itemPath.toString();
        const auto iter = _expandedItems.find(key);
        if (iter != _expandedItems.end())
        {
            return iter->second;
        }

        for (const auto &row : _flatRows)
        {
            if (row._pathKey == key)
            {
                return row._expanded;
            }
        }

        return false;
    }

    void iUserControlTreeView::toggleExpanded(const iItemPath &itemPath)
    {
        setExpanded(itemPath, !isExpanded(itemPath));
    }

    void iUserControlTreeView::setExpandedRecursive(iItem *item, const iItemPath &parentPath, bool expanded)
    {
        iItemPath path = parentPath;
        path += item->getID();

        if (!item->getItems().empty())
        {
            _expandedItems[path.toString()] = expanded;
            for (const auto subItem : item->getItems())
            {
                setExpandedRecursive(subItem, path, expanded);
            }
        }
    }

    void iUserControlTreeView::expandAll()
    {
        if (_itemData == nullptr)
        {
            return;
        }

        for (const auto item : _itemData->getItems())
        {
            setExpandedRecursive(item, iItemPath(), true);
        }

        rebuildFlatRows();
        updateVisibleRows(true);
    }

    void iUserControlTreeView::collapseAll()
    {
        if (_itemData == nullptr)
        {
            return;
        }

        for (const auto item : _itemData->getItems())
        {
            setExpandedRecursive(item, iItemPath(), false);
        }

        rebuildFlatRows();
        updateVisibleRows(true);
    }

    void iUserControlTreeView::clearExpandedState()
    {
        _expandedItems.clear();
        if (_itemData != nullptr)
        {
            rebuildFlatRows();
            updateVisibleRows(true);
        }
    }

    void iUserControlTreeView::setVerticalScroll(float32 value)
    {
        if (_scroll != nullptr)
        {
            _scroll->setVerticalScroll(value);
        }
    }

    float32 iUserControlTreeView::getVerticalScroll() const
    {
        return _scroll != nullptr ? _scroll->getVerticalScroll() : 0.0f;
    }

    size_t iUserControlTreeView::getVisibleRowCount() const
    {
        return _flatRows.size();
    }

    size_t iUserControlTreeView::getFirstVisibleRowIndex() const
    {
        return _firstVisibleRow;
    }

    size_t iUserControlTreeView::getRowWidgetPoolSize() const
    {
        return _rowPool.size();
    }

    size_t iUserControlTreeView::getActiveRowWidgetCount() const
    {
        return _activeRowCount;
    }

} // namespace igor
