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

#ifndef IGOR_PHYSICS_BODY_COMPONENT_H
#define IGOR_PHYSICS_BODY_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/physics/iPhysicsBody.h>
#include <igor/physics/iPhysicsCollisionConfig.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/threading/tasks/iTask.h>

#include <iaux/math/iaVector3.h>
#include <iaux/math/iaMatrix.h>
using namespace iaux;

#include <any>
#include <vector>

namespace igor
{
    /*! collision shape type for iPhysicsBodyComponent
     */
    enum class iPhysicsShapeType
    {
        Box,
        Sphere,
        Cone,
        Capsule,
        Cylinder,
        Mesh
    };

    /*! serializable descriptor for a collision shape attached to a physics body
     */
    struct iPhysicsShapeDescriptor
    {
        /*! shape kind
         */
        iPhysicsShapeType _type = iPhysicsShapeType::Box;

        /*! box dimensions (width, height, depth) or (radius0, radius1, height)
         */
        iaVector3d _dimensions = iaVector3d(1.0, 1.0, 1.0);

        /*! face attribute for mesh collisions
         */
        int64 _faceAttribute = 0;

        /*! local offset transform
         */
        iaMatrixd _offset;
    };

    /*! rigid-body physics component backed by Newton dynamics
     */
    class IGOR_API iPhysicsBodyComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iPhysicsBodyComponent() = default;

        /*! dtor
         */
        ~iPhysicsBodyComponent() override;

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

