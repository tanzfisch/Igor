// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/physics/iPhysicsQuery.h>

#include <igor/entities/systems/iPhysicsSystem.h>

namespace igor
{

    iPhysicsCastShape iPhysicsCastShape::createSphere(float64 radius)
    {
        iPhysicsCastShape shape;
        shape._type = iPhysicsCastShapeType::Sphere;
        shape._dimensions = iaVector3d(radius, 0.0, 0.0);
        return shape;
    }

    iPhysicsCastShape iPhysicsCastShape::createCapsule(float64 radius, float64 height)
    {
        iPhysicsCastShape shape;
        shape._type = iPhysicsCastShapeType::Capsule;
        shape._dimensions = iaVector3d(radius, height, 0.0);
        return shape;
    }

    iPhysicsCastShape iPhysicsCastShape::createBox(const iaVector3d &size)
    {
        iPhysicsCastShape shape;
        shape._type = iPhysicsCastShapeType::Box;
        shape._dimensions = size;
        return shape;
    }

    bool iPhysicsSystem::raycast(const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit, const iPhysicsQueryFilter &filter) const
    {
        return false;
    }

    std::vector<iPhysicsHit> iPhysicsSystem::raycastAll(const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter) const
    {
        return std::vector<iPhysicsHit>();
    }

    bool iPhysicsSystem::shapeCast(const iPhysicsCastShape &shape, const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit, const iPhysicsQueryFilter &filter) const
    {
        return false;
    }
}
