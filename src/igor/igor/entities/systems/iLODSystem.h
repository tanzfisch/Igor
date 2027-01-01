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

#ifndef IGOR_LOD_SYSTEM_H
#define IGOR_LOD_SYSTEM_H

#include <igor/entities/iEntitySystem.h>

namespace igor
{
    /*! updates LOD switch components based on distance to LOD triggers
     */
    class IGOR_API iLODSystem : public iEntitySystem
    {
    public:
        /*! init system
         */
        iLODSystem();

        /*! creates instance of this system type
         */
        static iEntitySystemPtr createInstance();

        /*! \returns type name of system
         */
        static const iaString &getTypeName();

        /*! updates system

        \param context update context
        */
        void onUpdate(const iEntitySceneUpdateContext &context) override;

        /*! \returns processing stage this system wants to run in
         */
        iEntitySystemStage getStage() const override;

    private:
        /*! view of LOD switch entities
         */
        iEntityViewPtr _switchView;

        /*! view of LOD trigger entities
         */
        iEntityViewPtr _triggerView;
    };
}

#endif // IGOR_LOD_SYSTEM_H
