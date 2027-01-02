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

#ifndef IGOR_WIDGETMENUCHECKITEM_H
#define IGOR_WIDGETMENUCHECKITEM_H

#include <igor/ui/widgets/iWidgetButton.h>

namespace igor
{
    /*! checkable menu item

    displays a check box in front of its text and toggles its checked state when clicked
    */
    class IGOR_API iWidgetMenuCheckItem : public iWidgetButton
    {
    public:
        /*! ctor initializes member variables

        \param checked initial checked state
        \param parent the optional parent
        */
        iWidgetMenuCheckItem(bool checked = false, const iWidgetPtr parent = nullptr);

        /*! does nothing
         */
        virtual ~iWidgetMenuCheckItem() = default;

        /*! \returns true since this item displays a check box
         */
        bool hasCheckBox() const override;

    private:
        /*! toggles the checked state

        \param source the event source
        */
        void onToggle(const iWidgetPtr source);
    };

    /*! checkable menu item pointer definition
    */
    typedef iWidgetMenuCheckItem *iWidgetMenuCheckItemPtr;

} // namespace igor

#endif // IGOR_WIDGETMENUCHECKITEM_H
