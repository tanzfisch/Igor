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

#ifndef IGOR_LOD_TRIGGER_COMPONENT_H
#define IGOR_LOD_TRIGGER_COMPONENT_H

#include <igor/entities/iEntity.h>

namespace igor
{
    /*! marks an entity as a distance trigger for LOD switches
     */
    class IGOR_API iLODTriggerComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iLODTriggerComponent() = default;

        /*! creates instance of this component type
         */
        static iEntityComponentPtr createInstance();

        /*! \returns type name of component
         */
        static const iaString &getTypeName();

        /*! \returns display name of component
         */
        static const iaString &getDisplayName();

        /*! \returns category of component for use in UI
         */
        static const iaString &getCategory();

    private:
        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! LOD trigger component pointer definition
     */
    typedef iLODTriggerComponent *iLODTriggerComponentPtr;
}

#endif // IGOR_LOD_TRIGGER_COMPONENT_H
