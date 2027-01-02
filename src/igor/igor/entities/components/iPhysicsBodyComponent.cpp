// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iPhysicsBodyComponent.h>

#include <igor/physics/iPhysics.h>
#include <igor/threading/iTaskManager.h>

#include <iaux/math/iaQuaternion.h>

#include <cmath>
#include <igor/threading/tasks/iTaskPrepareCollision.h>

namespace igor
{
    iPhysicsBodyComponent::~iPhysicsBodyComponent()
    {
        destroyPhysicsResources();
        if (_applyForceAndTorqueDelegate != nullptr)
        {
            delete _applyForceAndTorqueDelegate;
            _applyForceAndTorqueDelegate = nullptr;
        }
    }

    iEntityComponentPtr iPhysicsBodyComponent::createInstance()
    {
        return new iPhysicsBodyComponent();
    }

    const iaString &iPhysicsBodyComponent::getTypeName()
    {
        static const iaString name("igor_physics_body_component");
        return name;
    }

    const iaString &iPhysicsBodyComponent::getDisplayName()
    {
        static const iaString name("Physics Body");
        return name;
    }

    const iaString &iPhysicsBodyComponent::getCategory()
    {
        static const iaString category("Physics");
        return category;
    }

    iEntityComponentPtr iPhysicsBodyComponent::getCopy()
    {
        auto copy = new iPhysicsBodyComponent();
        copy->_mass = _mass;
        copy->_kinematic = _kinematic;
        copy->_materialID = _materialID;
        copy->_linearDamping = _linearDamping;
        copy->_angularDamping = _angularDamping;
        copy->_force = _force;
        copy->_torque = _torque;
        copy->_userData = _userData;
        if (_applyForceAndTorqueDelegate != nullptr)
        {
            copy->_applyForceAndTorqueDelegate = new iApplyForceAndTorqueDelegate(*_applyForceAndTorqueDelegate);
        }
        for (const auto &shape : _shapes)
        {
            switch (shape._type)
            {
            case iPhysicsShapeType::Box:
                copy->addBox(shape._dimensions._x, shape._dimensions._y, shape._dimensions._z, shape._offset);
                break;
            case iPhysicsShapeType::Sphere:
                copy->addSphere(shape._dimensions._x, shape._offset);
                break;
            case iPhysicsShapeType::Cone:
                copy->addCone(shape._dimensions._x, shape._dimensions._y, shape._offset);
                break;
            case iPhysicsShapeType::Capsule:
                copy->addCapsule(shape._dimensions._x, shape._dimensions._y, shape._dimensions._z, shape._offset);
                break;
            case iPhysicsShapeType::Cylinder:
                copy->addCylinder(shape._dimensions._x, shape._dimensions._y, shape._dimensions._z, shape._offset);
                break;
            case iPhysicsShapeType::Mesh:
                break;
            }
        }
        return copy;
    }

    iPhysicsCollisionConfig *iPhysicsBodyComponent::ensureCollisionConfig()
    {
        if (!iPhysics::isInstantiated())
        {
            return nullptr;
        }

        if (_collisionConfigID == iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID)
        {
            _collisionConfigID = iPhysics::getInstance().createCollisionConfig()->getID();
        }

        return iPhysics::getInstance().getCollisionConfig(_collisionConfigID);
    }

    void iPhysicsBodyComponent::destroyPhysicsResources()
    {
        if (_prepareCollisionTask != iTask::INVALID_TASK_ID && iTaskManager::isInstantiated())
        {
            iTaskManager::getInstance().unregisterTaskFinishedDelegate(iTaskFinishedDelegate(this, &iPhysicsBodyComponent::onTaskFinished));
            _prepareCollisionTask = iTask::INVALID_TASK_ID;
        }

        if (iPhysics::isInstantiated())
        {
            if (_collisionConfigID != iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID &&
                iPhysics::getInstance().isCollisionConfig(_collisionConfigID))
            {
                iPhysicsCollisionConfig *config = iPhysics::getInstance().getCollisionConfig(_collisionConfigID);
                if (_sharedCollisionID == iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID && config->isFinalized())
                {
                    _sharedCollisionID = config->getCollisionID();
                }

                iPhysics::getInstance().destroyCollisionConfig(_collisionConfigID);
            }

            if (_sharedCollisionID != iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID)
            {
                iPhysics::getInstance().releaseSharedCollision(_sharedCollisionID);
            }

            if (_bodyID != iPhysicsBody::INVALID_PHYSICSBODY_ID &&
                iPhysics::getInstance().isBody(_bodyID))
            {
                iPhysics::getInstance().destroyBody(_bodyID);
            }
        }

        _collisionConfigID = iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID;
        _sharedCollisionID = iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID;
        _bodyID = iPhysicsBody::INVALID_PHYSICSBODY_ID;
        _initialized = false;
    }

