//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef IGOR_USERCONTROL_TREEVIEW_H
#define IGOR_USERCONTROL_TREEVIEW_H

#include <igor/ui/user_controls/iUserControl.h>

#include <igor/data/iItemData.h>
#include <igor/data/iMimeData.h>
#include <igor/resources/texture/iTexture.h>
#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/widgets/iWidgetButton.h>
#include <igor/ui/widgets/iWidgetScroll.h>
#include <igor/ui/widgets/iWidgetSpacer.h>

#include <unordered_map>
#include <functional>
#include <vector>

namespace igor
{

    /*! widget click event
     */
    IGOR_EVENT_DEFINITION(iClickTreeView, const iWidgetPtr);

    /*! context menu event
     */
    IGOR_EVENT_DEFINITION(iContextMenuTreeView, const iWidgetPtr);

    /*! content of a trailing column cell
     */
    struct iTreeViewColumnCell
    {
        /*! icon alias, empty for no icon
         */
        iaString _icon;

        /*! text of the cell
         */
        iaString _text;

        /*! tooltip of the cell
         */
        iaString _tooltip;

        /*! true if the cell is visible
         */
        bool _visible = true;

        /*! true if the cell can be clicked
         */
        bool _enabled = true;
    };

    /*! virtualized collapsible tree view widget
     */
    class IGOR_API iUserControlTreeView : public iUserControl
    {

    public:
        /*! ctor initializes member variables

        \param parent the optional parent
        */
        iUserControlTreeView(const iWidgetPtr parent = nullptr);

        /*! clean up
         */
        virtual ~iUserControlTreeView();

        /*! sets tree items

        caller keeps ownership

        \param itemData item data container
        */
        void setItems(iItemData *itemData);

        /*! \returns selected item paths
         */
        const std::vector<iItemPath> &getSelectedItemPaths() const;

        /*! sets selection from item paths

        \param itemPaths the item paths to select
         */
        void setSelectedItemPaths(const std::vector<iItemPath> &itemPaths);

        /*! \returns the click event
         */
        iClickTreeViewEvent &getClickEvent();

        /*! enables dragging of item rows

        only the item itself can be dragged, not the expansion toggles or trailing columns.
        Dragging does not change the selection.
        \param provider called when dragging starts; fills the mime data and returns true if the item can be dragged.
        An empty provider disables dragging.
        */
        void setDragProvider(const std::function<bool(iItemPtr, iMimeData &)> &provider);

        /*! \returns context menu event
         */
        iContextMenuTreeViewEvent &getContextMenuTreeViewEvent();

        /*! \returns the visible item at the given window position or nullptr if there is none

        \param position position in window coordinates
         */
        iItemPtr getItemAt(const iaVector2f &position) const;

        /*! adds an optional column at the end of every row

        clicking the column does not change the selection

        \param provider returns the cell content for an item
        \param clicked called with the item path when the cell is clicked
        */
        void addTrailingColumn(const std::function<iTreeViewColumnCell(iItemPtr, const iItemPath &)> &provider,
                               const std::function<void(const iItemPath &)> &clicked);

        /*! updates the trailing column cells of the current rows
         */
        void refreshColumns();

        /*! \returns the column button of a materialized row, or nullptr if there is none

        \param rowIndex index of the row among the rows that are not collapsed
        \param column index of the trailing column
        */
        iWidgetButtonPtr getColumnButton(size_t rowIndex, size_t column) const;

        /*! clears filter
         */
        void clearFilter();

        /*! filter for given key and value (iaString type only)

        the filter is applied during setItems

        \param key the key to filter for
        \param value the value to filter for
        */
        void setFilter(const iaString &key, const iaString &value);

        /*! sets whether the item at given path is expanded

        \param itemPath the path of the item
        \param expanded true to expand, false to collapse
        */
        void setExpanded(const iItemPath &itemPath, bool expanded);

        /*! \returns true if the item at given path is currently expanded

        \param itemPath the path of the item
        */
        bool isExpanded(const iItemPath &itemPath) const;

        /*! toggles expanded state for the item at given path

        \param itemPath the path of the item
        */
        void toggleExpanded(const iItemPath &itemPath);

        /*! expands all items in the current tree
         */
        void expandAll();

        /*! collapses all items in the current tree
         */
        void collapseAll();

        /*! clears remembered expand/collapse state
         */
        void clearExpandedState();

        /*! sets vertical scroll position (0.0 to 1.0)

        \param value normalized vertical scroll position
        */
        void setVerticalScroll(float32 value);

