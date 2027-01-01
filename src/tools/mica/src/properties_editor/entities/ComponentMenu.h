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


#ifndef COMPONENT_MENU_H
#define COMPONENT_MENU_H

#include <igor/entities/iEntitySystemModule.h>
#include <igor/ui/dialogs/iDialogMenu.h>
#include <igor/ui/widgets/iWidgetMenu.h>

#include <algorithm>
#include <map>
#include <vector>

/*! builds a categorized menu of the registered entity component types
 */
class ComponentMenu
{
public:
    /*! \returns category used for components that declare no category
     */
    static const iaux::iaString &getDefaultCategory()
    {
        static const iaux::iaString category("Other");
        return category;
    }

    /*! replaces the entries of a menu with one sub menu per category

    \param menu the menu to fill
    \param delegate called when a component is selected, the source widget stores the component type name as user data
     */
    static void populate(igor::iDialogMenu &menu, const igor::iClickDelegate &delegate)
    {
        menu.clear();

        const auto &componentTypes = igor::iEntitySystemModule::getInstance().getRegisteredComponentTypes();
        std::map<iaux::iaString, std::vector<const igor::iEntityComponentTypeInfo *>> categories;

        for (const auto &componentType : componentTypes)
        {
            const auto &info = componentType.second;
            const iaux::iaString &category = info._category.isEmpty() ? getDefaultCategory() : info._category;
            categories[category].push_back(&info);
        }

        std::vector<iaux::iaString> order;
        for (const auto &category : categories)
        {
            if (category.first != getDefaultCategory())
            {
                order.push_back(category.first);
            }
        }

        if (categories.count(getDefaultCategory()) != 0)
        {
            order.push_back(getDefaultCategory());
        }

        for (const auto &category : order)
        {
            auto &components = categories[category];
            std::sort(components.begin(), components.end(), [](const igor::iEntityComponentTypeInfo *a, const igor::iEntityComponentTypeInfo *b)
                      { return a->_displayName < b->_displayName; });

            igor::iWidgetMenuPtr subMenu = new igor::iWidgetMenu(category);
            menu.addMenu(subMenu);

            for (const auto *component : components)
            {
                subMenu->addCallback(delegate, component->_displayName, iaux::iaString("Adds the ") + component->_displayName + " component to this entity.");
                subMenu->getDialogMenu()->getChildren().front()->getChildren().back()->setUserData(igor::iAny(component->_typeName));
            }
        }
    }

    /*! adds the component chosen in a categorized menu to an entity

    \param entity the entity to add the component to
    \param source the selected menu entry
    \returns true if the component was added
     */
    static bool addComponent(igor::iEntityPtr entity, igor::iWidgetPtr source)
    {
        if (entity == nullptr ||
            source == nullptr ||
            !source->getUserData().hasValue() ||
            source->getUserData().getType() != igor::iAnyType::iaString)
        {
            return false;
        }

        const iaux::iaString typeName = source->getUserData().getValue<iaux::iaString>();

        for (const auto &componentType : igor::iEntitySystemModule::getInstance().getRegisteredComponentTypes())
        {
            if (componentType.second._typeName == typeName)
            {
                igor::iEntityComponentPtr component = componentType.second._factory();
                entity->addComponent(componentType.first, component);
                return true;
            }
        }

        return false;
    }
};

#endif // COMPONENT_MENU_H
