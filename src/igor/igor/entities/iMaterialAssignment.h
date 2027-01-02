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

#ifndef IGOR_MATERIAL_ASSIGNMENT_H
#define IGOR_MATERIAL_ASSIGNMENT_H

#include <igor/entities/iEntity.h>
#include <igor/resources/material/iMaterial.h>

namespace igor
{
    /*! assigns materials to entity components

    supports mesh renderers, particle systems and voxel terrains
     */
    class iMaterialAssignment
    {
    public:
        /*! checks whether an entity has a component that accepts a material

        \param entity the entity to check
        \returns true if a material can be assigned to the entity
         */
        static bool canAssign(iEntityPtr entity);

        /*! assigns a material to every component of the entity that accepts one

        \param entity the entity to change
        \param material the material to assign
        \returns true if the material was assigned
         */
        static bool assign(iEntityPtr entity, iMaterialPtr material);

        /*! loads a material resource and assigns it to an entity

        \param entity the entity to change
        \param materialID the resource id of the material
        \returns true if the resource is a material and was assigned
         */
        static bool assign(iEntityPtr entity, const iResourceID &materialID);
    };
} // namespace igor

#endif // IGOR_MATERIAL_ASSIGNMENT_H