        /*! \returns normalized vertical scroll position (0.0 to 1.0)
         */
        float32 getVerticalScroll() const;

        /*! \returns total number of visible (uncollapsed) rows in the flattened tree
         */
        size_t getVisibleRowCount() const;

        /*! \returns index of the first row currently materialized in the viewport
         */
        size_t getFirstVisibleRowIndex() const;

        /*! \returns total number of allocated row widgets in the recycling pool
         */
        size_t getRowWidgetPoolSize() const;

        /*! \returns number of currently active (visible) row widgets
         */
        size_t getActiveRowWidgetCount() const;

        /*! \returns height of a single row in pixels
         */
        int32 getRowHeight() const;

        /*! clears the displayed items without discarding remembered expand state
         */
        void clear() override;

    protected:
        /*! flattened visible row entry
         */
        struct FlatRow
        {
            /*! pointer to underlying item
             */
            iItemPtr _item = nullptr;

            /*! item path
             */
            iItemPath _path;

            /*! string key of item path for fast map lookup
             */
            iaString _pathKey;

            /*! display label
             */
            iaString _displayName;

            /*! optional icon alias
             */
            iaString _icon;

            /*! enabled state
             */
            bool _enabled = true;

            /*! indentation depth
             */
            int32 _indentation = 0;

            /*! true if this item has at least one visible child
             */
            bool _hasChildren = false;

            /*! true if this item is currently expanded
             */
            bool _expanded = false;
        };

        /*! a trailing column and its callbacks
         */
        struct TrailingColumn
        {
            /*! provides the content of a cell */
            std::function<iTreeViewColumnCell(iItemPtr, const iItemPath &)> _provider;

            /*! called when a cell is clicked */
            std::function<void(const iItemPath &)> _clicked;
        };

        /*! recycled widget group for one materialized row
         */
        struct RowWidget
        {
            /*! horizontal container for the row
             */
            iWidgetBoxLayoutPtr _layout = nullptr;

            /*! indentation spacer
             */
            iWidgetSpacerPtr _indentSpacer = nullptr;

            /*! expand/collapse toggle button
             */
            iWidgetButtonPtr _toggleButton = nullptr;

            /*! item label/icon button
             */
            iWidgetButtonPtr _button = nullptr;

            /*! buttons of the trailing columns
             */
            std::vector<iWidgetButtonPtr> _columnButtons;

            /*! index into _flatRows currently bound to this widget
             */
            size_t _rowIndex = 0;
        };

        /*! outer vertical layout inside scroll widget
         */
        iWidgetBoxLayoutPtr _vboxLayout = nullptr;

        /*! top virtual spacer above materialized rows
         */
        iWidgetSpacerPtr _topSpacer = nullptr;

        /*! container holding recycled row widgets
         */
        iWidgetBoxLayoutPtr _rowsLayout = nullptr;

        /*! bottom virtual spacer below materialized rows
         */
        iWidgetSpacerPtr _bottomSpacer = nullptr;

        /*! scroll widget
         */
        iWidgetScrollPtr _scroll = nullptr;

        /*! click event
         */
        iClickTreeViewEvent _clickEvent;

        /*! context menu event
         */
        iContextMenuTreeViewEvent _contextMenuTreeViewEvent;

        /*! non-owning pointer to current item data
         */
        iItemData *_itemData = nullptr;

        /*! selected item paths
         */
        std::vector<iItemPath> _selectedItemPaths;

        /*! flattened list of currently visible (uncollapsed) rows
         */
        std::vector<FlatRow> _flatRows;

        /*! pool of recycled row widgets
         */
        std::vector<RowWidget> _rowPool;

        /*! remembered expand/collapse state keyed by item path string
         */
        std::unordered_map<iaString, bool> _expandedItems;

        /*! only display what matches the filter
         */
        std::unordered_map<iaString, std::vector<iaString>> _filters;

        /*! cached icon textures by alias
         */
        std::unordered_map<iaString, iTexturePtr> _iconCache;

        /*! cached icon for collapsed node toggle
         */
        iTexturePtr _expandIcon;

        /*! cached icon for expanded node toggle
         */
        iTexturePtr _collapseIcon;

        /*! provides the mime data for dragging an item
         */
        std::function<bool(iItemPtr, iMimeData &)> _dragProvider;

        /*! item pressed at the beginning of a possible drag
         */
        iItemPath _dragPressedPath;

