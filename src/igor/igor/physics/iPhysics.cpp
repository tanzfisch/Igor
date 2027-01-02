// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/physics/iPhysics.h>

#include <iaux/system/iaConsole.h>
#include <igor/physics/iPhysicsWorld.h>
#include <igor/system/iTimer.h>
#include <igor/system/iApplication.h>
#include <iaux/math/iaVector3.h>
#include <igor/threading/iTaskManager.h>
#include <igor/physics/iPhysicsBody.h>
#include <igor/physics/iPhysicsCollision.h>
#include <igor/physics/iPhysicsJoint.h>
#include <igor/physics/iPhysicsMaterial.h>
#include <igor/physics/iPhysicsMaterialCombo.h>
#include <igor/physics/iPhysicsCollisionConfig.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/physics/iPhysicsUserMeshCollisionHandler.h>
#include <iaux/data/iaConvert.h>
#include <igor/resources/config/iConfig.h>

#include <dgNewton/Newton.h>

namespace igor
{

    /*! callback for physics body destruction

    \param body pointer to body that got destroyed
    */
    void PhysicsNodeDestructor(const void *body)
    {
        iPhysicsBody *physicsBody = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(static_cast<const NewtonBody *>(body)));
        if (nullptr != physicsBody)
        {
            physicsBody->release();
            iPhysics::getInstance().destroyBodyAsync(physicsBody);
        }
    }

    /*! \todo dirty workaround because of casting issues
     */
    void PhysicsNodeSetTransform(const void *body, const float64 *matrix, int threadIndex)
    {
        iPhysicsBody *physicsBody = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(static_cast<const NewtonBody *>(body)));
        if (nullptr != physicsBody && !physicsBody->isKinematic())
        {
            iaMatrixd m;
            m.setData(matrix);
            iPhysics::getInstance().queueTransformation(physicsBody, m);
        }
    }

    /*! updates the scene graph node transformation

    \param body the body that changed it's position
    \param matrix the updated matrix from newton
    \param threadIndex
    */
    void PhysicsNodeSetTransformation(const NewtonBody *const body, const dFloat *const matrix, int threadIndex)
    {
        PhysicsNodeSetTransform(static_cast<const void *>(body), matrix, threadIndex);
    }

    /*! redirects all apply force and torque calls to igor physics bodies

    \param body the newton body
    \param timestep time delta
    \param threadIndex ???
    */
    void PhysicsApplyForceAndTorque(const void *body, float64 timestep, int threadIndex)
    {
        iPhysicsBody *physicsBody = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(static_cast<const NewtonBody *>(body)));
        if (nullptr != physicsBody)
        {
            physicsBody->applyForceAndTorque(timestep);
        }
    }

    /*!

    \param joint the newton joint to submit the constraints to
    \param timestep time delta
    \param threadIndex thread index
    */
    void SubmitConstraints(const void *const joint, float64 timestep, int threadIndex)
    {
        iPhysicsJoint *physicsJoint = static_cast<iPhysicsJoint *>(NewtonJointGetUserData(static_cast<const NewtonJoint *>(joint)));
        if (physicsJoint != nullptr)
        {
            physicsJoint->submitConstraints(timestep);
        }
    }

    /*! generic handle to handle contacts between two bodies

    \param newtonContactJoint the contact joint
    \param timestep time delta
    \param threadIndex thread index
    */
    void GenericContactProcessCompatible(const void *const newtonContactJoint, float64 timestep, int threadIndex)
    {
        con_assert(newtonContactJoint != nullptr, "zero pointer");

        NewtonBody *body0 = NewtonJointGetBody0(static_cast<const NewtonJoint *>(newtonContactJoint));
        NewtonBody *body1 = NewtonJointGetBody1(static_cast<const NewtonJoint *>(newtonContactJoint));

        con_assert(body0 != nullptr && body1 != nullptr, "zero pointers");

        if (body0 != nullptr && body1 != nullptr)
        {
            iPhysicsBody *physicsBody0 = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(static_cast<const NewtonBody *>(body0)));
            iPhysicsBody *physicsBody1 = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(static_cast<const NewtonBody *>(body1)));

            // con_assert(physicsBody0 != nullptr && physicsBody1 != nullptr, "zero pointers");

            if (physicsBody0 != nullptr && physicsBody1 != nullptr)
            {
                void *contact = NewtonContactJointGetFirstContact(static_cast<const NewtonJoint *>(newtonContactJoint));
                NewtonMaterial *materialCombo = NewtonContactGetMaterial(contact);
                iPhysicsMaterialCombo *physicsMaterialCombo = static_cast<iPhysicsMaterialCombo *>(NewtonMaterialGetMaterialPairUserData(materialCombo));

                if (physicsMaterialCombo != nullptr)
                {
                    iPhysics::getInstance().queueContact(physicsMaterialCombo, physicsBody0, physicsBody1);
                }
            }
        }
    }

    // ugly workaround
    void GenericContactProcess(const NewtonJoint *const newtonContactJoint, dFloat timestep, int threadIndex)
    {
        GenericContactProcessCompatible(static_cast<const void *>(newtonContactJoint), timestep, threadIndex);
    }

    iPhysics::iPhysics()
    {
        createDefaultWorld();
        createDefaultMaterial();
    }

    iPhysics::~iPhysics()
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        stop();

        if (!_bodies.empty())
        {
            con_warn("possible memory leak! " << iaString::toString(_bodies.size()) << " physics bodys left");
            auto bodies = _bodies;

            for (auto pair : bodies)
            {
                destroyBody(pair.second);
            }
        }

        if (!_collisions.empty())
        {
            con_warn("possible memory leak! " << iaString::toString(_collisions.size()) << " physics collisions left");
            auto collisions = _collisions;

            for (auto pair : collisions)
            {
                destroyCollision(pair.second);
            }
        }

        destroyMaterials();
        NewtonMaterialDestroyAllGroupID(static_cast<const NewtonWorld *>(_defaultWorld));

        // need a copy because destroyWorld would manipulate the list we are iterating
        auto worldsToDelete = _worlds;
        for (auto world : worldsToDelete)
        {
            destroyWorld(world.second);
        }

        // todo clear joints
    }

    struct PreFilterUserData
    {
        iRayPreFilterDelegate preFilterDelegate;
        void *userData = nullptr;
    };

    unsigned CommonRayPrefilterCallback(const NewtonBody *const newtonBody, const NewtonCollision *const collision, void *const userData)
    {
        iPhysicsCollision *physicsCollision = static_cast<iPhysicsCollision *>(NewtonCollisionGetUserData(collision));
        if (physicsCollision != nullptr)
        {
            iPhysicsBody *physicsBody = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(newtonBody));
            if (physicsBody != nullptr)
            {
                iPhysicsCollision *physicsCollision = static_cast<iPhysicsCollision *>(NewtonCollisionGetUserData(collision));

                con_assert(physicsCollision != nullptr, "zero pointer");

                PreFilterUserData *preFilterUserData = static_cast<PreFilterUserData *>(userData);
                return preFilterUserData->preFilterDelegate(physicsBody, physicsCollision, preFilterUserData->userData);
            }

            return 1;
        }
        else
        {
            return 0;
        }
    }

    void iPhysics::convexCast(const iaMatrixd &matrix, const iaVector3d &target, iPhysicsCollision *collisionVolume, iRayPreFilterDelegate preFilterDelegate, void *userData, std::vector<iConvexCastReturnInfo> &result, int32 maxContactCount)
    {
        con_assert(maxContactCount <= 16, "param out of range");

        NewtonWorldConvexCastReturnInfo info[16];
        float64 param = 1.2; // TODO ?
        PreFilterUserData preFilterUserData;
        preFilterUserData.preFilterDelegate = preFilterDelegate;
        preFilterUserData.userData = userData;

        int numberOfContacts = NewtonWorldConvexCast(static_cast<const NewtonWorld *>(_defaultWorld), matrix.getData(), target.getData(),
                                                     static_cast<const NewtonCollision *>(collisionVolume->_collision), &param, &preFilterUserData,
                                                     reinterpret_cast<NewtonWorldRayPrefilterCallback>(CommonRayPrefilterCallback), &info[0], maxContactCount,
                                                     iaThread::getThisThreadID());

        for (int i = 0; i < numberOfContacts; ++i)
        {
            iConvexCastReturnInfo returnInfo;
            returnInfo._contactID = info[i].m_contactID;
            returnInfo._hitBody = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(info[i].m_hitBody));
            returnInfo._normal.set(info[i].m_normal[0], info[i].m_normal[1], info[i].m_normal[2], info[i].m_normal[3]);
            returnInfo._point.set(info[i].m_point[0], info[i].m_point[1], info[i].m_point[2], info[i].m_point[3]);
            returnInfo._penetration = info[i].m_penetration;
            result.push_back(returnInfo);
        }
    }

    void iPhysics::queueContact(iPhysicsMaterialCombo *material, iPhysicsBody *body1, iPhysicsBody *body2)
    {
        Contact contact;
        contact._material = material;
        contact._body1 = body1;
        contact._body2 = body2;

        _mutexBodyContacts.lock();
        _bodyContacts.push_back(contact);
        _mutexBodyContacts.unlock();
    }

    void iPhysics::queueTransformation(iPhysicsBody *body, const iaMatrixd &matrix)
    {
        _mutexBodiesToTransform.lock();
        _bodiesToTransform.push_back(std::pair<iPhysicsBody *, iaMatrixd>(body, matrix));
        _mutexBodiesToTransform.unlock();
    }

    uint64 iPhysics::getDefaultWorldID()
    {
        return _defaultWorldID;
    }

    void iPhysics::destroyBodyAsync(iPhysicsBody *body)
    {
        con_assert(body != nullptr, "zero pointer");

        if (body != nullptr)
        {
            _mutexBodiesToDelete.lock();
            _bodiesToDelete.push_back(body);
            _mutexBodiesToDelete.unlock();
        }
    }

    void iPhysics::createDefaultWorld()
    {
        iPhysicsWorld *world = createWorld();
        _defaultWorld = world->getNewtonWorld();
        _defaultWorldID = world->getID();

        iPhysicsWorld *shadow = createWorld();
        _shadowWorld = shadow->getNewtonWorld();
        _shadowWorldID = shadow->getID();
    }

    iPhysicsCollision *iPhysics::createBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset)
    {
        return createBox(width, height, depth, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset)
    {
        return createMesh(mesh, faceAttribute, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createSphere(float64 radius, const iaMatrixd &offset)
    {
        return createSphere(radius, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createCone(float64 radius, float64 height, const iaMatrixd &offset)
    {
        return createCone(radius, height, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset)
    {
        return createCapsule(radius0, radius1, height, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset)
    {
        return createCylinder(radius0, radius1, height, offset, _shadowWorldID);
    }

    iPhysicsCollision *iPhysics::createCompound(std::vector<iPhysicsCollision *> &collisions)
    {
        return createCompound(collisions, _shadowWorldID);
    }

    iPhysicsCollisionConfig *iPhysics::createCollisionConfig()
    {
        iPhysicsCollisionConfig *result = new iPhysicsCollisionConfig();

        _collisionsConfigListMutex.lock();
        _collisionConfigs[result->getID()] = result;
        _collisionsConfigListMutex.unlock();

        return result;
    }

    bool iPhysics::isCollisionConfig(uint64 collisionConfigID)
    {
        bool result = false;
        _collisionsConfigListMutex.lock();
        auto iter = _collisionConfigs.find(collisionConfigID);
        if (iter != _collisionConfigs.end())
        {
            result = true;
        }
        _collisionsConfigListMutex.unlock();

        return result;
    }

    iPhysicsCollisionConfig *iPhysics::getCollisionConfig(uint64 collisionConfigID)
    {
        iPhysicsCollisionConfig *result = nullptr;

        _collisionsConfigListMutex.lock();
        auto iter = _collisionConfigs.find(collisionConfigID);
        if (iter != _collisionConfigs.end())
        {
            result = (*iter).second;
        }
        _collisionsConfigListMutex.unlock();

        return result;
    }

    void iPhysics::destroyCollisionConfig(uint64 collisionConfigID)
    {
        destroyCollisionConfig(getCollisionConfig(collisionConfigID));
    }

    void iPhysics::releaseCollisionConfig(uint64 collisionConfigID)
    {
        if (!isCollisionConfig(collisionConfigID))
        {
            return;
        }

        iPhysicsCollisionConfig *config = getCollisionConfig(collisionConfigID);
        const uint64 collisionID = config->isFinalized() ? config->getCollisionID() : iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID;

        destroyCollisionConfig(collisionConfigID);
        delete config;

        if (collisionID != iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID)
        {
            releaseSharedCollision(collisionID);
        }
    }

    void iPhysics::destroyCollisionConfig(iPhysicsCollisionConfig *physicsCollisionConfig)
    {
        con_assert(physicsCollisionConfig != nullptr, "zero pointer");

        if (physicsCollisionConfig != nullptr)
        {
            _collisionsConfigListMutex.lock();
            auto iter = _collisionConfigs.find(physicsCollisionConfig->getID());
            if (iter != _collisionConfigs.end())
            {
                _collisionConfigs.erase(iter);
            }
            else
            {
                con_err("collision config id " << physicsCollisionConfig->getID() << " not found");
            }
            _collisionsConfigListMutex.unlock();
        }
    }

    void iPhysics::setAngularDamping(void *newtonBody, const iaVector3d &angularDamp)
    {
        NewtonBodySetAngularDamping(static_cast<const NewtonBody *>(newtonBody), angularDamp.getData());
    }

    void iPhysics::setLinearDamping(void *newtonBody, float64 linearDamp)
    {
        NewtonBodySetLinearDamping(static_cast<const NewtonBody *>(newtonBody), linearDamp);
    }

    void iPhysics::setVelocity(void *newtonBody, const iaVector3d &velocity)
    {
        NewtonBodySetVelocity(static_cast<const NewtonBody *>(newtonBody), velocity.getData());
    }

    void iPhysics::setOmega(void *newtonBody, const iaVector3d &omega)
    {
        NewtonBodySetOmega(static_cast<const NewtonBody *>(newtonBody), omega.getData());
    }

    void iPhysics::getVelocity(void *newtonBody, iaVector3d &velocity)
    {
        NewtonBodyGetVelocity(static_cast<const NewtonBody *>(newtonBody), velocity.getData());
    }

    void iPhysics::setForce(void *newtonBody, const iaVector3d &force)
    {
        NewtonBodySetForce(static_cast<const NewtonBody *>(newtonBody), force.getData());
    }

    void iPhysics::setTorque(void *newtonBody, const iaVector3d &torque)
    {
        NewtonBodySetTorque(static_cast<const NewtonBody *>(newtonBody), torque.getData());
    }

    void iPhysics::getMassMatrix(void *newtonBody, float64 &mass, float64 &Ixx, float64 &Iyy, float64 &Izz)
    {
        NewtonBodyGetMass(static_cast<const NewtonBody *>(newtonBody), &mass, &Ixx, &Iyy, &Izz);
    }

    void *iPhysics::getUserDataFromBody(void *newtonBody)
    {
        void *result = NewtonBodyGetUserData(static_cast<const NewtonBody *>(newtonBody));
        return result;
    }

    void iPhysics::start()
    {
        if (_running)
        {
            return;
        }

        _lastTime = iTimer::getInstance().getTime();
        _running = true;
    }

    void iPhysics::stop()
    {
        _running = false;
    }

    void iPhysics::destroyNewtonCollision(void *collision, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        if (world != nullptr)
        {
            NewtonWaitForUpdateToFinish(world);
            NewtonDestroyCollision(static_cast<const NewtonCollision *>(collision));
        }
    }

    void iPhysics::setCollisionCallback(iPhysicsMaterialCombo *materialCombo)
    {
        NewtonMaterialSetCollisionCallback(static_cast<const NewtonWorld *>(_defaultWorld), materialCombo->getMaterial0(), materialCombo->getMaterial1(), NULL, GenericContactProcess);
        NewtonMaterialSetCallbackUserData(static_cast<const NewtonWorld *>(_defaultWorld), materialCombo->getMaterial0(), materialCombo->getMaterial1(), materialCombo);
    }

    void iPhysics::setSoftness(iPhysicsMaterialCombo *materialCombo, float64 value)
    {
        NewtonMaterialSetDefaultSoftness(static_cast<const NewtonWorld *>(_defaultWorld), materialCombo->getMaterial0(), materialCombo->getMaterial1(), value);
    }

    void iPhysics::setElasticity(iPhysicsMaterialCombo *materialCombo, float64 elasticCoef)
    {
        NewtonMaterialSetDefaultElasticity(static_cast<const NewtonWorld *>(_defaultWorld), materialCombo->getMaterial0(), materialCombo->getMaterial1(), elasticCoef);
    }

    void iPhysics::setFriction(iPhysicsMaterialCombo *materialCombo, float64 staticFriction, float64 kineticFriction)
    {
        con_assert(staticFriction >= 0.0 && staticFriction <= 2.0, "out of range");
        con_assert(kineticFriction >= 0.0 && kineticFriction <= 2.0, "out of range");
        con_assert(kineticFriction <= staticFriction, "out of range");

        NewtonMaterialSetDefaultFriction(static_cast<const NewtonWorld *>(_defaultWorld), materialCombo->getMaterial0(), materialCombo->getMaterial1(), staticFriction, kineticFriction);
    }

    void iPhysics::onUpdateQueues()
    {
        _mutexBodyContacts.lock();
        auto contacts = std::move(_bodyContacts);
        _mutexBodyContacts.unlock();

        for (auto iter : contacts)
        {
            iter._material->contact(iter._body1, iter._body2);
        }

        _mutexBodiesToTransform.lock();
        auto bodiesToTransform = std::move(_bodiesToTransform);
        _mutexBodiesToTransform.unlock();

        for (auto iter : bodiesToTransform)
        {
            iter.first->setTransformNodeMatrix(iter.second);
        }

        _mutexBodiesToDelete.lock();
        auto bodiesToDelete = std::move(_bodiesToDelete);
        _mutexBodiesToDelete.unlock();

        for (auto iter : bodiesToDelete)
        {
            destroyBody(iter);
        }
    }

    void iPhysics::onUpdate()
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        if (!_running ||
            (_bodies.empty() && _collisions.empty()))
        {
            return;
        }

        IGOR_PROFILER_SCOPED(physics);

        onUpdateQueues();

        const uint32 maxUpdateCount = 3;
        const iaTime timeDelta = iaTime::fromSeconds(1.0 / _simulationRate);

        uint32 updateCount = 0;
        iaTime currentTime = iTimer::getInstance().getTime();

        while ((_lastTime + timeDelta < currentTime) &&
               (updateCount < maxUpdateCount))
        {
            NewtonUpdateAsync(static_cast<const NewtonWorld *>(_defaultWorld), timeDelta.getSeconds());
            _lastTime += timeDelta;
            updateCount++;
        };
    }

    void iPhysics::setSimulationRate(float64 simulationRate)
    {
        _simulationRate = simulationRate;
    }

    float64 iPhysics::getSimulationRate()
    {
        return _simulationRate;
    }

    iPhysicsMaterial *iPhysics::createMaterial(const iaString &name)
    {
        iPhysicsMaterial *result = nullptr;
        result = new iPhysicsMaterial(NewtonMaterialCreateGroupID(static_cast<const NewtonWorld *>(_defaultWorld)));
        result->setName(name);

        _materialListMutex.lock();
        _materials[result->getID()] = result;
        _materialListMutex.unlock();

        return result;
    }

    int64 iPhysics::getMaterialID(const iaString &name)
    {
        int64 result = iPhysicsMaterial::INVALID_PHYSICSMATERIAL_ID;

        _materialListMutex.lock();
        auto iter = _materials.begin();
        while (iter != _materials.end())
        {
            if ((*iter).second->getName() == name)
            {
                result = (*iter).first;
                break;
            }
            iter++;
        }
        _materialListMutex.unlock();

        return result;
    }

    iPhysicsMaterial *iPhysics::getMaterial(int64 id)
    {
        iPhysicsMaterial *result = nullptr;

        _materialListMutex.lock();
        auto iter = _materials.find(id);
        if (iter != _materials.end())
        {
            result = (*iter).second;
        }
        _materialListMutex.unlock();

        if (result == nullptr)
        {
            con_err("material id " << id << " not found");
        }

        return result;
    }

    iPhysicsMaterial *iPhysics::getDefaultShader()
    {
        return getMaterial(_defaultMaterialID);
    }

    int64 iPhysics::getDefaultMaterialID()
    {
        return _defaultMaterialID;
    }

    void iPhysics::destroyMaterials()
    {
        destroyDefaultMaterial();

        _materialListMutex.lock();
        for (auto materialIter : _materials)
        {
            delete materialIter.second;
        }
        _materials.clear();
        _materialListMutex.unlock();
    }

    void iPhysics::destroyDefaultMaterial()
    {
        _materialListMutex.lock();
        auto materialIter = _materials.find(_defaultMaterialID);
        if (materialIter != _materials.end())
        {
            delete _materials[_defaultMaterialID];
            _materials.erase(materialIter);
        }
        _materialListMutex.unlock();
    }

    void iPhysics::createDefaultMaterial()
    {
        iPhysicsMaterial *defaultMaterial = nullptr;
        defaultMaterial = new iPhysicsMaterial(NewtonMaterialGetDefaultGroupID(static_cast<const NewtonWorld *>(_defaultWorld)));
        defaultMaterial->setName("default");
        _defaultMaterialID = defaultMaterial->getID();

        _materialListMutex.lock();
        _materials[_defaultMaterialID] = defaultMaterial;
        _materialListMutex.unlock();
    }

    iPhysicsBody *iPhysics::createKinematicBody(iPhysicsCollision *collisionVolume)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        con_assert(collisionVolume != nullptr, "zero pointer");

        iPhysicsBody *result = nullptr;
        iaMatrixd matrix;

        if (collisionVolume != nullptr &&
            collisionVolume->_collision != nullptr)
        {
            NewtonWaitForUpdateToFinish(static_cast<const NewtonWorld *>(_defaultWorld));
            NewtonBody *newtonBody = NewtonCreateKinematicBody(static_cast<const NewtonWorld *>(_defaultWorld), static_cast<const NewtonCollision *>(collisionVolume->_collision), matrix.getData());

            NewtonBodySetDestructorCallback(newtonBody, reinterpret_cast<NewtonBodyDestructor>(PhysicsNodeDestructor));
            NewtonBodySetTransformCallback(newtonBody, reinterpret_cast<NewtonSetTransform>(PhysicsNodeSetTransformation));
            NewtonBodySetForceAndTorqueCallback(newtonBody, reinterpret_cast<NewtonApplyForceAndTorque>(PhysicsApplyForceAndTorque));

            result = new iPhysicsBody(newtonBody);
            result->setKinematic(true);

            _bodyListMutex.lock();
            _bodies[result->getID()] = result;
            _bodyListMutex.unlock();
        }
        else
        {
            con_err("can't create body without collision");
        }

        return result;
    }

    iPhysicsBody *iPhysics::createBody(iPhysicsCollision *collisionVolume)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        con_assert(collisionVolume != nullptr, "zero pointer");
        con_assert(collisionVolume->_collision != nullptr, "zero pointer");

        iPhysicsBody *result = nullptr;
        iaMatrixd matrix;

        if (collisionVolume != nullptr &&
            collisionVolume->_collision != nullptr)
        {
            NewtonWaitForUpdateToFinish(static_cast<const NewtonWorld *>(_defaultWorld));
            NewtonBody *newtonBody = NewtonCreateDynamicBody(static_cast<const NewtonWorld *>(_defaultWorld), static_cast<const NewtonCollision *>(collisionVolume->_collision), matrix.getData());

            // set callbacks
            NewtonBodySetDestructorCallback(newtonBody, reinterpret_cast<NewtonBodyDestructor>(PhysicsNodeDestructor));
            NewtonBodySetTransformCallback(newtonBody, reinterpret_cast<NewtonSetTransform>(PhysicsNodeSetTransformation));
            NewtonBodySetForceAndTorqueCallback(newtonBody, reinterpret_cast<NewtonApplyForceAndTorque>(PhysicsApplyForceAndTorque));

            NewtonBodySetMassMatrix(newtonBody, 0, 0, 0, 0);
            NewtonBodySetMatrix(newtonBody, matrix.getData());

            result = new iPhysicsBody(newtonBody);

            _bodyListMutex.lock();
            _bodies[result->getID()] = result;
            _bodyListMutex.unlock();
        }
        else
        {
            con_err("can't create body without collision");
        }

        return result;
    }

    void iPhysics::setUserJointAddAngularRow(iPhysicsJoint *joint, float64 relativeAngleError, const iaVector3d &pin)
    {
        NewtonUserJointAddAngularRow(static_cast<const NewtonJoint *>(joint->getNewtonJoint()), relativeAngleError, pin.getData());
    }

    void iPhysics::setUserJointSetRowMinimumFriction(iPhysicsJoint *joint, float64 friction)
    {
        NewtonUserJointSetRowMinimumFriction(static_cast<const NewtonJoint *>(joint->getNewtonJoint()), friction);
    }

    void iPhysics::setUserJointSetRowMaximumFriction(iPhysicsJoint *joint, float64 friction)
    {
        NewtonUserJointSetRowMaximumFriction(static_cast<const NewtonJoint *>(joint->getNewtonJoint()), friction);
    }

    iPhysicsJoint *iPhysics::createJoint(iPhysicsBody *body0, iPhysicsBody *body1, int maxDOF)
    {
        iPhysicsJoint *result = nullptr;
        con_assert(body0 != nullptr, "zero pointer");

        if (body0 != nullptr)
        {
            NewtonWaitForUpdateToFinish(static_cast<const NewtonWorld *>(_defaultWorld));

            NewtonJoint *joint = NewtonConstraintCreateUserJoint(static_cast<NewtonWorld *>(_defaultWorld), maxDOF,
                                                                 reinterpret_cast<NewtonUserBilateralCallback>(SubmitConstraints),
                                                                 static_cast<NewtonBody *>(body0->getNewtonBody()),
                                                                 body1 != nullptr ? static_cast<NewtonBody *>(body1->getNewtonBody()) : nullptr);

            result = new iPhysicsJoint(joint, body0->getID(), body1 != nullptr ? body1->getID() : 0);

            _jointListMutex.lock();
            _joints[result->getID()] = result;
            _jointListMutex.unlock();

            NewtonJointSetUserData(joint, result);
        }

        return result;
    }

    iPhysicsJoint *iPhysics::getJoint(uint64 jointID)
    {
        iPhysicsJoint *result = nullptr;

        _jointListMutex.lock();
        auto iter = _joints.find(jointID);

        if (iter != _joints.end())
        {
            result = (*iter).second;
        }
        _jointListMutex.lock();

        return result;
    }

    bool iPhysics::isJoint(uint64 jointID)
    {
        bool result = false;

        _jointListMutex.lock();
        auto iter = _joints.find(jointID);
        if (iter != _joints.end())
        {
            result = true;
        }
        _jointListMutex.lock();

        return result;
    }


    void iPhysics::bindEntity(iPhysicsBody *body, iEntityPtr entity, bool sync)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        con_assert(body != nullptr && entity != nullptr, "zero pointer");

        if (body != nullptr && entity != nullptr && entity->getScene() != nullptr)
        {
            if (sync)
            {
                if (auto transform = entity->getComponent<iTransformComponent>())
                {
                    body->setMatrix(transform->getWorldMatrix());
                }
            }

            body->bindEntity(entity->getScene()->getID(), entity->getID());
            NewtonBodySetUserData(static_cast<const NewtonBody *>(body->_newtonBody), body);
        }
    }

    void iPhysics::setMaterial(iPhysicsBody *body, int64 materialID)
    {
        con_assert(body != nullptr, "zero pointer");

        if (body != nullptr)
        {
            NewtonBodySetMaterialGroupID(static_cast<const NewtonBody *>(body->_newtonBody), materialID);
        }
    }

    bool iPhysics::isBody(uint64 bodyID)
    {
        bool result = false;

        _bodyListMutex.lock();
        auto iter = _bodies.find(bodyID);
        if (iter != _bodies.end())
        {
            result = true;
        }
        _bodyListMutex.unlock();

        return result;
    }

    namespace
    {
        /*! appends the edges of one collision polygon as line segments

        \param userData pointer to the std::vector<iPhysicsDebugLine> receiving the line segments
        \param vertexCount number of vertices of the polygon
        \param faceArray polygon vertices as consecutive x, y, z triples
        \param faceId face attribute of the polygon
        */
        void appendCollisionPolygonEdges(void *const userData, int vertexCount, const dFloat *const faceArray, int faceId)
        {
            if (vertexCount < 2)
            {
                return;
            }

            auto &lines = *static_cast<std::vector<iPhysicsDebugLine> *>(userData);
            for (int i = 0; i < vertexCount; ++i)
            {
                const int j = (i + 1) % vertexCount;
                iPhysicsDebugLine line;
                line._start.set(faceArray[i * 3 + 0], faceArray[i * 3 + 1], faceArray[i * 3 + 2]);
                line._end.set(faceArray[j * 3 + 0], faceArray[j * 3 + 1], faceArray[j * 3 + 2]);
                lines.push_back(line);
            }
        }
    }

    bool iPhysics::getCollisionDebugLines(iPhysicsBodyID bodyID, std::vector<iPhysicsDebugLine> &lines)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        iPhysicsBody *body = getBody(bodyID);
        if (body == nullptr || body->getNewtonBody() == nullptr)
        {
            return false;
        }

        const NewtonBody *newtonBody = static_cast<const NewtonBody *>(body->getNewtonBody());
        const NewtonWorld *world = NewtonBodyGetWorld(newtonBody);
        if (world != nullptr)
        {
            NewtonWaitForUpdateToFinish(world);
        }

        iaMatrixd matrix;
        NewtonBodyGetMatrix(newtonBody, matrix.getData());
        NewtonCollisionForEachPolygonDo(NewtonBodyGetCollision(newtonBody), matrix.getData(), appendCollisionPolygonEdges, &lines);

        return true;
    }

    iPhysicsBody *iPhysics::getBody(uint64 bodyID)
    {
        iPhysicsBody *result = nullptr;
        _bodyListMutex.lock();
        auto iter = _bodies.find(bodyID);

        if (iter != _bodies.end())
        {
            result = (*iter).second;
        }

        _bodyListMutex.unlock();

        return result;
    }

    void iPhysics::destroyBody(uint64 bodyID)
    {
        iPhysicsBody *body = getBody(bodyID);
        if (body != nullptr)
        {
            destroyBody(body);
        }
    }

    void iPhysics::destroyBody(iPhysicsBody *body)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        con_assert(body != nullptr, "zero pointer");

        if (body != nullptr)
        {
            _bodyListMutex.lock();
            auto iter = _bodies.find(body->_id);
            con_assert(iter != _bodies.end(), "corrupt data");
            if (iter != _bodies.end())
            {
                _bodies.erase(iter);
            }
            _bodyListMutex.unlock();

            if (body->_newtonBody != nullptr)
            {
                destroyNewtonBody(body->_newtonBody);
                body->_newtonBody = nullptr;
            }

            delete body;
        }
    }

    void iPhysics::destroyNewtonBody(void *newtonBody)
    {
        NewtonWaitForUpdateToFinish(static_cast<const NewtonWorld *>(_defaultWorld));
        NewtonBodySetUserData(static_cast<const NewtonBody *>(newtonBody), nullptr);
        NewtonDestroyBody(static_cast<const NewtonBody *>(newtonBody));
    }

    void iPhysics::destroyCollision(uint64 collisionID)
    {
        iPhysicsCollision *collision = getCollision(collisionID);

        if (collision != nullptr)
        {
            destroyCollision(collision);
        }
    }

    void iPhysics::destroyCollision(iPhysicsCollision *collision)
    {
        con_assert(collision != nullptr, "zero pointer");

        if (collision != nullptr &&
            collision->_collision != nullptr)
        {
            _collisionsListMutex.lock();
            auto iter = _collisions.find(collision->getID());
            if (iter != _collisions.end())
            {
                if ((*iter).second->_collision != nullptr)
                {
                    destroyNewtonCollision((*iter).second->getCollision(), (*iter).second->getWorldID());
                }

                delete (*iter).second;
                _collisions.erase(iter);
            }
            else
            {
                con_err("can't find collision with id " << collision->getID());
            }
            _collisionsListMutex.unlock();
        }
    }

    iPhysicsCollision *iPhysics::createCompound(std::vector<iPhysicsCollision *> &collisions, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateCompoundCollision(static_cast<const NewtonWorld *>(world), 0);
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        NewtonCompoundCollisionBeginAddRemove(collision);

        for (auto subcollision : collisions)
        {
            NewtonCompoundCollisionAddSubCollision(static_cast<NewtonCollision *>(collision), static_cast<NewtonCollision *>(subcollision->_collision));
        }

        NewtonCompoundCollisionEndAddRemove(collision);

        return result;
    }

    static int64 getPhysicsThreadCountFromConfig()
    {
        int64 minThreads = 1;
        int64 maxThreads = std::thread::hardware_concurrency();

        if (iConfig::getInstance().hasValue("igor.maxPhysicsThreads"))
        {
            const iaString max = iConfig::getInstance().getValue("igor.maxPhysicsThreads");

            if (max != "Max")
            {
                maxThreads = iaString::toInt(max);
            }
        }

        if (iConfig::getInstance().hasValue("igor.minPhysicsThreads"))
        {
            minThreads = iConfig::getInstance().getValueAsInt("igor.minPhysicsThreads");
        }

        return std::max(minThreads, maxThreads);
    }

    iPhysicsWorld *iPhysics::createWorld()
    {
        iPhysicsWorld *result = nullptr;

        _worldListMutex.lock();

        NewtonWorld *world = NewtonCreate();
        // NewtonSetSolverModel(static_cast<const NewtonWorld *>(world), 1);

        int32 numThreads = getPhysicsThreadCountFromConfig();
        NewtonSetThreadsCount(static_cast<const NewtonWorld *>(world), numThreads);

        result = new iPhysicsWorld(world);
        _worlds[result->getID()] = result;

        _worldListMutex.unlock();

        return result;
    }

    iPhysicsWorld *iPhysics::getWorld(uint64 id)
    {
        iPhysicsWorld *result;

        _worldListMutex.lock();
        auto iter = _worlds.find(id);
        if (iter != _worlds.end())
        {
            result = (*iter).second;
        }
        _worldListMutex.unlock();

        return result;
    }

    void iPhysics::destroyWorld(uint64 id)
    {
        destroyWorld(getWorld(id));
    }

    void iPhysics::destroyWorld(iPhysicsWorld *world)
    {
        con_assert(world != nullptr, "zero pointer");

        if (world != nullptr)
        {
            _worldListMutex.lock();
            auto iter = _worlds.find(world->getID());
            if (iter != _worlds.end())
            {
                NewtonWaitForUpdateToFinish(static_cast<const NewtonWorld *>((*iter).second->getNewtonWorld()));
                NewtonDestroy(static_cast<const NewtonWorld *>((*iter).second->getNewtonWorld()));
                delete (*iter).second;
                _worlds.erase(iter);
            }
            else
            {
                con_err("world id " << world->getID() << " not found");
            }
            _worldListMutex.unlock();
        }
    }

    bool iPhysics::isWorld(uint64 id)
    {
        bool result = false;

        _worldListMutex.lock();
        auto iter = _worlds.find(id);
        if (iter != _worlds.end())
        {
            result = true;
        }
        _worldListMutex.unlock();

        return result;
    }

    iPhysicsCollision *iPhysics::createBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateBox(static_cast<const NewtonWorld *>(world), width, height, depth, 0, offset.getData());
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    void CollideCallback(NewtonUserMeshCollisionCollideDesc *const collideDesc, const void *const continueCollisionHandle)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(collideDesc->m_userData);
        handler->collideCallback(collideDesc, continueCollisionHandle);
    }

    float64 RayHitCallback(NewtonUserMeshCollisionRayHitDesc *const rayDesc)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(rayDesc->m_userData);
        return handler->rayHitCallback(rayDesc);
    }

    void DestroyCallback(void *userData)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(userData);
        handler->destroyCallback();
    }

    void GetCollisionInfo(void *const userData, NewtonCollisionInfoRecord *const infoRecord)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(userData);
        handler->getCollisionInfo(infoRecord);
    }

    int AABBOverlapTest(void *userData, const float64 *const box0, const float64 *const box1)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(userData);
        return handler->testOverlapAABB(box0, box1);
    }

    int GetFacesInAABB(void *userData, const float64 *p0, const float64 *p1, const float64 **vertexArray, int *vertexCount, int *vertexStrideInBytes, const int *indexList, int maxIndexCount, const int *userDataList)
    {
        iPhysicsUserMeshCollisionHandler *handler = static_cast<iPhysicsUserMeshCollisionHandler *>(userData);
        return handler->getFacesInAABB(p0, p1, vertexArray, vertexCount, vertexStrideInBytes, indexList, maxIndexCount, userDataList);
    }

    iPhysicsCollision *iPhysics::createUserMeshCollision(const iaVector3d &minBox, const iaVector3d &maxBox, iPhysicsUserMeshCollisionHandler *handler, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateUserMeshCollision(static_cast<const NewtonWorld *>(world), minBox.getData(), maxBox.getData(), handler,
                                                                   CollideCallback, reinterpret_cast<NewtonUserMeshCollisionRayHitCallback>(RayHitCallback), DestroyCallback,
                                                                   GetCollisionInfo, reinterpret_cast<NewtonUserMeshCollisionAABBTest>(AABBOverlapTest), GetFacesInAABB, nullptr, 0);

        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    iPhysicsCollision *iPhysics::createSphere(float64 radius, const iaMatrixd &offset, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateSphere(static_cast<const NewtonWorld *>(world), radius, 0, offset.getData());
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    iPhysicsCollision *iPhysics::createCone(float64 radius, float64 height, const iaMatrixd &offset, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateCone(static_cast<const NewtonWorld *>(world), radius, height, 0, offset.getData());
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    iPhysicsCollision *iPhysics::createCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateCapsule(static_cast<const NewtonWorld *>(world), radius0, radius1, height, 0, offset.getData());
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    iPhysicsCollision *iPhysics::createCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset, uint64 worldID)
    {
        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "invalid world");

        NewtonCollision *collision = NewtonCreateCylinder(static_cast<const NewtonWorld *>(world), radius1, radius0, height, 0, offset.getData());
        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

    uint64 iPhysics::getCollisionCount()
    {
        _collisionsListMutex.lock();
        const uint64 count = _collisions.size();
        _collisionsListMutex.unlock();

        return count;
    }

    static void appendKeyValue(std::string &key, const void *data, size_t size)
    {
        key.append(static_cast<const char *>(data), size);
    }

    static void appendKeyOffset(std::string &key, const iaMatrixd &offset)
    {
        appendKeyValue(key, offset.getData(), sizeof(float64) * 16);
    }

    std::string iPhysics::makeSharedCollisionKey(const iPhysicsCollisionConfig *collisionConfig, uint64 worldID)
    {
        std::string key;
        appendKeyValue(key, &worldID, sizeof(worldID));

        for (const auto &box : collisionConfig->_boxes)
        {
            key += 'b';
            appendKeyValue(key, &box._width, sizeof(box._width));
            appendKeyValue(key, &box._height, sizeof(box._height));
            appendKeyValue(key, &box._depth, sizeof(box._depth));
            appendKeyOffset(key, box._offset);
        }

        for (const auto &sphere : collisionConfig->_spheres)
        {
            key += 's';
            appendKeyValue(key, &sphere._radius, sizeof(sphere._radius));
            appendKeyOffset(key, sphere._offset);
        }

        for (const auto &cone : collisionConfig->_cones)
        {
            key += 'o';
            appendKeyValue(key, &cone._radius, sizeof(cone._radius));
            appendKeyValue(key, &cone._height, sizeof(cone._height));
            appendKeyOffset(key, cone._offset);
        }

        for (const auto &capsule : collisionConfig->_capsules)
        {
            key += 'a';
            appendKeyValue(key, &capsule._radius0, sizeof(capsule._radius0));
            appendKeyValue(key, &capsule._radius1, sizeof(capsule._radius1));
            appendKeyValue(key, &capsule._height, sizeof(capsule._height));
            appendKeyOffset(key, capsule._offset);
        }

        for (const auto &cylinder : collisionConfig->_cylinders)
        {
            key += 'y';
            appendKeyValue(key, &cylinder._radius0, sizeof(cylinder._radius0));
            appendKeyValue(key, &cylinder._radius1, sizeof(cylinder._radius1));
            appendKeyValue(key, &cylinder._height, sizeof(cylinder._height));
            appendKeyOffset(key, cylinder._offset);
        }

        for (const auto &mesh : collisionConfig->_meshs)
        {
            key += 'm';
            const iMesh *meshPtr = mesh._mesh.get();
            appendKeyValue(key, &meshPtr, sizeof(meshPtr));
            appendKeyValue(key, &mesh._faceAttribute, sizeof(mesh._faceAttribute));
            appendKeyOffset(key, mesh._offset);
        }

        return key;
    }

    iPhysicsCollision *iPhysics::acquireSharedCollision(const iPhysicsCollisionConfig *collisionConfig, uint64 worldID)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        con_assert(collisionConfig != nullptr, "zero pointer");

        if (collisionConfig == nullptr)
        {
            return nullptr;
        }

        const std::string key = makeSharedCollisionKey(collisionConfig, worldID);
        auto shared = _sharedCollisions.find(key);
        if (shared != _sharedCollisions.end())
        {
            _sharedCollisionRefs[shared->second].second++;
            return getCollision(shared->second);
        }

        std::vector<iPhysicsCollision *> collisions;

        for (auto box : collisionConfig->_boxes)
        {
            collisions.push_back(createBox(box._width, box._height, box._depth, box._offset, worldID));
        }

        for (auto sphere : collisionConfig->_spheres)
        {
            collisions.push_back(createSphere(sphere._radius, sphere._offset, worldID));
        }

        for (auto cone : collisionConfig->_cones)
        {
            collisions.push_back(createCone(cone._radius, cone._height, cone._offset, worldID));
        }

        for (auto capsule : collisionConfig->_capsules)
        {
            collisions.push_back(createCapsule(capsule._radius0, capsule._radius1, capsule._height, capsule._offset, worldID));
        }

        for (auto cylinder : collisionConfig->_cylinders)
        {
            collisions.push_back(createCylinder(cylinder._radius0, cylinder._radius1, cylinder._height, cylinder._offset, worldID));
        }

        for (auto mesh : collisionConfig->_meshs)
        {
            iPhysicsCollision *collision = createMesh(mesh._mesh, mesh._faceAttribute, mesh._offset, worldID);
            if (collision != nullptr)
            {
                collisions.push_back(collision);
            }
        }

        if (collisions.empty())
        {
            con_err("no collision objects defined");
            return nullptr;
        }

        iPhysicsCollision *result = collisions[0];
        if (collisions.size() > 1)
        {
            result = createCompound(collisions, worldID);

            for (auto subCollision : collisions)
            {
                destroyCollision(subCollision);
            }
        }

        _sharedCollisions[key] = result->getID();
        _sharedCollisionRefs[result->getID()] = std::make_pair(key, 1u);

        for (const auto &mesh : collisionConfig->_meshs)
        {
            _sharedCollisionMeshes[result->getID()].push_back(mesh._mesh);
        }

        return result;
    }

    void iPhysics::releaseSharedCollision(uint64 collisionID)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        auto ref = _sharedCollisionRefs.find(collisionID);
        if (ref == _sharedCollisionRefs.end())
        {
            return;
        }

        if (ref->second.second > 1)
        {
            ref->second.second--;
            return;
        }

        _sharedCollisions.erase(ref->second.first);
        _sharedCollisionRefs.erase(ref);
        _sharedCollisionMeshes.erase(collisionID);

        destroyCollision(collisionID);
    }

    iPhysicsCollision *iPhysics::getCollision(uint64 collisionID)
    {
        iPhysicsCollision *result;
        _collisionsListMutex.lock();
        auto iter = _collisions.find(collisionID);
        if (iter != _collisions.end())
        {
            result = (*iter).second;
        }
        _collisionsListMutex.unlock();

        return result;
    }

    void iPhysics::updateMatrix(void *newtonBody, const iaMatrixd &matrix)
    {
        std::lock_guard<std::recursive_mutex> queryLock(_queryMutex);

        NewtonBodySetMatrix(static_cast<const NewtonBody *>(newtonBody), matrix.getData());
    }

    void iPhysics::getMatrix(void *newtonBody, iaMatrixd &matrix)
    {
        NewtonBodyGetMatrix(static_cast<const NewtonBody *>(newtonBody), matrix.getData());
    }

    void iPhysics::setMassMatrix(void *newtonBody, float64 mass, float64 Ixx, float64 Iyy, float64 Izz)
    {
        if (mass >= IGOR_GRAM)
        {
            NewtonBodySetMassMatrix(static_cast<const NewtonBody *>(newtonBody), mass, Ixx, Iyy, Izz);
        }
        else
        {
            NewtonBodySetMassMatrix(static_cast<const NewtonBody *>(newtonBody), 0, 0, 0, 0);
        }
    }

    iPhysicsCollision *iPhysics::createMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset, uint64 worldID)
    {
        con_assert(mesh != nullptr, "zero pointer");

        const NewtonWorld *world = static_cast<const NewtonWorld *>(getWorld(worldID)->getNewtonWorld());
        con_assert(world != nullptr, "zero pointer");

        mesh->retainRawData();
        con_assert(mesh->hasRawData() != 0, "empty mesh");

        NewtonWorldCriticalSectionLock(world, iaThread::getThisThreadID());
        NewtonCollision *collision = NewtonCreateTreeCollision(static_cast<const NewtonWorld *>(world), 0);
        NewtonTreeCollisionBeginBuild(collision);

        float64 temp[9];

        void *indexData;
        uint32 indexDataSize;
        void *vertexData;
        uint32 vertexDataSize;

        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);

        const uint32 indexCount = mesh->getIndexCount();
        const uint32 vertexFloatCount = mesh->getLayout().getStride() / sizeof(float32); // TODO this relies on only float32 types being used which is fine for now but maybe become an issue in the future
        uint32 vertexIndex = 0;

        for (int i = 0; i < indexCount; i += 3)
        {
            vertexIndex = (static_cast<uint32 *>(indexData)[i + 0] * vertexFloatCount);
            temp[0] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[1] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[2] = static_cast<float32 *>(vertexData)[vertexIndex++];

            vertexIndex = (static_cast<uint32 *>(indexData)[i + 1] * vertexFloatCount);
            temp[3] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[4] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[5] = static_cast<float32 *>(vertexData)[vertexIndex++];

            vertexIndex = (static_cast<uint32 *>(indexData)[i + 2] * vertexFloatCount);
            temp[6] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[7] = static_cast<float32 *>(vertexData)[vertexIndex++];
            temp[8] = static_cast<float32 *>(vertexData)[vertexIndex++];

            NewtonTreeCollisionAddFace(collision, 3, temp, sizeof(float64) * 3, faceAttribute);
        }

        NewtonTreeCollisionEndBuild(collision, 1);

        iPhysicsCollision *result = new iPhysicsCollision(collision, worldID);
        NewtonCollisionSetUserID(static_cast<const NewtonCollision *>(collision), result->getID());
        NewtonCollisionSetUserData(static_cast<const NewtonCollision *>(collision), static_cast<void *const>(result));

        NewtonWorldCriticalSectionUnlock(world);

        _collisionsListMutex.lock();
        _collisions[result->getID()] = result;
        _collisionsListMutex.unlock();

        return result;
    }

} // namespace igor