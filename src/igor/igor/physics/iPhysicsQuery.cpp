// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/physics/iPhysicsQuery.h>

#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsBody.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/systems/iPhysicsSystem.h>

#include <dgNewton/Newton.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    namespace
    {
        struct QueryContext
        {
            iEntitySceneID _sceneID = iEntitySceneID::getInvalid();
            const iPhysicsQueryFilter *_filter = nullptr;
            iaVector3d _from;
            iaVector3d _to;
            bool _all = false;
            bool _found = false;
            iPhysicsHit _hit;
            std::vector<iPhysicsHit> _hits;
            std::vector<const NewtonBody *> _separatedBodies;
        };

        struct CollisionGuard
        {
            NewtonCollision *_collision = nullptr;

            ~CollisionGuard()
            {
                if (_collision != nullptr)
                {
                    NewtonDestroyCollision(_collision);
                }
            }
        };

        bool isFinite(const iaVector3d &v)
        {
            return std::isfinite(v._x) && std::isfinite(v._y) && std::isfinite(v._z);
        }

        bool isPositive(float64 v)
        {
            return std::isfinite(v) && v > 0.0;
        }

        iPhysicsBody *acceptedBody(const QueryContext &context, const NewtonBody *newtonBody)
        {
            if (newtonBody == nullptr)
            {
                return nullptr;
            }

            if (std::find(context._separatedBodies.begin(), context._separatedBodies.end(), newtonBody) != context._separatedBodies.end())
            {
                return nullptr;
            }

            iPhysicsBody *body = static_cast<iPhysicsBody *>(NewtonBodyGetUserData(newtonBody));
            if (body == nullptr || body->getEntitySceneID() != context._sceneID || !body->getEntityID().isValid())
            {
                return nullptr;
            }

            const iEntityID &id = body->getEntityID();
            const iPhysicsQueryFilter &filter = *context._filter;
            if (std::find(filter._ignoreEntities.begin(), filter._ignoreEntities.end(), id) != filter._ignoreEntities.end())
            {
                return nullptr;
            }

            if (filter._predicate && !filter._predicate(id))
            {
                return nullptr;
            }

            return body;
        }

        unsigned queryPrefilter(const NewtonBody *const body, const NewtonCollision *const collision, void *const userData)
        {
            return acceptedBody(*static_cast<QueryContext *>(userData), body) != nullptr ? 1 : 0;
        }

        iPhysicsHit makeHit(const QueryContext &context, const iPhysicsBody *body, const dFloat *position, const dFloat *normal, float64 fraction, bool initialOverlap = false)
        {
            fraction = std::clamp(fraction, 0.0, 1.0);
            const iaVector3d direction = context._to - context._from;

            iPhysicsHit hit;
            hit._entityID = body->getEntityID();
            hit._position = iaVector3d(position[0], position[1], position[2]);
            hit._normal = iaVector3d(normal[0], normal[1], normal[2]);
            hit._fraction = fraction;
            hit._distance = direction.length() * fraction;

            if (hit._normal.dot(hit._normal) < 1.0e-20)
            {
                hit._normal = direction * -1.0;
            }
            else if (!initialOverlap && hit._normal.dot(direction) > 0.0)
            {
                hit._normal = hit._normal * -1.0;
            }
            hit._normal.normalize();
            return hit;
        }

        dFloat queryRayHit(const NewtonBody *const newtonBody, const NewtonCollision *const shape, const dFloat *const position, const dFloat *const normal, dLong collisionID, void *const userData, dFloat fraction)
        {
            QueryContext &context = *static_cast<QueryContext *>(userData);

            if (fraction >= 0.0 && fraction <= 1.0)
            {
                iPhysicsBody *body = acceptedBody(context, newtonBody);
                if (body != nullptr)
                {
                    const iPhysicsHit hit = makeHit(context, body, position, normal, fraction);
                    if (context._all)
                    {
                        auto iter = std::find_if(context._hits.begin(), context._hits.end(), [&](const iPhysicsHit &other)
                                                 { return other._entityID == hit._entityID; });
                        if (iter == context._hits.end())
                        {
                            context._hits.push_back(hit);
                        }
                        else if (hit._fraction < iter->_fraction)
                        {
                            *iter = hit;
                        }
                    }
                    else
                    {
                        if (!context._found || fraction < context._hit._fraction)
                        {
                            context._hit = hit;
                            context._found = true;
                        }

                        return context._hit._fraction;
                    }
                }
            }

            return (!context._all && context._found) ? context._hit._fraction : 1.0;
        }

        bool selectContact(const QueryContext &context, const NewtonWorldConvexCastReturnInfo *info, int32 count, float64 fraction, iPhysicsHit &hit)
        {
            for (int32 i = count - 1; i >= 0; --i)
            {
                const NewtonBody *newtonBody = info[i].m_hitBody;
                if (newtonBody != nullptr)
                {
                    const iPhysicsBody *body = static_cast<const iPhysicsBody *>(NewtonBodyGetUserData(newtonBody));
                    if (body != nullptr)
                    {
                        hit = makeHit(context, body, info[i].m_point, info[i].m_normal, fraction);
                        return true;
                    }
                }
            }
            return false;
        }
    }

    bool iPhysics::queryRays(const iEntitySceneID &sceneID, const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter, bool all, std::vector<iPhysicsHit> &hits)
    {
        if (!isFinite(from) || !isFinite(to))
        {
            return false;
        }

        const float64 lengthSquared = (to - from).dot(to - from);
        if (!(lengthSquared > 0.0) || !std::isfinite(lengthSquared))
        {
            return false;
        }

        std::lock_guard<std::recursive_mutex> lock(_queryMutex);
        const NewtonWorld *world = static_cast<const NewtonWorld *>(_defaultWorld);
        if (world == nullptr)
        {
            return false;
        }
        NewtonWaitForUpdateToFinish(world);

        QueryContext context;
        context._sceneID = sceneID;
        context._filter = &filter;
        context._from = from;
        context._to = to;
        context._all = all;

        const dFloat p0[4] = {from._x, from._y, from._z, 0.0};
        const dFloat p1[4] = {to._x, to._y, to._z, 0.0};
        NewtonWorldRayCast(world, p0, p1, queryRayHit, &context, queryPrefilter, 0);

        if (all)
        {
            std::stable_sort(context._hits.begin(), context._hits.end(), [](const iPhysicsHit &a, const iPhysicsHit &b)
                             { return a._fraction < b._fraction; });
            hits = std::move(context._hits);
        }
        else if (context._found)
        {
            hits.push_back(context._hit);
        }

        return !hits.empty();
    }

    bool iPhysics::queryShape(const iEntitySceneID &sceneID, const iPhysicsCastShape &shape, const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter, iPhysicsHit &hit)
    {
        if (!isFinite(from) || !isFinite(to) || !isFinite(shape._dimensions))
        {
            return false;
        }

        const iaVector3d &rotationX = shape._rotation._right;
        const iaVector3d &rotationY = shape._rotation._top;
        const iaVector3d &rotationZ = shape._rotation._depth;
        const float64 tolerance = 1.0e-4;
        if (!isFinite(rotationX) || !isFinite(rotationY) || !isFinite(rotationZ) ||
            std::abs(rotationX.dot(rotationX) - 1.0) > tolerance ||
            std::abs(rotationY.dot(rotationY) - 1.0) > tolerance ||
            std::abs(rotationZ.dot(rotationZ) - 1.0) > tolerance ||
            std::abs(rotationX.dot(rotationY)) > tolerance ||
            std::abs(rotationX.dot(rotationZ)) > tolerance ||
            std::abs(rotationY.dot(rotationZ)) > tolerance)
        {
            return false;
        }

        std::lock_guard<std::recursive_mutex> lock(_queryMutex);
        const NewtonWorld *world = static_cast<const NewtonWorld *>(_defaultWorld);
        if (world == nullptr)
        {
            return false;
        }
        NewtonWaitForUpdateToFinish(world);

        CollisionGuard collision;
        const iaVector3d &d = shape._dimensions;
        switch (shape._type)
        {
        case iPhysicsCastShapeType::Sphere:
            if (isPositive(d._x))
            {
                collision._collision = NewtonCreateSphere(world, d._x, 0, nullptr);
            }
            break;

        case iPhysicsCastShapeType::Capsule:
            if (isPositive(d._x) && isPositive(d._y) && d._y >= 2.0 * d._x)
            {
                iaMatrixd upright;
                upright._right = iaVector3d(0.0, 1.0, 0.0);
                upright._top = iaVector3d(-1.0, 0.0, 0.0);
                upright._depth = iaVector3d(0.0, 0.0, 1.0);
                if (d._y > 2.0 * d._x)
                {
                    collision._collision = NewtonCreateCapsule(world, d._x, d._x, d._y - 2.0 * d._x, 0, upright.getData());
                }
                else
                {
                    collision._collision = NewtonCreateSphere(world, d._x, 0, nullptr);
                }
            }
            break;

        case iPhysicsCastShapeType::Box:
            if (isPositive(d._x) && isPositive(d._y) && isPositive(d._z))
            {
                collision._collision = NewtonCreateBox(world, d._x, d._y, d._z, 0, nullptr);
            }
            break;
        }

        if (collision._collision == nullptr)
        {
            return false;
        }

        iaMatrixd matrix;
        matrix._right = rotationX;
        matrix._top = rotationY;
        matrix._depth = rotationZ;
        matrix._pos = from;

        QueryContext context;
        context._sceneID = sceneID;
        context._filter = &filter;
        context._from = from;
        context._to = to;

        const int32 maxContacts = 32;
        NewtonWorldConvexCastReturnInfo info[maxContacts] = {};

        int32 count = NewtonWorldCollide(world, matrix.getData(), collision._collision, &context, queryPrefilter, info, maxContacts, 0);
        const iaVector3d movement = to - from;
        for (int32 i = 0; i < count; ++i)
        {
            const NewtonBody *newtonBody = info[i].m_hitBody;
            if (newtonBody == nullptr)
            {
                continue;
            }

            const iPhysicsBody *body = static_cast<const iPhysicsBody *>(NewtonBodyGetUserData(newtonBody));
            if (body == nullptr)
            {
                continue;
            }

            const iaVector3d normal(info[i].m_normal[0], info[i].m_normal[1], info[i].m_normal[2]);
            const bool movingAway = movement.length() > 0.0 && normal.dot(normal) > 1.0e-20 && movement.dot(normal) >= -1.0e-9;
            if (!movingAway)
            {
                hit = makeHit(context, body, info[i].m_point, info[i].m_normal, 0.0, true);
                return true;
            }

            if (std::find(context._separatedBodies.begin(), context._separatedBodies.end(), newtonBody) == context._separatedBodies.end())
            {
                context._separatedBodies.push_back(newtonBody);
            }
        }

        if ((to - from).length() <= 0.0 || !isFinite(to - from))
        {
            return false;
        }

        const dFloat target[4] = {to._x, to._y, to._z, 0.0};
        dFloat fraction = 1.0;
        count = NewtonWorldConvexCast(world, matrix.getData(), target, collision._collision, &fraction, &context, queryPrefilter, info, maxContacts, 0);
        if (count > 0 && fraction >= 0.0 && fraction <= 1.0)
        {
            return selectContact(context, info, count, fraction, hit);
        }

        return false;
    }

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
        if (getScene() == nullptr || !iPhysics::isInstantiated())
        {
            return false;
        }

        std::vector<iPhysicsHit> hits;
        if (iPhysics::getInstance().queryRays(getScene()->getID(), from, to, filter, false, hits))
        {
            hit = hits.front();
            return true;
        }
        return false;
    }

    std::vector<iPhysicsHit> iPhysicsSystem::raycastAll(const iaVector3d &from, const iaVector3d &to, const iPhysicsQueryFilter &filter) const
    {
        std::vector<iPhysicsHit> hits;
        if (getScene() != nullptr && iPhysics::isInstantiated())
        {
            iPhysics::getInstance().queryRays(getScene()->getID(), from, to, filter, true, hits);
        }
        return hits;
    }

    bool iPhysicsSystem::shapeCast(const iPhysicsCastShape &shape, const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit, const iPhysicsQueryFilter &filter) const
    {
        if (getScene() == nullptr || !iPhysics::isInstantiated())
        {
            return false;
        }
        return iPhysics::getInstance().queryShape(getScene()->getID(), shape, from, to, filter, hit);
    }
}
