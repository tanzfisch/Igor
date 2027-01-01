// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iCircleComponent.h>

namespace igor
{

    iCircleComponent::iCircleComponent()
    {
    }

    iEntityComponentPtr iCircleComponent::createInstance()
    {
        return new iCircleComponent();
    }    

    const iaString& iCircleComponent::getTypeName()
    {
        static const iaString name("igor_circle_component");
        return name;
    }    

    const iaString& iCircleComponent::getDisplayName()
    {
        static const iaString name("Circle");
        return name;
    }

    const iaString& iCircleComponent::getCategory()
    {
        static const iaString category("Physics");
        return category;
    }

    iCircleComponent::iCircleComponent(float64 radius, const iaVector2d &offset)
        : _radius(radius), _offset(offset)
    {
    }

    float64 iCircleComponent::getRadius() const
    {
        return _radius;
    }

    const iaVector2d &iCircleComponent::getOffset() const
    {
        return _offset;
    }

    void iCircleComponent::setOffset(const iaVector2d &offset)
    {
        _offset = offset;
        increaseVersion();
    }

    void iCircleComponent::setRadius(float64 radius)
    {
        _radius = radius;
        increaseVersion();
    }

    iEntityComponentPtr iCircleComponent::getCopy()
    {
        iCircleComponent *component = new iCircleComponent();
        component->_radius = _radius;
        component->_offset = _offset;
        return component;
    }

    std::vector<iaString> iCircleComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("Radius: ") + iaString::toString(_radius) + " Offset: " + iaString::toString(_offset));

        return result;
    }    
}