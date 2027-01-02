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

#ifndef IGOR_PHYSICS_DEBUG_RENDER_SYSTEM_H
#define IGOR_PHYSICS_DEBUG_RENDER_SYSTEM_H

#include <igor/entities/iEntitySystem.h>
#include <igor/physics/iPhysics.h>

#include <vector>

namespace igor
{
    /*! draws the physics colliders of a scene as wireframes for debugging

    runs in the render stage and only draws when the render engine of the view has physics colliders visible.
    draws rigid body colliders (primitives, compounds and meshes, including voxel terrain block colliders) and the
    capsules of character controllers. static bodies are drawn green, dynamic bodies orange, kinematic bodies cyan and
    character controllers yellow
     */
    class IGOR_API iPhysicsDebugRenderSystem : public iEntitySystem
    {
    public:
        /*! creates the entity views
         */
        iPhysicsDebugRenderSystem();

        /*! creates instance of this system type
         */
        static iEntitySystemPtr createInstance();

        /*! \returns type name of system
         */
        static const iaString &getTypeName();

        /*! draws the colliders if they are visible in the render engine of the context

        \param context update context
        */
        void onUpdate(const iEntitySceneUpdateContext &context) override;

        /*! \returns processing stage this system wants to run in
         */
        iEntitySystemStage getStage() const override;

        /*! appends the world space debug line segments of all physics bodies and character controllers of the scene

        \param[out] lines receives the line segments, existing entries are kept
        */
        void appendDebugLines(std::vector<iPhysicsDebugLine> &lines) const;

    private:
        /*! view of physics body entities
         */
        iEntityViewPtr _bodyView;

        /*! view of character controller entities
         */
        iEntityViewPtr _characterView;
    };

} // namespace igor

#endif // IGOR_PHYSICS_DEBUG_RENDER_SYSTEM_H
