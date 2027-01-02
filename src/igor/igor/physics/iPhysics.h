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

#ifndef __IGOR_PHYSICS__
#define __IGOR_PHYSICS__

#include <igor/physics/iPhysicsBody.h>
#include <igor/physics/iPhysicsQuery.h>
#include <igor/physics/iPhysicsWorld.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/module/iModule.h>

#include <iaux/math/iaMatrix.h>
#include <iaux/system/iaTime.h>
#include <iaux/system/iaEvent.h>
using namespace iaux;

#include <memory>
#include <vector>
#include <map>
#include <string>
#include <mutex>

namespace igor
{

    class iPhysicsCollision;
    class iPhysicsJoint;
    class iPhysicsMaterial;
    class iPhysicsMaterialCombo;
    class iPhysicsUserMeshCollisionHandler;
    class iPhysicsCollisionConfig;

    typedef iaDelegate<unsigned, iPhysicsBody *, iPhysicsCollision *, const void *> iRayPreFilterDelegate;

    /*! line segment of a physics collider debug wireframe in world space
     */
    struct iPhysicsDebugLine
    {
        /*! start of the line segment
         */
        iaVector3d _start;

        /*! end of the line segment
         */
        iaVector3d _end;
    };

    /*! convex cast return info
    */
    struct IGOR_API iConvexCastReturnInfo
    {
        iaVector4d _point;
        iaVector4d _normal;
        int64 _contactID;
        iPhysicsBody *_hitBody;
        float64 _penetration;
    };

    /*! wrapper for newton game dynamics
    */
    class IGOR_API iPhysics : public iModule<iPhysics>
    {
        friend void PhysicsNodeDestructor(const void *body);
        friend void PhysicsNodeSetTransform(const void *body, const float64 *matrix, int threadIndex);
        friend void GenericContactProcessCompatible(const void *const newtonContactJoint, float64 timestep, int threadIndex);
        friend class iModule<iPhysics>;
        friend class iPhysicsCollision;
        friend class iTaskPhysics;
        friend class iPhysicsBody; // needed so newton can call dtor on bodys by it self
        friend class iPhysicsMaterialCombo;
        friend class iPhysicsCollisionConfig;
        friend class iPhysicsBodyComponent;
        friend class iPhysicsSystem;
        friend class iApplication;

    public:
        /*! set's the simulation rate in Hz

        default is 120Hz

        \param simulationRate simulation rate in Hz
        */
        void setSimulationRate(float64 simulationRate);

        /*! \returns simulation rate
        */
        float64 getSimulationRate();

        /*! registers handle to application handle event
        */
        void start();

        /*! unregisters handle from application handle event
        */
        void stop();

        /*! creates a material

        \returns pointer to new material
        */
        iPhysicsMaterial *createMaterial(const iaString &name);

        /*! \returns number of collisions currently alive
        */
        uint64 getCollisionCount();

        /*! \returns collision by id

        \param collisionID the collision id
        */
        iPhysicsCollision *getCollision(uint64 collisionID);

        /*! destroys physics collision

        \param collision the collision to destroy
        */
        void destroyCollision(iPhysicsCollision *collision);

        /*! destroys collision by id

        \param collisionID the collisions id
        */
        void destroyCollision(uint64 collisionID);

        /*! creates a world

        \returns pointer to world
        */
        iPhysicsWorld *createWorld();

        /*! \returns world by id

        \param id world id
        */
        iPhysicsWorld *getWorld(uint64 id);

        /*! \returns default world id
        */
        uint64 getDefaultWorldID();

        /*! destroy world by id

        \param id world id
        */
        void destroyWorld(uint64 id);

        /*! destroy world

        \param world the world to destroy
        */
        void destroyWorld(iPhysicsWorld *world);

        /*! \returns true if id belongs to a world

        \param id id of world
        */
        bool isWorld(uint64 id);

        void convexCast(const iaMatrixd &matrix, const iaVector3d &target, iPhysicsCollision *collisionVolume, iRayPreFilterDelegate preFilterDelegate, void *userData, std::vector<iConvexCastReturnInfo> &result, int32 maxContactCount = 10);

        /*! creates a collision configuration

        \returns pointer to collision configuration
        */
        iPhysicsCollisionConfig *createCollisionConfig();

        /*! \returns collision configuration by id

        \param collisionConfigID collision configuration id
        */
        iPhysicsCollisionConfig *getCollisionConfig(uint64 collisionConfigID);