    void iPhysicsBodyComponent::onDeactivate(iEntityPtr entity)
    {
        destroyPhysicsResources();
    }

    void iPhysicsBodyComponent::addBox(float64 width, float64 height, float64 depth, const iaMatrixd &offset)
    {
        _shapes.push_back({iPhysicsShapeType::Box, iaVector3d(width, height, depth), 0, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addBox(static_cast<float32>(width), static_cast<float32>(height), static_cast<float32>(depth), offset);
        }
        increaseVersion();
    }

    void iPhysicsBodyComponent::addSphere(float64 radius, const iaMatrixd &offset)
    {
        _shapes.push_back({iPhysicsShapeType::Sphere, iaVector3d(radius, 0.0, 0.0), 0, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addSphere(static_cast<float32>(radius), offset);
        }
        increaseVersion();
    }

    void iPhysicsBodyComponent::addCone(float64 radius, float64 height, const iaMatrixd &offset)
    {
        _shapes.push_back({iPhysicsShapeType::Cone, iaVector3d(radius, height, 0.0), 0, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addCone(static_cast<float32>(radius), static_cast<float32>(height), offset);
        }
        increaseVersion();
    }

    void iPhysicsBodyComponent::addCapsule(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset)
    {
        _shapes.push_back({iPhysicsShapeType::Capsule, iaVector3d(radius0, radius1, height), 0, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addCapsule(static_cast<float32>(radius0), static_cast<float32>(radius1), static_cast<float32>(height), offset);
        }
        increaseVersion();
    }

    void iPhysicsBodyComponent::addCylinder(float64 radius0, float64 radius1, float64 height, const iaMatrixd &offset)
    {
        _shapes.push_back({iPhysicsShapeType::Cylinder, iaVector3d(radius0, radius1, height), 0, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addCylinder(static_cast<float32>(radius0), static_cast<float32>(radius1), static_cast<float32>(height), offset);
        }
        increaseVersion();
    }

    void iPhysicsBodyComponent::addMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset)
    {
        if (mesh != nullptr)
        {
            mesh->retainRawData();
        }

        _shapes.push_back({iPhysicsShapeType::Mesh, iaVector3d(), faceAttribute, offset});
        if (auto config = ensureCollisionConfig())
        {
            config->addMesh(mesh, faceAttribute, offset);
        }
        increaseVersion();
    }

    const std::vector<iPhysicsShapeDescriptor> &iPhysicsBodyComponent::getShapes() const
    {
        return _shapes;
    }

    void iPhysicsBodyComponent::finalizeCollision(bool asynchronous)
    {
        if (!iPhysics::isInstantiated())
        {
            return;
        }

        auto config = ensureCollisionConfig();
        if (config == nullptr)
        {
            return;
        }

        if (asynchronous && iTaskManager::isInstantiated())
        {
            iTaskManager::getInstance().registerTaskFinishedDelegate(iTaskFinishedDelegate(this, &iPhysicsBodyComponent::onTaskFinished));
            _prepareCollisionTask = iTaskManager::getInstance().addTask(new iTaskPrepareCollision(_collisionConfigID));
        }
        else
        {
            config->finalize(iPhysics::getInstance().getDefaultWorldID());
        }
    }

    void iPhysicsBodyComponent::onTaskFinished(iTaskID taskID)
    {
        if (_prepareCollisionTask != taskID)
        {
            return;
        }

        if (iTaskManager::isInstantiated())
        {
            iTaskManager::getInstance().unregisterTaskFinishedDelegate(iTaskFinishedDelegate(this, &iPhysicsBodyComponent::onTaskFinished));
        }
        _prepareCollisionTask = iTask::INVALID_TASK_ID;
    }

    bool iPhysicsBodyComponent::initPhysicsBody(iEntityPtr entity, const iaMatrixd &worldMatrix)
    {
        if (_initialized || !iPhysics::isInstantiated())
        {
            return _initialized;
        }

        if (_collisionConfigID == iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID)
        {
            return false;
        }

        iPhysicsCollisionConfig *config = iPhysics::getInstance().getCollisionConfig(_collisionConfigID);
        if (config == nullptr || !config->isFinalized())
        {
            return false;
        }

        _sharedCollisionID = config->getCollisionID();
        iPhysicsCollision *collision = iPhysics::getInstance().getCollision(_sharedCollisionID);
        iPhysicsBody *body = _kinematic ? iPhysics::getInstance().createKinematicBody(collision) : iPhysics::getInstance().createBody(collision);
        if (!_kinematic)
        {
            body->setMass(_mass);
        }
        _kinematicSynced = false;
        body->setMaterial(_materialID);
        body->setUserData(_userData);
        body->setLinearDamping(_linearDamping);
        body->setAngularDamping(_angularDamping);
        body->setForce(_force);
        body->setTorque(_torque);
        body->setMatrix(worldMatrix);

        if (_applyForceAndTorqueDelegate != nullptr)
        {
            body->registerForceAndTorqueDelegate(*_applyForceAndTorqueDelegate);
        }

        iPhysics::getInstance().bindEntity(body, entity, false);
        _bodyID = body->getID();

        iPhysics::getInstance().destroyCollisionConfig(_collisionConfigID);
        _collisionConfigID = iPhysicsCollisionConfig::INVALID_COLLISIONCONFIG_ID;
        _initialized = true;

        return true;
    }

    bool iPhysicsBodyComponent::isInitialized() const
    {
        return _initialized;
    }

    iPhysicsBodyID iPhysicsBodyComponent::getBodyID() const
    {
        return _bodyID;
    }

    void iPhysicsBodyComponent::setKinematic(bool kinematic)
    {
        if (_kinematic == kinematic)
        {
            return;
        }

        _kinematic = kinematic;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                iaMatrixd matrix;
                body->getMatrix(matrix);
                const iEntitySceneID sceneID = body->getEntitySceneID();
                const iEntityID entityID = body->getEntityID();

                iPhysics::getInstance().destroyBody(body);
                iPhysicsCollision *collision = iPhysics::getInstance().getCollision(_sharedCollisionID);
                body = _kinematic ? iPhysics::getInstance().createKinematicBody(collision) : iPhysics::getInstance().createBody(collision);
                if (!_kinematic)
                {
                    body->setMass(_mass);
                }
                body->setMaterial(_materialID);
                body->setUserData(_userData);
                body->setLinearDamping(_linearDamping);
                body->setAngularDamping(_angularDamping);
                body->setMatrix(matrix);
                if (_applyForceAndTorqueDelegate != nullptr)
                {
                    body->registerForceAndTorqueDelegate(*_applyForceAndTorqueDelegate);
                }
                if (getEntity() != nullptr)
                {
                    iPhysics::getInstance().bindEntity(body, getEntity(), false);
                }
                else
                {
                    body->bindEntity(sceneID, entityID);
                }
                _bodyID = body->getID();
                _kinematicSynced = false;
            }
        }
        increaseVersion();
    }

    bool iPhysicsBodyComponent::isKinematic() const
    {
        return _kinematic;
    }

    const iaVector3d &iPhysicsBodyComponent::getKinematicVelocity() const
    {
        return _kinematicVelocity;
    }

    void iPhysicsBodyComponent::syncKinematicBody(const iaMatrixd &worldMatrix, float64 timeStep)
    {
        if (!_kinematic || !_initialized || !iPhysics::isInstantiated())
        {
            return;
        }

        auto body = iPhysics::getInstance().getBody(_bodyID);
        if (body == nullptr)
        {
            return;
        }

        iaVector3d velocity;
        iaVector3d omega;
        if (_kinematicSynced && timeStep > 0.0)
        {
            velocity = (worldMatrix._pos - _kinematicMatrix._pos) / timeStep;

            const iaQuaterniond previous = iaQuaterniond::fromMatrix(_kinematicMatrix);
            const iaQuaterniond current = iaQuaterniond::fromMatrix(worldMatrix);
            iaQuaterniond delta = current * previous.conjugate();
            if (delta._w < 0.0)
            {
                delta = delta * -1.0;
            }
            const iaVector3d axis(delta._x, delta._y, delta._z);
            const float64 sinHalf = axis.length();
            if (sinHalf > 1.0e-9)
            {
                const float64 angle = 2.0 * std::atan2(sinHalf, delta._w);
                omega = axis * (angle / (sinHalf * timeStep));
            }
        }

        body->setMatrix(worldMatrix);
        iPhysics::getInstance().setVelocity(body->getNewtonBody(), velocity);
        iPhysics::getInstance().setOmega(body->getNewtonBody(), omega);
        _kinematicMatrix = worldMatrix;
        _kinematicVelocity = velocity;
        _kinematicSynced = true;
    }

    void iPhysicsBodyComponent::setMass(float64 mass)
    {
        _mass = mass;
        if (_initialized && !_kinematic && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setMass(_mass);
            }
        }
        increaseVersion();
    }

    float64 iPhysicsBodyComponent::getMass() const
    {
        return _mass;
    }

    void iPhysicsBodyComponent::setMaterial(int64 materialID)
    {
        _materialID = materialID;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setMaterial(_materialID);
            }
        }
        increaseVersion();
    }

    int64 iPhysicsBodyComponent::getMaterial() const
    {
        return _materialID;
    }

    void iPhysicsBodyComponent::setUserData(const std::any &userData)
    {
        _userData = userData;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setUserData(_userData);
            }
        }
    }

    std::any iPhysicsBodyComponent::getUserData() const
    {
        return _userData;
    }

    void iPhysicsBodyComponent::setForce(const iaVector3d &force)
    {
        _force = force;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setForce(_force);
            }
        }
    }

    const iaVector3d &iPhysicsBodyComponent::getForce() const
    {
        return _force;
    }

    void iPhysicsBodyComponent::setTorque(const iaVector3d &torque)
    {
        _torque = torque;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setTorque(_torque);
            }
        }
    }

    const iaVector3d &iPhysicsBodyComponent::getTorque() const
    {
        return _torque;
    }

    void iPhysicsBodyComponent::setLinearDamping(float64 damping)
    {
        _linearDamping = damping;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setLinearDamping(_linearDamping);
            }
        }
        increaseVersion();
    }

    float64 iPhysicsBodyComponent::getLinearDamping() const
    {
        return _linearDamping;
    }

    void iPhysicsBodyComponent::setAngularDamping(const iaVector3d &damping)
    {
        _angularDamping = damping;
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->setAngularDamping(_angularDamping);
            }
        }
        increaseVersion();
    }

    const iaVector3d &iPhysicsBodyComponent::getAngularDamping() const
    {
        return _angularDamping;
    }

    iaVector3d iPhysicsBodyComponent::getVelocity() const
    {
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                return body->getVelocity();
            }
        }
        return iaVector3d();
    }

    iaVector3d iPhysicsBodyComponent::getOmega() const
    {
        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                return body->getOmega();
            }
        }
        return iaVector3d();
    }

    void iPhysicsBodyComponent::setForceAndTorqueDelegate(iApplyForceAndTorqueDelegate delegate)
    {
        if (_applyForceAndTorqueDelegate != nullptr)
        {
            delete _applyForceAndTorqueDelegate;
        }
        _applyForceAndTorqueDelegate = new iApplyForceAndTorqueDelegate(delegate);

        if (_initialized && iPhysics::isInstantiated())
        {
            if (auto body = iPhysics::getInstance().getBody(_bodyID))
            {
                body->registerForceAndTorqueDelegate(*_applyForceAndTorqueDelegate);
            }
        }
    }

    void iPhysicsBodyComponent::resetForceAndTorqueDelegate()
    {
        if (_applyForceAndTorqueDelegate != nullptr)
        {
            if (_initialized && iPhysics::isInstantiated())
            {
                if (auto body = iPhysics::getInstance().getBody(_bodyID))
                {
                    body->unregisterForceAndTorqueDelegate(*_applyForceAndTorqueDelegate);
                }
            }
            delete _applyForceAndTorqueDelegate;
            _applyForceAndTorqueDelegate = nullptr;
        }
    }

    std::vector<iaString> iPhysicsBodyComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Mass: ") + iaString::toString(_mass) + " Shapes: " + iaString::toString(_shapes.size()));
        return result;
    }
}