        /*! trailing columns, none by default
         */
        std::vector<TrailingColumn> _columns;

        /*! index of first row currently bound to _rowPool
         */
        size_t _firstVisibleRow = 0;

        /*! number of currently active widgets in _rowPool
         */
        size_t _activeRowCount = 0;

        /*! last viewport height used to compute visible window
         */
        int32 _lastViewportHeight = 0;

        /*! last row height used to compute visible window
         */
        int32 _lastRowHeight = 0;

        /*! last total row count used to compute visible window
         */
        size_t _lastTotalRows = 0;

        /*! re-entrancy guard for updateVisibleRows
         */
        bool _updatingVisibleRows = false;

        /*! handle click events from our buttons

        \param source the widget that was clicked
        */
        void onClick(const iWidgetPtr source);

        /*! remembers the item under a pressed item button

        \param source the pressed item button
        */
        void onItemPressed(const iWidgetPtr source);

        /*! starts dragging the pressed item

        \param source the item button
        */
        void onItemDrag(const iWidgetPtr source);

        /*! handle double click events from our buttons to toggle expand/collapse

        \param source the widget that was double clicked
        */
        void onDoubleClick(const iWidgetPtr source);

        /*! handles a click on a trailing column cell

        \param source the clicked column button
        */
        void onColumnClick(const iWidgetPtr source);

        /*! handle click events from expand/collapse toggle buttons

        \param source the toggle button that was clicked
        */
        void onToggleClick(const iWidgetPtr source);

        /*! called when context menu is to be opened

        \param source the widget that was clicked
        */
        void onContextMenu(const iWidgetPtr source);

        /*! called when the scroll position changes

        \param source the scroll widget
        */
        void onScrollChanged(const iWidgetPtr source);

        /*! updates visible rows if viewport size changed
         */
        void onUpdate() override;

        /*! initializes ui
         */
        void initUI();

        /*! rebuilds flattened visible rows from _itemData
         */
        void rebuildFlatRows();

        /*! recursively appends visible rows to _flatRows

        \param item the current item
        \param parentPath path of the parent item
        \param indentation current indentation depth
        */
        void appendFlatRows(iItem *item, const iItemPath &parentPath, int32 indentation);

        /*! \returns true if the given item matches active filters

        \param item the item to test
        */
        bool matchesFilter(const iItem *item) const;

        /*! \returns true if the given item has at least one child matching active filters

        \param item the item to test
        */
        bool hasMatchingChildren(const iItem *item) const;

        /*! resolves whether a node should be expanded based on saved state or defaults

        \param pathKey string key of item path
        \param indentation depth of item
        \param childCount number of direct children
        \returns true if expanded
        */
        bool resolveExpanded(const iaString &pathKey, int32 indentation, size_t childCount) const;

        /*! updates recycled row widgets and virtual spacers for the current scroll window

        \param force if true, rebinds even if the row range has not changed
        */
        void updateVisibleRows(bool force);

        /*! creates one new row widget group and appends it to _rowPool
         */
        void createRowWidget();

        /*! creates the trailing column buttons of a row

        \param rowWidget the row widget
        */
        void createColumnButtons(RowWidget &rowWidget);

        /*! binds the trailing column cells of a row

        \param rowWidget the row widget
        */
        void bindColumns(RowWidget &rowWidget);

        /*! adjusts the width of rows with trailing columns to the visible area
         */
        void updateColumnLayout();

        /*! binds a pooled row widget to a flattened row entry

        \param rowWidget the widget group to bind
        \param rowIndex index in _flatRows
        */
        void bindRowWidget(RowWidget &rowWidget, size_t rowIndex);

        /*! updates selection highlight on all currently active row buttons
         */
        void syncRowSelection();

        /*! \returns true if the given path is currently selected

        \param path the item path to check
        */
        bool isPathSelected(const iItemPath &path) const;

        /*! \returns cached texture for given icon alias

        \param iconAlias the resource alias
        */
        iTexturePtr getIconTexture(const iaString &iconAlias);

        /*! recursively sets expand state for all items in a subtree

        \param item the current item
        \param parentPath path of parent item
        \param expanded target expand state
        */
        void setExpandedRecursive(iItem *item, const iItemPath &parentPath, bool expanded);
    };

    /*! widget tree view pointer definition
     */
    typedef iUserControlTreeView *iUserControlTreeViewPtr;

} // namespace igor

#endif // IGOR_USERCONTROL_TREEVIEW_H
