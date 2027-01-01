// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iTransformComponent.h>

namespace igor
{
    iTransformComponent::iTransformComponent(const iaVector3d &position, const iaQuaterniond &orientation, const iaVector3d &scale)
    {
        _transform._position = position;
        _transform._orientation = orientation;
        _transform._scale = scale;
    }

    iTransformComponent::iTransformComponent(const iaVector3d &position, const iaVector3d &orientation, const iaVector3d &scale)
        : iTransformComponent(position, iaQuaterniond::fromEuler(orientation), scale)
    {
    }

    iEntityComponentPtr iTransformComponent::createInstance()
    {
        return new iTransformComponent();
    }

    const iaString &iTransformComponent::getTypeName()
    {
        static const iaString name("igor_transform_component");
        return name;
    }

    const iaString &iTransformComponent::getDisplayName()
    {
        static const iaString name("Transform");
        return name;
    }

    const iaString &iTransformComponent::getCategory()
    {
        static const iaString category("Transform");
        return category;
    }

    iEntityComponentPtr iTransformComponent::getCopy()
    {
        iTransformComponent *component = new iTransformComponent();
        component->_transform = _transform;
        return component;
    }

    const iaMatrixd &iTransformComponent::getWorldMatrix() const
    {
        return _worldMatrix;
    }

    void iTransformComponent::setMatrix(const iaMatrixd &matrix)
    {
        const iaTransformd decomposed = iaTransformd::fromMatrix(matrix);
        if (_transform != decomposed)
        {
            _transform = decomposed;
            increaseVersion();
            if (_entity != nullptr)
            {
                _entity->setDirtyHierarchy();
            }
        }
    }

    void iTransformComponent::setPosition(const iaVector3d &position)
    {
        if (_transform._position != position)
        {
            _transform._position = position;
            increaseVersion();
            if (_entity != nullptr)
            {
                _entity->setDirtyHierarchy();
            }
        }
    }

    void iTransformComponent::translate(const iaVector3d &translate)
    {
        setPosition(_transform._position + translate);
    }

    const iaVector3d &iTransformComponent::getPosition() const
    {
        return _transform._position;
    }

    const iaVector3d &iTransformComponent::getWorldPosition() const
    {
        return _worldTransform._position;
    }

    void iTransformComponent::setOrientation(const iaQuaterniond &orientation)
    {
        if (_transform._orientation != orientation)
        {
            _transform._orientation = orientation;
            increaseVersion();
            if (_entity != nullptr)
            {
                _entity->setDirtyHierarchy();
            }
        }
    }

    void iTransformComponent::rotate(const iaQuaterniond &rotate)
    {
        _transform._orientation *= rotate;
        increaseVersion();
        if (_entity != nullptr)
        {
            _entity->setDirtyHierarchy();
        }
    }

    void iTransformComponent::setOrientation(const iaVector3d &orientation)
    {
        setOrientation(iaQuaterniond::fromEuler(orientation));
    }

    void iTransformComponent::rotate(const iaVector3d &rotate)
    {
        iTransformComponent::rotate(iaQuaterniond::fromEuler(rotate));
    }

    const iaQuaterniond iTransformComponent::getOrientation() const
    {
        return _transform._orientation;
    }

    const iaQuaterniond iTransformComponent::getWorldOrientation() const
    {
        return _worldTransform._orientation;
    }

    void iTransformComponent::setScale(const iaVector3d &scale)
    {
        if (_transform._scale != scale)
        {
            _transform._scale = scale;
            increaseVersion();
            if (_entity != nullptr)
            {
                _entity->setDirtyHierarchy();
            }
        }
    }

    const iaVector3d &iTransformComponent::getScale() const
    {
        return _transform._scale;
    }

    const iaVector3d &iTransformComponent::getWorldScale() const
    {
        return _worldTransform._scale;
    }

    std::vector<iaString> iTransformComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("Pos: ") + iaString::toString(_worldTransform._position) + " local:" + iaString::toString(_transform._position));
        result.push_back(iaString("Ori: ") + iaString::toString(_worldTransform._orientation) + " local:" + iaString::toString(_transform._orientation));
        result.push_back(iaString("Sca: ") + iaString::toString(_worldTransform._scale) + " local:" + iaString::toString(_transform._scale));

        return result;
    }

    void iTransformComponent::onActivate(iEntityPtr entity)
    {
        entity->setDirtyHierarchy();
    }

    const iaTransformd &iTransformComponent::getTransform() const
    {
        return _transform;
    }

    const iaTransformd &iTransformComponent::getWorldTransform() const
    {
        return _worldTransform;
    }
}