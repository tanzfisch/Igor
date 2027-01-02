// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/physics/iPhysicsCollisionConfig.h>

#include <igor/physics/iPhysics.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{
    iaIDGenerator64 iPhysicsCollisionConfig::_idGenerator;

    iPhysicsCollisionConfig::iPhysicsCollisionConfig()
    {
        _id = _idGenerator.getNextID();
    }

    iPhysicsCollisionConfig::iPhysicsCollisionConfig(const iPhysicsCollisionConfig *physicsCollisionConfig)
    {
        _id = _idGenerator.getNextID();
        set(physicsCollisionConfig);
    }

    void iPhysicsCollisionConfig::set(const iPhysicsCollisionConfig *physicsCollisionConfig)
    {
        con_assert_sticky(physicsCollisionConfig != nullptr, "zero pointer");

        _boxes = physicsCollisionConfig->_boxes;
        _spheres = physicsCollisionConfig->_spheres;
        _cones = physicsCollisionConfig->_cones;
        _capsules = physicsCollisionConfig->_capsules;
        _cylinders = physicsCollisionConfig->_cylinders;
        _meshs = physicsCollisionConfig->_meshs;
    }

    uint64 iPhysicsCollisionConfig::getID()
    {
        return _id;
    }

    bool iPhysicsCollisionConfig::isFinalized()
    {
        return _finalized;
    }

    void iPhysicsCollisionConfig::addBox(float32 width, float32 height, float32 depth, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        Box box;
        box._depth = depth;
        box._height = height;
        box._offset = offset;
        box._width = width;
        _boxes.push_back(box);
    }

    void iPhysicsCollisionConfig::addSphere(float32 radius, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        Sphere sphere;
        sphere._offset = offset;
        sphere._radius = radius;
        _spheres.push_back(sphere);
    }

    void iPhysicsCollisionConfig::addCone(float32 radius, float32 height, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        Cone cone;
        cone._height = height;
        cone._offset = offset;
        cone._radius = radius;
        _cones.push_back(cone);
    }

    void iPhysicsCollisionConfig::addCapsule(float32 radius0, float32 radius1, float32 height, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        Capsule capsule;
        capsule._height = height;
        capsule._offset = offset;
        capsule._radius0 = radius0;
        capsule._radius1 = radius1;
        _capsules.push_back(capsule);
    }

    void iPhysicsCollisionConfig::addCylinder(float32 radius0, float32 radius1, float32 height, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        Cylinder cylinder;
        cylinder._height = height;
        cylinder._offset = offset;
        cylinder._radius0 = radius0;
        cylinder._radius1 = radius1;
        _cylinders.push_back(cylinder);
    }

    void iPhysicsCollisionConfig::addMesh(iMeshPtr mesh, int64 faceAttribute, const iaMatrixd &offset)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        if (!mesh->retainRawData())
        {
            con_err("no mesh data");
            return;
        }

        Mesh newMesh;
        newMesh._offset = offset;
        newMesh._faceAttribute = faceAttribute;
        newMesh._mesh = mesh;
        _meshs.push_back(newMesh);
    }

    void iPhysicsCollisionConfig::finalize(uint64 worldID)
    {
        if (_finalized)
        {
            con_err("finalized already");
            return;
        }

        iPhysicsCollision *resultingCollision = iPhysics::getInstance().acquireSharedCollision(this, worldID);
        if (resultingCollision != nullptr)
        {
            _collisionID = resultingCollision->getID();
        }

        _finalized = true;
    }

    uint64 iPhysicsCollisionConfig::getCollisionID()
    {
        return _collisionID;
    }

}; // namespace igor
