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

#ifndef MICA_MATERIAL_DROP_H
#define MICA_MATERIAL_DROP_H

#include "../outliner/WriteProtection.h"

/*! editor checks and handling for dropping materials onto entities
 */
class MaterialDrop
{
public:
    /*! checks whether dragging a resource over an entity can assign a material

    \param entity the target entity
    \param resourceID the dragged resource
    \returns true if the entity accepts the material
     */
    static bool canDrop(iEntityPtr entity, const iResourceID &resourceID)
    {
        if (!iProject::isInstantiated() || !iProject::getInstance().isLoaded() ||
            !iMaterialAssignment::canAssign(entity) || !resourceID.isValid())
        {
            return false;
        }

        if (iResourceManager::getInstance().getType(resourceID) != IGOR_RESOURCE_MATERIAL)
        {
            return false;
        }

        return !WriteProtection::getInstance().isWriteProtected(entity);
    }

    /*! assigns a dropped material to an entity

    the project detects the change through its serialized scene content

    \param entity the target entity
    \param resourceID the dropped resource
    \returns true if the material was assigned
     */
    static bool drop(iEntityPtr entity, const iResourceID &resourceID)
    {
        return canDrop(entity, resourceID) && iMaterialAssignment::assign(entity, resourceID);
    }
};

#endif // MICA_MATERIAL_DROP_H