        /*! destroy collision configuration by id

        \param collisionConfigID collision configuration id
        */
        void destroyCollisionConfig(uint64 collisionConfigID);

        /*! destroy collision configuration

        \param physicsCollisionConfig the collision configuration to destroy
        */
        void destroyCollisionConfig(iPhysicsCollisionConfig *physicsCollisionConfig);

        /*! \returns true if id belongs to a collision configuration

        \param collisionConfigID id of collision configuration
        */
        bool isCollisionConfig(uint64 collisionConfigID);

        /*! destroys a collision configuration and releases the shared collision it built

        unlike destroyCollisionConfig, this also releases the reference to the shared collision held by a
        finalized configuration and deletes the configuration itself

        \param collisionConfigID collision configuration id
        */
        void releaseCollisionConfig(uint64 collisionConfigID);


        /*! creates a joint
        */
        iPhysicsJoint *createJoint(iPhysicsBody *body0, iPhysicsBody *body1 = nullptr, int maxDOF = 6);

        /*! \returns joint by id

        \param jointID the joint id
        */
        iPhysicsJoint *getJoint(uint64 jointID);

        /*! \returns true if id is a joint

        \param jointID the joint id
        */
        bool isJoint(uint64 jointID);

        /*! \returns physics material by ID

        \param id the id of the physics material
        */
        iPhysicsMaterial *getMaterial(int64 id);

        /*! \returns material id by name

        \param name the name of the material
        */
        int64 getMaterialID(const iaString &name);

        /*! configures material for body

        \param body the body to configure the material
        \param materialID the material's id to set
        */
        void setMaterial(iPhysicsBody *body, int64 materialID);

        /*! \returns the default material
        */
        iPhysicsMaterial *getDefaultShader();

        /*! \returns the default material id
        */
        int64 getDefaultMaterialID();

        /*! creates a newton body and connects it with a newton collision

        \param body the collision to connect with
        \returns shared pointer to newton body
        */
        iPhysicsBody *createBody(iPhysicsCollision *collisionVolume);

        /*! creates a kinematic newton body and connects it with a newton collision

        kinematic bodies keep infinite mass, are not integrated by the simulation and keep their velocity for contacts

        \param collisionVolume the collision to connect with
        \returns pointer to physics body
        */
        iPhysicsBody *createKinematicBody(iPhysicsCollision *collisionVolume);

        /*! destroy physics body

        \param body the body to destroy
        */
        void destroyBody(iPhysicsBody *body);

        /*! destroy physics body (asynchronous)

        \param body the body to destroy
        */
        void destroyBodyAsync(iPhysicsBody *body);

        /*! destrox body by ID

        \param bodyID the ID of the body to be destroyed
        */
        void destroyBody(uint64 bodyID);

        /*! \returns body by given ID

        \pram bodyID the body's ID
        */
        iPhysicsBody *getBody(uint64 bodyID);

        /*! \returns true if id belongs to a body
        */
        bool isBody(uint64 bodyID);

        /*! appends the world space edges of the collision shape of a body

        used for debug drawing of physics colliders. primitives, compounds and mesh collisions (including voxel terrain
        block colliders) are converted to polygons and each polygon edge becomes a line segment. existing entries in lines
        are kept. waits for a running physics update to finish. must not be called from physics callbacks

        \param bodyID body to extract the collider of
        \param[out] lines receives the line segments
        \returns true if the body exists
        */
        bool getCollisionDebugLines(iPhysicsBodyID bodyID, std::vector<iPhysicsDebugLine> &lines);

        /*! creates newton collision in shape of a box

        \param width width of box
        \param height height of box
        \param depth depth of box
        \param offset matrix as offset to origin
        \returns physics collision
        */
        iPhysicsCollision *createBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset);