        /*! adds a box collision shape

        \param width box width
        \param height box height
        \param depth box depth
        \param offset local offset matrix
        */
        void addBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset = iaMatrixd());

        /*! adds a sphere collision shape

        \param radius sphere radius
        \param offset local offset matrix
        */
        void addSphere(float64 radius, const iaMatrixd &offset = iaMatrixd());

        /*! adds a cone collision shape

        \param radius cone radius
        \param height cone height
        \param offset local offset matrix
        */
        void addCone(float64 radius, float64 height, const iaMatrixd &offset = iaMatrixd());

        /*! adds a capsule collision shape

        \param radius0 first radius
        \param radius1 second radius
        \param height capsule height
        \param offset local offset matrix
        */
        void addCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset = iaMatrixd());

        /*! adds a cylinder collision shape

        \param radius0 first radius
        \param radius1 second radius
        \param height cylinder height
        \param offset local offset matrix
        */
        void addCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset = iaMatrixd());

        /*! adds a mesh collision shape

        keeps the mesh data in CPU memory and reloads it from the source model if it was already discarded

        \param mesh mesh to build collision tree from
        \param faceAttribute face attribute for the mesh
        \param offset local offset matrix
        */
        void addMesh(iMeshPtr mesh, int64 faceAttribute = 0, const iaMatrixd &offset = iaMatrixd());

        /*! \returns list of configured collision shape descriptors
         */
        const std::vector<iPhysicsShapeDescriptor> &getShapes() const;

        /*! finalizes collision shapes and prepares body creation

        \param asynchronous if true finalizes on a worker thread
        */
        void finalizeCollision(bool asynchronous = false);

        /*! initializes the Newton physics body if collision is finalized

        \param entity owning entity
        \param worldMatrix initial world matrix
        \returns true if body is initialized
        */
        bool initPhysicsBody(iEntityPtr entity, const iaMatrixd &worldMatrix);

        /*! \returns true if the Newton body has been created
         */
        bool isInitialized() const;

        /*! \returns physics body ID
         */
        iPhysicsBodyID getBodyID() const;

        /*! sets whether the body is kinematic

        a kinematic body is driven by the entity transform instead of the simulation. its newton body
        follows the entity world matrix every physics step, so dynamic bodies, queries and character
        controllers collide with it at its live pose. its velocity is derived from the transform change
        so dynamic bodies and riders are carried along. changing this on an initialized body recreates it

        \param kinematic true to make the body kinematic
        */
        void setKinematic(bool kinematic);

        /*! \returns true if the body is kinematic
         */
        bool isKinematic() const;

        /*! \returns linear velocity the kinematic body moved with during the last physics step
         */
        const iaVector3d &getKinematicVelocity() const;

        /*! synchronizes a kinematic body with the entity world matrix

        called by iPhysicsSystem before the physics update

        \param worldMatrix current entity world matrix
        \param timeStep duration of one physics step in seconds
        */
        void syncKinematicBody(const iaMatrixd &worldMatrix, float64 timeStep);

        /*! sets body mass (0 for static body)

        \param mass mass in kg
        */
        void setMass(float64 mass);

        /*! \returns body mass
         */
        float64 getMass() const;

        /*! sets physics material ID

        \param materialID physics material ID
        */
        void setMaterial(int64 materialID);

        /*! \returns physics material ID
         */
        int64 getMaterial() const;

        /*! sets user data on physics body

        \param userData arbitrary user data
        */
        void setUserData(const std::any &userData);

        /*! \returns user data
         */
        std::any getUserData() const;

        /*! sets force applied to body

        \param force force vector
        */
        void setForce(const iaVector3d &force);

        /*! \returns current force
         */
        const iaVector3d &getForce() const;

        /*! sets torque applied to body

        \param torque torque vector
        */
        void setTorque(const iaVector3d &torque);

        /*! \returns current torque
         */
        const iaVector3d &getTorque() const;

        /*! sets linear damping

        \param damping linear damping factor
        */
        void setLinearDamping(float64 damping);

        /*! \returns linear damping
         */
        float64 getLinearDamping() const;

        /*! sets angular damping

        \param damping angular damping per axis
        */
        void setAngularDamping(const iaVector3d &damping);

        /*! \returns angular damping
         */
        const iaVector3d &getAngularDamping() const;

        /*! \returns current linear velocity
         */
        iaVector3d getVelocity() const;

        /*! \returns current angular velocity (omega)
         */
        iaVector3d getOmega() const;

        /*! sets delegate for ApplyForceAndTorque callback

        \param delegate force and torque callback delegate
        */
        void setForceAndTorqueDelegate(iApplyForceAndTorqueDelegate delegate);

        /*! removes ApplyForceAndTorque callback delegate
         */
        void resetForceAndTorqueDelegate();

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! collision config ID
         */
        uint64 _collisionConfigID = iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID;

        /*! Newton physics body ID
         */
        iPhysicsBodyID _bodyID = iPhysicsBody::INVALID_PHYSICSBODY_ID;

        /*! shared collision ID this component holds a reference to
         */
        uint64 _sharedCollisionID = iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID;

        /*! async prepare collision task ID
         */
        iTaskID _prepareCollisionTask = iTask::INVALID_TASK_ID;

        /*! physics material ID
         */
        int64 _materialID = 0;

        /*! body mass
         */
        float64 _mass = 0.0;

        /*! true if the body is kinematic
         */
        bool _kinematic = false;

        /*! true once the kinematic body was synchronized at least once
         */
        bool _kinematicSynced = false;

        /*! world matrix of the kinematic body at the last synchronization
         */
        iaMatrixd _kinematicMatrix;

        /*! linear velocity of the kinematic body derived from the last synchronization
         */
        iaVector3d _kinematicVelocity;

        /*! linear damping
         */
        float64 _linearDamping = 0.1;

        /*! angular damping
         */
        iaVector3d _angularDamping = iaVector3d(0.1, 0.1, 0.1);

        /*! current force
         */
        iaVector3d _force;

        /*! current torque
         */
        iaVector3d _torque;

        /*! user data
         */
        std::any _userData;

        /*! optional force and torque delegate
         */
        iApplyForceAndTorqueDelegate *_applyForceAndTorqueDelegate = nullptr;

        /*! true when body has been created
         */
        bool _initialized = false;

        /*! stored shape descriptors
         */
        std::vector<iPhysicsShapeDescriptor> _shapes;

        /*! ensures a collision config exists
         */
        iPhysicsCollisionConfig *ensureCollisionConfig();

        /*! callback when async collision task completes

        \param taskID finished task ID
        */
        void onTaskFinished(iTaskID taskID);

        /*! destroys physics resources owned by this component
         */
        void destroyPhysicsResources();

        /*! callback on deactivation
         */
        void onDeactivate(iEntityPtr entity) override;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! physics body component pointer definition
     */
    typedef iPhysicsBodyComponent *iPhysicsBodyComponentPtr;
}

#endif // IGOR_PHYSICS_BODY_COMPONENT_H
