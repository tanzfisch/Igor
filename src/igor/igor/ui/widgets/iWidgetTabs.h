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

#ifndef IGOR_WIDGET_TABS_H
#define IGOR_WIDGET_TABS_H

#include <igor/ui/widgets/iWidget.h>
#include <igor/ui/widgets/iWidgetButton.h>

#include <iaux/data/iaString.h>
using namespace iaux;

namespace igor
{

    /*! tabs widget

    shows a row of tab buttons and one page at a time below them.
    the pages are children of the tabs widget, the tab buttons are managed by the tabs widget
    */
    class IGOR_API iWidgetTabs : public iWidget
    {

    public:
        /*! ctor initializes member variables

        \param parent optional parent
        */
        iWidgetTabs(const iWidgetPtr parent = nullptr);

        /*! does nothing
         */
        ~iWidgetTabs() = default;

        /*! adds a page with a tab button

        the first added page becomes the current page.
        the change event is triggered when the current page changes

        \param title title of the tab button
        \param page the page widget
        \returns index of the added page
        */
        int32 addPage(const iaString &title, iWidgetPtr page);

        /*! sets the current page by index

        ignored if the index is out of range

        \param index index of the page to show
        */
        void setCurrentIndex(int32 index);

        /*! \returns index of the current page or -1 if there are no pages
         */
        int32 getCurrentIndex() const;

        /*! \returns number of pages
         */
        int32 getPageCount() const;

        /*! \returns the page at the given index or nullptr if out of range

        \param index index of the page
        */
        iWidgetPtr getPage(int32 index) const;

        /*! \returns the current page or nullptr if there are no pages
         */
        iWidgetPtr getCurrentPage() const;

        /*! \returns title of the page at the given index or an empty string if out of range

        \param index index of the page
        */
        const iaString &getPageTitle(int32 index) const;

        /*! \returns the tab button of the page at the given index or nullptr if out of range

        \param index index of the page
        */
        iWidgetButtonPtr getTabButton(int32 index) const;

        /*! \returns height of the tab button row
         */
        int32 getTabBarHeight() const;

    private:
        /*! a page and its tab button
         */
        struct Page
        {
            /*! title of the tab button
             */
            iaString _title;

            /*! the page widget
             */
            iWidgetPtr _page = nullptr;

            /*! the tab button
             */
            iWidgetButtonPtr _button = nullptr;
        };

        /*! the pages
         */
        std::vector<Page> _pages;

        /*! index of the current page
         */
        int32 _currentIndex = -1;

        /*! border around the pages in pixels
         */
        int32 _border = 4;

        /*! handles a click on a tab button

        \param source the tab button that was clicked
        */
        void onTabButtonClick(iWidgetPtr source);

        /*! shows only the current page
         */
        void updatePageVisibility();

        /*! draws the widget
         */
        void draw() override;

        /*! updates size based on it's content
         */
        void calcMinSize() override;

        /*! recalculates the content size of a hidden page and its descendants

        the page is measured as if it was shown, without changing its visibility or state

        \param page the hidden page
        */
        void calcHiddenPageMinSize(iWidgetPtr page);

        /*! recalculates the content size of a widget and its descendants

        \param widget the root of the subtree
        */
        static void calcContentMinSize(iWidgetPtr widget);

        /*! calculates childrens offsets relative to their parent

        \param[out] offsets vector to be filled with childrens offsets
        */
        void calcChildOffsets(std::vector<iaRectanglef> &offsets) override;
    };

    /*! widget tabs pointer definition
     */
    typedef iWidgetTabs *iWidgetTabsPtr;

} // namespace igor

#endif // IGOR_WIDGET_TABS_H
