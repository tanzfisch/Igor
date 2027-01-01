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

#ifndef IGOR_OCTREE_COMPONENT_H
#define IGOR_OCTREE_COMPONENT_H

#include <igor/entities/iEntity.h>

#include <igor/data/iOctree.h>

namespace igor
{
    /*! octree component
     */
    class iOctreeComponent : public iEntityComponent
    {
        friend class iEntityTransformTraverser;

    public:
        /*! default ctor
         */
        iOctreeComponent();

        /*! ctor
         */
        iOctreeComponent(iOctreed::ObjectPtr object);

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

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! octree object
         */
        iOctreed::ObjectPtr _object = nullptr;

        /*! callback for loading component

        \param entity the entity this component relates to
        \param[out] asyncLoad if true try again if unsuccessful
        \returns true when loading was successful
        */
        bool onLoad(iEntityPtr entity, bool &asyncLoad) override;

        /*! callback to activate component
         */
        void onActivate(iEntityPtr entity) override;

        /*! callback to deactivate component
         */
        void onDeactivate(iEntityPtr entity) override;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

}

#endif // IGOR_OCTREE_COMPONENT_H