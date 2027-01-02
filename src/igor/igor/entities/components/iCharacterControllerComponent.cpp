// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iCharacterControllerComponent.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/iEntityScene.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    namespace
    {
        const int32 maxSlideIterations = 4;
        const float64 minMoveDistance = 1.0e-6;

        iaVector3d horizontal(const iaVector3d &v)
        {
            return iaVector3d(v._x, 0.0, v._z);
        }

        iaVector3d projectOnPlane(const iaVector3d &v, const iaVector3d &normal)
        {
            return v - normal * v.dot(normal);
        }
    }

    iEntityComponentPtr iCharacterControllerComponent::createInstance()
    {
        return new iCharacterControllerComponent();
    }

    const iaString &iCharacterControllerComponent::getTypeName()
    {
        static const iaString name("igor_character_controller_component");
        return name;
    }

    const iaString &iCharacterControllerComponent::getDisplayName()
    {
        static const iaString name("Character Controller");
        return name;
    }

    const iaString &iCharacterControllerComponent::getCategory()
    {
        static const iaString category("Physics");
        return category;
    }

    iEntityComponentPtr iCharacterControllerComponent::getCopy()
    {
        auto copy = new iCharacterControllerComponent();
        copy->_radius = _radius;
        copy->_height = _height;
        copy->_maxSlopeAngle = _maxSlopeAngle;
        copy->_stepHeight = _stepHeight;
        copy->_skinWidth = _skinWidth;
        return copy;
    }

    void iCharacterControllerComponent::setRadius(float64 radius)
    {
        if (radius > 0.0)
        {
            _radius = radius;
            _height = std::max(_height, 2.0 * _radius);
            increaseVersion();
        }
    }

    float64 iCharacterControllerComponent::getRadius() const
    {
        return _radius;
    }

    void iCharacterControllerComponent::setHeight(float64 height)
    {
        if (height > 0.0)
        {
            _height = std::max(height, 2.0 * _radius);
            increaseVersion();
        }
    }

    float64 iCharacterControllerComponent::getHeight() const
    {
        return _height;
    }

    void iCharacterControllerComponent::setMaxSlopeAngle(float64 angle)
    {
        _maxSlopeAngle = std::clamp(angle, 0.0, M_PI * 0.5);
        increaseVersion();
    }

    float64 iCharacterControllerComponent::getMaxSlopeAngle() const
    {
        return _maxSlopeAngle;
    }

    void iCharacterControllerComponent::setStepHeight(float64 height)
    {
        _stepHeight = std::max(0.0, height);
        increaseVersion();
    }

    float64 iCharacterControllerComponent::getStepHeight() const
    {
        return _stepHeight;
    }

    void iCharacterControllerComponent::setSkinWidth(float64 skinWidth)
    {
        if (skinWidth > 0.0)
        {
            _skinWidth = skinWidth;
            increaseVersion();
        }
    }

    float64 iCharacterControllerComponent::getSkinWidth() const
    {
        return _skinWidth;
    }

    bool iCharacterControllerComponent::isGrounded() const
    {
        return _grounded;
    }

    const iaVector3d &iCharacterControllerComponent::getGroundNormal() const
    {
        return _groundNormal;
    }

    const iEntityID &iCharacterControllerComponent::getGroundEntity() const
    {
        return _groundEntity;
    }

    const iaVector3d &iCharacterControllerComponent::getGroundPoint() const
    {
        return _groundPoint;
    }

    std::vector<iaString> iCharacterControllerComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Radius: ") + iaString::toString(_radius) + " Height: " + iaString::toString(_height) + (_grounded ? " grounded" : " airborne"));
        return result;
    }

    iaVector3d iCharacterControllerComponent::move(const iaVector3d &displacement)
    {
        iEntityPtr entity = getEntity();
        if (entity == nullptr || entity->getScene() == nullptr)
        {
            return iaVector3d();
        }

        auto transform = entity->getComponent<iTransformComponent>();
        auto physics = entity->getScene()->getSystem<iPhysicsSystem>();
        if (transform == nullptr || physics == nullptr)
        {
            return iaVector3d();
        }

        const iaVector3d up(0.0, 1.0, 0.0);
        const float64 walkableCos = std::cos(_maxSlopeAngle);
        const iPhysicsCastShape shape = iPhysicsCastShape::createCapsule(_radius, std::max(_height, 2.0 * _radius));
        iPhysicsQueryFilter filter;
        filter._ignoreEntities.push_back(entity->getID());

        auto worldPosition = [&]() -> iaVector3d
        {
            if (entity->getParent() == nullptr)
            {
                return transform->getPosition();
            }
            return transform->getWorldPosition();
        };

        auto setWorldPosition = [&](const iaVector3d &position)
        {
            if (auto parent = entity->getParent())
            {
                if (auto parentTransform = parent->getComponent<iTransformComponent>())
                {
                    iaMatrixd inverse = parentTransform->getWorldMatrix();
                    if (inverse.invert())
                    {
                        transform->setPosition(inverse * position);
                        return;
                    }
                }
            }
            transform->setPosition(position);
        };

        auto cast = [&](const iaVector3d &from, const iaVector3d &to, iPhysicsHit &hit) -> bool
        {
            return physics->shapeCast(shape, from, to, hit, filter);
        };

        auto isWalkable = [&](const iaVector3d &normal) -> bool
        {
            return normal._y >= walkableCos - 1.0e-6;
        };

        const iaVector3d startPosition = worldPosition();
        iaVector3d position = startPosition;

        if (_grounded && _hasGroundMatrix && _groundEntity.isValid())
        {
            if (auto ground = entity->getScene()->getEntity(_groundEntity))
            {
                if (auto groundTransform = ground->getComponent<iTransformComponent>())
                {
                    iaMatrixd previousInverse = _groundMatrix;
                    if (previousInverse.invert())
                    {
                        const iaMatrixd delta = groundTransform->getWorldMatrix() * previousInverse;
                        position = delta * position;
                    }
                }
            }
        }

        const bool wasGrounded = _grounded;
        bool grounded = false;
        iaVector3d groundNormal = up;
        iEntityID groundEntity = iEntityID::getInvalid();
        iaVector3d groundPoint;

        auto setGround = [&](const iPhysicsHit &hit)
        {
            grounded = true;
            groundNormal = hit._normal;
            groundEntity = hit._entityID;
            groundPoint = hit._position;
        };

        auto slide = [&](iaVector3d from, iaVector3d motion) -> iaVector3d
        {
            iaVector3d remaining = motion;
            for (int32 iteration = 0; iteration < maxSlideIterations; ++iteration)
            {
                const float64 length = remaining.length();
                if (length < minMoveDistance)
                {
                    break;
                }

                const iaVector3d direction = remaining / length;
                iPhysicsHit hit;
                if (!cast(from, from + remaining + direction * _skinWidth, hit))
                {
                    from += remaining;
                    break;
                }

                const float64 travel = std::max(0.0, std::min(length, hit._distance - _skinWidth));
                from += direction * travel;
                remaining = remaining - direction * travel;

                if (isWalkable(hit._normal))
                {
                    if (remaining._y <= 0.0 || direction._y <= 0.0)
                    {
                        setGround(hit);
                    }
                    remaining = projectOnPlane(remaining, hit._normal);
                }
                else
                {
                    iaVector3d wallNormal = horizontal(hit._normal);
                    if (wallNormal.length() > 1.0e-6)
                    {
                        wallNormal.normalize();
                        const float64 into = remaining.dot(wallNormal);
                        if (into < 0.0)
                        {
                            remaining = remaining - wallNormal * into;
                        }
                    }
                    else
                    {
                        remaining = projectOnPlane(remaining, hit._normal);
                    }
                    if (hit._normal._y > 0.0 && remaining._y > 0.0)
                    {
                        remaining._y = 0.0;
                    }
                }
            }
            return from;
        };

        iaVector3d motion = displacement;
        const iaVector3d horizontalMotion = horizontal(motion);
        bool stepped = false;

        if (horizontalMotion.length() > minMoveDistance && _stepHeight > 0.0)
        {
            iPhysicsHit forwardHit;
            const iaVector3d direction = horizontalMotion / horizontalMotion.length();
            if (cast(position, position + horizontalMotion + direction * _skinWidth, forwardHit) && !isWalkable(forwardHit._normal) && forwardHit._normal._y < walkableCos)
            {
                const float64 stepUp = _stepHeight + _skinWidth;
                iPhysicsHit upHit;
                float64 raised = stepUp;
                if (cast(position, position + up * (stepUp + _skinWidth), upHit))
                {
                    raised = std::max(0.0, upHit._distance - _skinWidth);
                }

                if (raised > _skinWidth)
                {
                    const iaVector3d raisedPosition = position + up * raised;
                    const iaVector3d forwardPosition = slide(raisedPosition, horizontalMotion);
                    const float64 advanced = horizontal(forwardPosition - raisedPosition).dot(direction);

                    iPhysicsHit downHit;
                    if (advanced > std::max(0.0, forwardHit._distance - _skinWidth) + minMoveDistance &&
                        cast(forwardPosition, forwardPosition - up * (raised + _stepHeight + _skinWidth), downHit) &&
                        isWalkable(downHit._normal))
                    {
                        const float64 down = std::max(0.0, downHit._distance - _skinWidth);
                        const iaVector3d landed = forwardPosition - up * down;
                        if (landed._y <= position._y + _stepHeight + _skinWidth && landed._y >= position._y - _skinWidth)
                        {
                            position = landed;
                            setGround(downHit);
                            motion = motion - horizontalMotion;
                            stepped = true;
                        }
                    }
                }
            }
        }

        position = slide(position, motion);

        if (!grounded && (wasGrounded || stepped) && displacement._y <= 0.0)
        {
            iPhysicsHit downHit;
            const float64 snapDistance = _stepHeight + _skinWidth * 2.0;
            if (cast(position, position - up * snapDistance, downHit) && isWalkable(downHit._normal))
            {
                position = position - up * std::max(0.0, downHit._distance - _skinWidth);
                setGround(downHit);
            }
        }

        if (!grounded)
        {
            iPhysicsHit downHit;
            if (cast(position, position - up * (_skinWidth * 2.0 + 1.0e-3), downHit) && isWalkable(downHit._normal))
            {
                setGround(downHit);
            }
        }

        if (!grounded && wasGrounded && displacement._y <= 0.0)
        {
            iPhysicsHit steepHit;
            if (cast(position, position - up * (_stepHeight + _skinWidth * 2.0), steepHit) && !isWalkable(steepHit._normal) && steepHit._normal._y > 0.0)
            {
                iaVector3d downhill = horizontal(steepHit._normal) * -1.0;
                if (steepHit._normal._y < 0.999)
                {
                    downhill = projectOnPlane(iaVector3d(0.0, -1.0, 0.0), steepHit._normal);
                }
                position = slide(position, downhill * (_skinWidth * 4.0));
            }
        }

        _grounded = grounded;
        _groundNormal = grounded ? groundNormal : up;
        _groundEntity = grounded ? groundEntity : iEntityID::getInvalid();
        _groundPoint = grounded ? groundPoint : iaVector3d();
        _hasGroundMatrix = false;
        if (grounded)
        {
            if (auto ground = entity->getScene()->getEntity(_groundEntity))
            {
                if (auto groundTransform = ground->getComponent<iTransformComponent>())
                {
                    _groundMatrix = groundTransform->getWorldMatrix();
                    _hasGroundMatrix = true;
                }
            }
        }

        setWorldPosition(position);
        return position - startPosition;
    }
}
