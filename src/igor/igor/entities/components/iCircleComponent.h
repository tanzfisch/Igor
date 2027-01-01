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

#ifndef IGOR_CIRCLE_COLLISION_2D_COMPONENT_H
#define IGOR_CIRCLE_COLLISION_2D_COMPONENT_H

#include <igor/entities/iEntity.h>

#include <igor/data/iOctree.h>

namespace igor
{
    /*! 2D circle collision component
     */
    class iCircleComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iCircleComponent();

        /*! ctor
         */
        iCircleComponent(float64 radius, const iaVector2d &offset = iaVector2d());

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

        /*! \returns the circles radius
         */
        float64 getRadius() const;

        /*! sets radius

        \param radius the radius to set
        */
        void setRadius(float64 radius);

        /*! \returns the offset position
         */
        const iaVector2d &getOffset() const;

        /*! sets offset

        \param offset the offset to set
        */
        void setOffset(const iaVector2d &offset);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! the circles radius
         */
        float64 _radius = 0.0;

        /*! the offset position
         */
        iaVector2d _offset;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! circle component pointer definition
    */
    typedef iCircleComponent *iCircleComponentPtr;
}

#endif // IGOR_CIRCLE_COLLISION_2D_COMPONENT_H