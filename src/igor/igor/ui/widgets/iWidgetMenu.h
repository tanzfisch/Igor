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

#ifndef IGOR_WIDGET_MENU_H
#define IGOR_WIDGET_MENU_H

#include <igor/ui/actions/iAction.h>
#include <igor/ui/dialogs/iDialogMenu.h>

#include <igor/ui/widgets/iWidgetButton.h>

namespace igor
{

    /*! widget menu pointer definition
    */
    class iWidgetMenu;
    typedef iWidgetMenu *iWidgetMenuPtr;

    /*! pre menu open event definition
     */
    IGOR_EVENT_DEFINITION(iPreMenuOpen, iWidgetMenuPtr);    

    /*! menu widget
    */
    class IGOR_API iWidgetMenu : public iWidget
    {

        friend class iWidgetMenuBar;
        friend class iDialogMenu;

    public:
        /*! initializes gui elements

        \param title set the title of this menu
        \param parent parent widget
        */
        iWidgetMenu(const iaString &title = "", const iWidgetPtr parent = nullptr);

        /*! deletes the menu dialog and its entries
        */
        virtual ~iWidgetMenu();

        /*! \returns the dialog that shows the entries of this menu
        */
        iDialogMenuPtr getDialogMenu() const;

        /*! sets the menu title

        \param title the menu title
        */
        void setTitle(const iaString &title);

        /*! \returns the menu's title
        */
        const iaString &getTitle() const;

        /*! adds action to menu

        only adds actions that are registered to the action manager
        actions are not owned by the menu

        \param action the action to be added
        */
        void addAction(const iActionPtr action, const iActionContextPtr context = nullptr);

        /*! same as add actions just by action name

        requires that the action we are searching for was already registered to the action manager

        \param actionName name of the action to be added
        */
        void addAction(const iaString &actionName, const iActionContextPtr context = nullptr);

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

        /*! add separator to menu
        */
        void addSeparator();

        /*! \returns pre menu open event
        */
        iPreMenuOpenEvent& getPreMenuOpenEvent();

        /*! clears the widget back to default
        */
        void clear() override;        

    private:
        /*! menu button
        */
        iWidgetButtonPtr _button;

        /*! menu body
        */
        iDialogMenuPtr _dialogMenu = nullptr;

        /*! ID of parent in menu hierarchy
        */
        iWidgetID _menuParent = IGOR_INVALID_ID;

        /*! pre menu open event
        */
        iPreMenuOpenEvent _preMenuOpenEvent;

        /*! defines the menu parent

        \param menuParent the menu parent
        */
        void setMenuParent(iWidgetPtr menuParent);

        /*! called when submenu closed

        \param returnState the return state of the closed sub menu
        */
        void onSubMenuClosed(iDialogReturnState returnState);

        /*! called when the parent of this widget changed
        */
        void onParentChanged() override;

        /*! called after sub menu was closed
        */
        void onDialogClose(iDialogPtr dialog);

        /*! initialize GUI elements
        */
        void init();

        /*! updates the widget
        */
        void update();

        /*! handles when menu was clicked on
        */
        void onClick(const iWidgetPtr source);
    };

    /*! menu widget pointer definition
	*/
    typedef iWidgetMenu *iMenuPtr;
} // namespace igor

#endif // IGOR_WIDGET_MENU_H