        /*! creates a collision shape based on a mesh

        keeps the mesh data in CPU memory and reloads it from the source model if it was already discarded

        \param mesh the mesh
        \param faceAttribute an integer attribute associated with the faces
        \param offset local offset matrix
        \returns physics collision
        */
        iPhysicsCollision *createMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset);

        /*! creates newton collision in shape of a sphere

        \param radius radius of sphere
        \param offset matrix as offset to origin
        \returns physics collision
        */
        iPhysicsCollision *createSphere(float64 radius, const iaMatrixd &offset);

        /*! creates newton collision in shape of a cone

        \param radius radius of cone
        \param height height of cone
        \param offset matrix as offset to origin
        \returns physics collision
        */
        iPhysicsCollision *createCone(float64 radius, float64 height, const iaMatrixd &offset);

        /*! creates newton collision in shape of a capsule

        \param radius radius of capsule
        \param height height of capsule
        \param offset matrix as offset to origin
        \returns physics collision
        */
        iPhysicsCollision *createCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset);

        /*! creates newton collision in shape of a cylinder

        \param radius radius of cylinder
        \param height height of cylinder
        \param offset matrix as offset to origin
        \returns physics collision
        */
        iPhysicsCollision *createCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset);

        /*! creates a collision compound from multiple collisions

        \param collisions list od collisions
        \returns a compound collision
        */
        iPhysicsCollision *createCompound(std::vector<iPhysicsCollision *> &collisions);

        /*! returns the mass matrix from given body

        \todo have not realy understood that yet

        \param newtonBody the newton body
        \param mass the returned mass
        \param Ixx ???
        \param Iyy ???
        \param Izz ???
        */
        void getMassMatrix(void *newtonBody, float64 &mass, float64 &Ixx, float64 &Iyy, float64 &Izz);

        /*! the mass matrix of newton body

        \todo have not realy understood that yet

        \param newtonBody handle to newton body
        \param mass mass of newton body
        \param Ixx ???
        \param Iyy ???
        \param Izz ???
        */
        void setMassMatrix(void *newtonBody, float64 mass, float64 Ixx, float64 Iyy, float64 Izz);

        /*!
        */
        void setUserJointAddAngularRow(iPhysicsJoint *joint, float64 relativeAngleError, const iaVector3d &pin);
        void setUserJointSetRowMinimumFriction(iPhysicsJoint *joint, float64 friction);
        void setUserJointSetRowMaximumFriction(iPhysicsJoint *joint, float64 friction);

        /*! binds transform node to newton body

        \param body handle to newton body
        \param transformNode transform node to bind
        \param sync if true the bodys matrix will be updated with the transform node one

        \todo bind does not work prior to the transform node ist not part of the scene
        */

        /*! binds a physics body to an entity

        \param body physics body
        \param entity entity to bind to
        \param sync if true synchronizes body matrix from entity transform
        */
        void bindEntity(iPhysicsBody *body, iEntityPtr entity, bool sync = true);

    private:
        /*! mutex serializing queries with simulation updates and body changes
        */
        std::recursive_mutex _queryMutex;

        /*! casts a ray segment in one scene

        \param sceneID scene to query
        \param from start of segment
        \param to end of segment
        \param filter filter excluding entities
        \param all if true collect all hits, otherwise only the closest
        \param[out] hits collected hits
        \returns true if there is at least one hit
        */
        bool queryRays(const iEntitySceneID &sceneID, const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter, bool all, std::vector<iPhysicsHit> &hits);

        /*! sweeps a convex shape in one scene

        \param sceneID scene to query
        \param shape shape to sweep
        \param from start position
        \param to end position
        \param filter filter excluding entities
        \param[out] hit first hit
        \returns true if there is a hit
        */
        bool queryShape(const iEntitySceneID &sceneID, const iPhysicsCastShape &shape, const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter, iPhysicsHit &hit);

        /*! mutex to protect world list
        */
        iaMutex _worldListMutex;

        /*! mutex to protect body list
        */
        iaMutex _bodyListMutex;

        /*! mutex to protect joint list
        */
        iaMutex _jointListMutex;

        /*! mutex to protect material list
        */
        iaMutex _materialListMutex;

        /*! mutex to protect collisions list
        */
        iaMutex _collisionsListMutex;

        /*! mutex to protect collision config list
        */
        iaMutex _collisionsConfigListMutex;

        /*! default world
        */
        void *_defaultWorld = nullptr;

        /*! default world ID
        */
        uint64 _defaultWorldID = iPhysicsWorld::INVALID_WORLD_ID;

        /*! shadow world
        */
        void *_shadowWorld = nullptr;

        /*! shadow world ID
        */
        uint64 _shadowWorldID = iPhysicsWorld::INVALID_WORLD_ID;

        /*! map of worlds
        */
        std::map<uint64, iPhysicsWorld *> _worlds;

        /*! map of collision configs
        */
        std::map<uint64, iPhysicsCollisionConfig *> _collisionConfigs;

        /*! list of collisions
        */
        std::map<uint64, iPhysicsCollision *> _collisions;

        /*! shared collisions by collision configuration key
        */
        std::map<std::string, uint64> _sharedCollisions;

        /*! collision configuration keys and reference counts by shared collision id
        */
        std::map<uint64, std::pair<std::string, uint32>> _sharedCollisionRefs;

        /*! meshes referenced by shared collisions, kept alive so their addresses stay unique
        */
        std::map<uint64, std::vector<iMeshPtr>> _sharedCollisionMeshes;

        /*! list of bodies
        */
        std::map<uint64, iPhysicsBody *> _bodies;

        /*! list of bodies to delete
        */
        std::vector<iPhysicsBody *> _bodiesToDelete;

        /*! mutex to protect bodies to delete
        */
        iaMutex _mutexBodiesToDelete;

        /*! list of bodies to transform
        */
        std::vector<std::pair<iPhysicsBody *, iaMatrixd>> _bodiesToTransform;

        /*! mutex to protect bodies to transform
        */
        iaMutex _mutexBodiesToTransform;

        struct Contact
        {
            iPhysicsMaterialCombo *_material;
            iPhysicsBody *_body1;
            iPhysicsBody *_body2;
        };

        /*! queue of contacts to trigger
        */
        std::vector<Contact> _bodyContacts;

        /*! mutex to protect contacts list
        */
        iaMutex _mutexBodyContacts;

        /*! list of joints
        */
        std::map<uint64, iPhysicsJoint *> _joints;

        /*! map of materials
        */
        std::map<int64, iPhysicsMaterial *> _materials;

        /*! id of default material
        */
        int64 _defaultMaterialID = iPhysicsMaterial::INVALID_PHYSICSMATERIAL_ID;

        /*! last frame time
        */
        iaTime _lastTime;

        /*! if true physics is running
        */
        bool _running = true;

        /*! current simulation rate in Hz
        */
        float64 _simulationRate = 120.0;

        /*! queues transformation on body

        \param body the body to transform
        \param matrix the transform matrix
        */
        void queueTransformation(iPhysicsBody *body, const iaMatrixd &matrix);

        /*! queues contacr

        \param material involved material combination
        \param body1 first involved body
        \param body2 second involved body
        */
        void queueContact(iPhysicsMaterialCombo *material, iPhysicsBody *body1, iPhysicsBody *body2);

        /*! creates newton collision in shape of a box

        \param width width of box
        \param height height of box
        \param depth depth of box
        \param offset matrix as offset to origin
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset, uint64 worldID);

        /*! creates a collision shape based on a mesh

        keeps the mesh data in CPU memory and reloads it from the source model if it was already discarded

        \param mesh the mesh 
        \param faceAttribute an integer attribute associated with the faces
        \param offset local offset matrix
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset, uint64 worldID);

        /*! creates a user mesh collision

        \todo this is not done yet

        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createUserMeshCollision(const iaVector3d &minBox, const iaVector3d &maxBox, iPhysicsUserMeshCollisionHandler *handler, uint64 worldID);

        /*! creates newton collision in shape of a sphere

        \param radius radius of sphere
        \param offset matrix as offset to origin
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createSphere(float64 radius, const iaMatrixd &offset, uint64 worldID);

        /*! creates newton collision in shape of a cone

        \param radius radius of cone
        \param height height of cone
        \param offset matrix as offset to origin
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createCone(float64 radius, float64 height, const iaMatrixd &offset, uint64 worldID);

        /*! creates newton collision in shape of a capsule

        \param radius radius of capsule
        \param height height of capsule
        \param offset matrix as offset to origin
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset, uint64 worldID);

        /*! creates newton collision in shape of a cylinder

        \param radius radius of cylinder
        \param height height of cylinder
        \param offset matrix as offset to origin
        \param worldID the world's id this collision will be created with
        \returns physics collision
        */
        iPhysicsCollision *createCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset, uint64 worldID);

        /*! creates a collision compound from multiple collisions

        \param collisions list od collisions
        \param worldID the world's id this collision will be created with
        \returns a compound collision
        */
        iPhysicsCollision *createCompound(std::vector<iPhysicsCollision *> &collisions, uint64 worldID);

        /*! setup generic collision callback for specified material combination

        \param materialCombo the material combination specified
        */
        void setCollisionCallback(iPhysicsMaterialCombo *materialCombo);

        /*! sets softness between two materials

        \param materialCombo the two materials
        \param value softness valueget
        */
        void setSoftness(iPhysicsMaterialCombo *materialCombo, float64 value);

        /*! sets elasticity between two materials

        \param materialCombo the two materials
        \param elasticCoef elastic coefficient
        */
        void setElasticity(iPhysicsMaterialCombo *materialCombo, float64 elasticCoef);

        /*! sets friction between two materials

        \param materialCombo the two materials
        \param staticFriction static friction
        \param kineticFriction kinetic friction
        */
        void setFriction(iPhysicsMaterialCombo *materialCombo, float64 staticFriction, float64 kineticFriction);

        /*! creates the default material
        */
        void createDefaultMaterial();

        /*! destroys default material
		*/
        void destroyDefaultMaterial();

        /*! destroys all materials
        */
        void destroyMaterials();

        /*! creates the default world
        */
        void createDefaultWorld();

        /*! releases newton body

        \param newtonBody handle to newton body
        */
        void destroyNewtonBody(void *newtonBody);

        /*! releases newton collision

        \param collision handle to newton collision
        */
        void destroyNewtonCollision(void *collision, uint64 worldID);

        /*! returns a shared collision for the given collision configuration, building it on first use

        identical configurations in the same world share one collision. each acquire must be matched by a
        releaseSharedCollision. compound sub collisions are destroyed right after the compound is built

        \param collisionConfig collision configuration to build the collision from
        \param worldID world to build the collision in
        
eturns shared collision or nullptr if the configuration defines no shapes
        */
        iPhysicsCollision *acquireSharedCollision(const iPhysicsCollisionConfig *collisionConfig, uint64 worldID);

        /*! builds the sharing key of a collision configuration for a world

        the key contains the world id and all shape types, parameters, offsets and mesh identities

        \param collisionConfig collision configuration
        \param worldID world the collision is built in
        \returns sharing key
        */
        static std::string makeSharedCollisionKey(const iPhysicsCollisionConfig *collisionConfig, uint64 worldID);

        /*! releases one reference of a shared collision

        destroys the collision when the last reference is released

        \param collisionID id of the shared collision
        */
        void releaseSharedCollision(uint64 collisionID);

        /*! updates newton bodys matrix

        \param newtonBody handle to newton body
        \param matrix the matrix
        */
        void updateMatrix(void *newtonBody, const iaMatrixd &matrix);

        /*! returns body matrix

        \param newtonBody the newton body
        \param[in,out] matrix the returned matrix
        */
        void getMatrix(void *newtonBody, iaMatrixd &matrix);

        /*! \returns pointer to user data in given newton body

        \param newtonBody the nevton body
        */
        void *getUserDataFromBody(void *newtonBody);

        /*! returns velocity for given nevton body

        \param newtonBody given newvton body
        \param velocity out value velocity
        */
        void setVelocity(void *newtonBody, const iaVector3d &velocity);
        void setOmega(void *newtonBody, const iaVector3d &omega);
        void getVelocity(void *newtonBody, iaVector3d &velocity);

        /*! set or apply force on nevton body

        \param newtonBody the body to apply the force to
        \param force the force to apply
        */
        void setForce(void *newtonBody, const iaVector3d &force);

        /*! sets angular damping of specified newton body

        \param newtonBody specified newton body
        \param angularDamp the angular damping
        */
        void setAngularDamping(void *newtonBody, const iaVector3d &angularDamp);

        /*! sets linear damping of specified newton body

        \param newtonBody specified newton body
        \param linearDamp the linear damping
        */
        void setLinearDamping(void *newtonBody, float64 linearDamp);

        /*! sets torque of specified newton body

        \param newtonBody specified newton body
        \param torque the torque
        */
        void setTorque(void *newtonBody, const iaVector3d &torque);

        /*! update newton calculations
        */
        void onUpdate();

        /*! handles queues like deleting stuff moving stuff etc.
        */
        void onUpdateQueues();

        /*! initializes newton world
        */
        iPhysics();

        /*! destroys newton world

        \todo how to handle bodys and collisions that we want to destroy earlier?
        */
        ~iPhysics();
    };

    /*! \example Physics/src/PhysicsExample.cpp
    Physics usage example.

    \include Physics/src/PhysicsExample.h
    */

} // namespace igor

#endif
