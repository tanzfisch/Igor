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

#ifndef IGOR_PHYSICS_SYSTEM_H
#define IGOR_PHYSICS_SYSTEM_H

#include <igor/entities/iEntitySystem.h>
#include <igor/physics/iPhysicsQuery.h>

#include <vector>

namespace igor
{
    /*! initializes and synchronizes rigid-body physics components
     */
    class IGOR_API iPhysicsSystem : public iEntitySystem
    {
    public:
        /*! init system
         */
        iPhysicsSystem();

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

        /*! casts a ray segment and returns the closest hit in this system's scene

        only initialized physics bodies bound to this scene are considered. waits for a running physics update to finish.
        concurrent queries are serialized. must not be called from physics callbacks

        \param from start of the segment in world space
        \param to end of the segment in world space
        \param[out] hit closest hit, unchanged if there is no hit
        \param filter optional filter excluding entities
        \returns true if a body was hit
        */
        bool raycast(const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit, const iPhysicsQueryFilter &filter = iPhysicsQueryFilter()) const;

        /*! casts a ray segment and returns the hits of all bodies in this system's scene

        returns the first hit of each body along the segment. same threading rules as raycast()

        \param from start of the segment in world space
        \param to end of the segment in world space
        \param filter optional filter excluding entities
        \returns hits sorted from closest to farthest
        */
        std::vector<iPhysicsHit> raycastAll(const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter = iPhysicsQueryFilter()) const;

        /*! sweeps a convex shape along a segment and returns the first hit in this system's scene

        the shape keeps its orientation during the sweep. if the shape overlaps or touches a body at the start and moves
        into it (or does not move), the hit fraction is zero. if it moves away from or along that body, that body is skipped
        for the rest of this sweep.
        same threading rules as raycast()

        \param shape shape to sweep
        \param from start position of the shape center in world space
        \param to end position of the shape center in world space
        \param[out] hit first hit, unchanged if there is no hit
        \param filter optional filter excluding entities
        \returns true if a body was hit
        */
        bool shapeCast(const iPhysicsCastShape &shape, const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit, const iPhysicsQueryFilter &filter = iPhysicsQueryFilter()) const;


        /*! \returns processing stage this system wants to run in
         */
        iEntitySystemStage getStage() const override;

    private:
        /*! view of physics body entities
         */
        iEntityViewPtr _view;
    };
}

#endif // IGOR_PHYSICS_SYSTEM_H
