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

#ifndef IGOR_WIDGET_GROUP_BOX_H
#define IGOR_WIDGET_GROUP_BOX_H

#include <igor/ui/widgets/iWidget.h>

#include <iaux/data/iaString.h>
using namespace iaux;

namespace igor
{

    class iUserControl;

    /*! group box widget with an optional collapsible header
    */
    class IGOR_API iWidgetGroupBox : public iWidget
    {

    public:
        /*! ctor initializes member variables

        \param parent optional parent
        */
        iWidgetGroupBox(const iWidgetPtr parent = nullptr);

        /*! does nothing
         */
        ~iWidgetGroupBox() = default;

        /*! sets text of widget

        \param text new text
        */
        void setText(const iaString &text);

        /*! \returns text of widget
         */
        const iaString &getText() const;

        /*! sets border size

        \param border size of border
        */
        void setBorder(int32 border);

        /*! \returns border size of widget
         */
        int32 getBorder();

        /*! setter for header only mode

        \param headerOnly if true there will only the header be visible
        */
        void setHeaderOnly(bool headerOnly = true);

        /*! \returns if true: header only mode is on
         */
        bool isHeaderOnly() const;

        /*! enables or disables collapsing by clicking the header

        disabling it expands the group box

        \param collapsible true to make the group box collapsible
        */
        void setCollapsible(bool collapsible = true);

        /*! \returns true if the group box can be collapsed
         */
        bool isCollapsible() const;

        /*! collapses or expands a collapsible group box

        triggers the change event if the state changes

        \param collapsed true to hide the content and show only the header
        */
        void setCollapsed(bool collapsed = true);

        /*! \returns true if the group box is collapsed
         */
        bool isCollapsed() const;

        /*! sets a widget displayed on the right side of the header

        the header widget stays visible while the group box is collapsed.
        the group box takes ownership of the widget and deletes a previously set header widget

        \param widget the header widget or nullptr to remove it
        */
        void setHeaderWidget(iWidgetPtr widget);

        /*! \returns the widget displayed in the header or nullptr
         */
        iWidgetPtr getHeaderWidget() const;

        /*! \returns the height of the collapsible header including its spacing
         */
        int32 getHeaderHeight() const;

        /*! adds content to the group box

        \param widget the child widget
        */
        void addWidget(iWidgetPtr widget) override;

        /*! removes a child widget

        \param widget the child widget
        */
        void removeWidget(iWidgetPtr widget) override;

        /*! deletes all child widgets
         */
        void clear() override;

    private:
        /*! child hidden by collapsing the group box
         */
        struct HiddenChild
        {
            /*! the child widget
             */
            iWidgetPtr _widget = nullptr;

            /*! true if the group box changed the visibility of the child
             */
            bool _hidden = false;

            /*! true if the child was enabled before collapsing
             */
            bool _enabled = true;
        };

        /*! if true clicking the header collapses or expands the content
         */
        bool _collapsible = false;

        /*! if true the content is hidden
         */
        bool _collapsed = false;

        /*! true while the left mouse button is pressed on the header
         */
        bool _headerPressed = false;

        /*! height of the collapsible header
         */
        int32 _headerHeight = 0;

        /*! widget displayed on the right side of the header
         */
        iWidgetPtr _headerWidget = nullptr;

        /*! content children affected by collapsing
         */
        std::vector<HiddenChild> _hiddenChildren;

        /*! if true only the header of the group box will be drawn
         */
        bool _headerOnly = false;

        /*! border size
         */
        int32 _border = 5;

        /*! group box text
         */
        iaString _text;

        /*! draws the widget
         */
        void draw() override;

        /*! updates size based on it's content
         */
        void calcMinSize() override;

        /*! calculates childrens offsets relative to their parent

        \param[out] offsets vector to be filled with childrens offsets
        */
        void calcChildOffsets(std::vector<iaRectanglef> &offsets) override;

        /*! calculates the size of a widget and its descendants

        \param widget the widget to measure
        */
        void calcContentSize(iWidgetPtr widget);

        /*! releases keyboard focus held by a widget or its descendants

        \param widget the widget to release
        */
        void releaseFocus(iWidgetPtr widget);

        /*! hides and disables a content child while collapsed

        \param child the content child
        */
        void hideContent(iWidgetPtr child);

        /*! \returns true if the position is on the header

        \param position position to test
        */
        bool isOnHeader(const iaVector2f &position) const;

        /*! handles mouse key down events

        \param event the mouse event
        \returns true if the event was consumed
        */
        bool onMouseKeyDown(const iEventMouseKeyDown &event) override;

        /*! handles mouse key up events

        \param event the mouse event
        \returns true if the event was consumed
        */
        bool onMouseKeyUp(const iEventMouseKeyUp &event) override;
    };

    /*! widget group box pointer definition
     */
    typedef iWidgetGroupBox *iWidgetGroupBoxPtr;
} // namespace igor

#endif // IGOR_WIDGET_GROUP_BOX_H