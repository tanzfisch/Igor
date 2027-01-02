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

#ifndef IGOR_DIALOGMENU_H
#define IGOR_DIALOGMENU_H

#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/actions/iAction.h>
#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/widgets/iWidgetButton.h>

namespace igor
{

    class iWidgetMenu;
    typedef iWidgetMenu *iWidgetMenuPtr;

    /*! menu dialog

    technically a dialog it is used as menu, sub menu or context menu
	*/
    class IGOR_API iDialogMenu : public iDialog
    {

        friend class iWidgetMenu;

    public:
        /*! init members

		\param parent the parent of this widget
		*/
        iDialogMenu(const iWidgetPtr parent = nullptr);

        /*! de initializes gui
		*/
        virtual ~iDialogMenu() = default;

        /*! adds action to menu

        only adds actions that are registered to the action manager
        actions are not owned by the menu

        \param action the action to be added
        \param context the action cintext
        \param enabled if true widget will be enabled
        */
        void addAction(const iActionPtr action, const iActionContextPtr context = nullptr, bool enabled = true);

        /*! same as add actions just by action name

        requires that the action we are searching for was already registered to the action manager

        \param actionName name of the action to be added
        \param context the action cintext
        \param enabled if true widget will be enabled
        */
        void addAction(const iaString &actionName, const iActionContextPtr context = nullptr, bool enabled = true);

        /*! \returns true if dialog has actions, callbacks or sub menus on it
        */
        bool hasEntries() const;

        /*! add callback entry to menu

        \param delegate the delegate that will be called on click
        \param title the title or brief description
        \param description the full description (used as tooltip)
        \param iconAlias an alias or id for texture resource
        \param enabled if true widget will be enabled
        \param context action context
        */
        void addCallback(iClickDelegate delegate, const iaString &title, const iaString &description = "", const iaString &iconAlias = "", bool enabled = true, const iActionContextPtr context = nullptr);

        /*! add checkable callback entry to menu

        the entry displays a check box and toggles its checked state before calling the delegate.
        use setChecked on the returned button to change the state without calling the delegate

        \param delegate the delegate that will be called on click
        \param title the title or brief description
        \param checked initial checked state
        \param description the full description (used as tooltip)
        \param iconAlias an alias or id for texture resource
        \param enabled if true widget will be enabled
        \param context action context
        \returns the menu entry owned by this menu
        */
        iWidgetButtonPtr addCheckableCallback(iClickDelegate delegate, const iaString &title, bool checked = false, const iaString &description = "", const iaString &iconAlias = "", bool enabled = true, const iActionContextPtr context = nullptr);

        /*! adds a menu to the menu

        \param menu the menu to add
        */
        void addMenu(const iWidgetMenuPtr menu);

        /*! adds a spacer
        */
        void addSeparator();

        /*! shows the dialog on screen

        \param dialogCloseDelegate the delegate to call after the dialog was closed
        \param modal if true open this dialog as modal
        \param reset if true reset dialog and all it's children
        */
        virtual void open(iDialogCloseDelegate dialogCloseDelegate = iDialogCloseDelegate(), bool modal = false, bool reset = true) override;

        /*! opens this menu as a drop down directly below a widget

        the menu opens above the widget if there is not enough space below it.
        the menu and its sub menus stay within the desktop and sub menus open on hover

        \param anchor the widget to anchor the menu to
        \param dialogCloseDelegate the delegate to call after the dialog was closed
        */
        void openBelow(iWidgetPtr anchor, iDialogCloseDelegate dialogCloseDelegate = iDialogCloseDelegate());

        /*! closes the dialog and, for a drop down, all of its sub menus
        */
        void close() override;

        /*! clears the widget back to default
        */
        void clear() override;

    private:
        /*! configures a button and adds it as a callback entry

        \param button the button to add
        \param delegate the delegate that will be called on click
        \param title the title or brief description
        \param description the full description (used as tooltip)
        \param iconAlias an alias or id for texture resource
        \param enabled if true widget will be enabled
        \param context action context
        */
        void addCallbackButton(iWidgetButtonPtr button, iClickDelegate delegate, const iaString &title, const iaString &description, const iaString &iconAlias, bool enabled, const iActionContextPtr context);

        /*! main layout
        */
        iWidgetBoxLayoutPtr _vboxLayout = nullptr;

        /*! true if dialog has actions, callbacks or sub menus in it
        */
        bool _hasEntries = false;

        /*! true if this menu is part of a drop down anchored to a widget
        */
        bool _dropDown = false;

        /*! widget the drop down is anchored to
        */
        iWidgetID _anchor = IGOR_INVALID_ID;

        /*! menu dialog that contains this menu as a sub menu
        */
        iWidgetID _parentMenuDialog = IGOR_INVALID_ID;

        /*! menu widget that owns this dialog
        */
        iWidgetID _ownerMenu = IGOR_INVALID_ID;

        /*! closes the whole drop down this menu belongs to

        \param returnState the return state of the root menu
        */
        void closeDropDown(iDialogReturnState returnState);

        /*! shows the sub menu indicator on all entries of a drop down
        */
        void prepareDropDown();

        /*! \returns the sub menu dialogs of this menu
        */
        std::vector<iWidgetMenuPtr> getSubMenus() const;

        /*! places the dialog and keeps drop downs within the desktop
        */
        void updateAlignment(int32 clientWidth, int32 clientHeight) override;

        /*! opens sub menus of a drop down when hovering their entries
        */
        void onMouseMove(const iEventMouseMove &event) override;

        /*! keeps a drop down sub menu open when clicking its parent menu
        */
        bool onMouseKeyUp(const iEventMouseKeyUp &event) override;

        /*! \returns true if this menu or one of its open sub menus contains the position
        */
        bool containsDropDownPoint(const iaVector2f &position) const;

        /*! closes a drop down when escape is pressed
        */
        bool onKeyDown(const iEventKeyDown &event) override;

        /*! handle mouse off click event

		\param source the source of that event
		*/
        void onMouseOffClick(const iWidgetPtr source);

        /*! called when action was clicked
        */
        void onActionClick(const iWidgetPtr source);

        /*! initializes the gui
		*/
        void init();
    };

    /*! dialog menu pointer definition
    */
    typedef iDialogMenu *iDialogMenuPtr;

} // namespace igor

#endif // IGOR_DIALOGMENU_H