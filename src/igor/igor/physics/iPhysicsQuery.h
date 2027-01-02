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
#ifndef IGOR_PHYSICS_QUERY_H
#define IGOR_PHYSICS_QUERY_H

#include <igor/iDefines.h>
#include <igor/entities/iEntityComponent.h>

#include <iaux/math/iaVector3.h>
#include <iaux/math/iaMatrix.h>
using namespace iaux;

#include <functional>
#include <vector>

namespace igor
{
    /*! result of a ray or shape cast against a physics body
     */
    struct IGOR_API iPhysicsHit
    {
        /*! entity that was hit
         */
        iEntityID _entityID = iEntityID::getInvalid();

        /*! contact point in world space
         */
        iaVector3d _position;

        /*! unit surface normal of the hit body in world space, facing the incoming cast

        for a shape cast that starts overlapping, this is the outward normal of the overlapped body
         */
        iaVector3d _normal;

        /*! distance traveled by the ray or the shape center from the start to the hit
         */
        float64 _distance = 0.0;

        /*! fraction of the segment at which the hit occurred, in range 0 to 1
         */
        float64 _fraction = 1.0;
    };

    /*! filter selecting which entities a physics query can hit

    by default every entity with a physics body in the queried scene can be hit
     */
    struct IGOR_API iPhysicsQueryFilter
    {
        /*! entities that are ignored, e.g. the entity starting the query
         */
        std::vector<iEntityID> _ignoreEntities;

        /*! optional predicate, return true to let the query hit the given entity

        called from the thread performing the query while the physics world is locked for queries.
        the predicate must not modify the scene or physics bodies
         */
        std::function<bool(const iEntityID &)> _predicate;
    };

    /*! shape type of a shape cast
     */
    enum class iPhysicsCastShapeType
    {
        Sphere,
        Capsule,
        Box
    };

    /*! convex shape used for shape casts

    created with the static factory functions. the shape does not need to belong to an entity
     */
    struct IGOR_API iPhysicsCastShape
    {
        /*! shape kind
         */
        iPhysicsCastShapeType _type = iPhysicsCastShapeType::Sphere;

        /*! sphere: radius in _x; capsule: radius in _x and height from tip to tip in _y; box: full extents
         */
        iaVector3d _dimensions = iaVector3d(0.5, 0.0, 0.0);

        /*! rotation of the shape, which stays constant during the cast

        only the rotation is used. it must be an orthonormal rotation matrix; translation is ignored
         */
        iaMatrixd _rotation;

        /*! creates a sphere cast shape

        \param radius sphere radius, must be greater than zero
        \returns the cast shape
        */
        static iPhysicsCastShape createSphere(float64 radius);

        /*! creates an upright capsule cast shape

        by default the capsule is aligned with the world Y axis. use _rotation to orient it differently

        \param radius capsule radius, must be greater than zero
        \param height height from tip to tip, must be at least twice the radius
        \returns the cast shape
        */
        static iPhysicsCastShape createCapsule(float64 radius, float64 height);

        /*! creates a box cast shape

        \param size full width, height and depth, each must be greater than zero
        \returns the cast shape
        */
        static iPhysicsCastShape createBox(const iaVector3d &size);
    };
}

#endif // IGOR_PHYSICS_QUERY_H
