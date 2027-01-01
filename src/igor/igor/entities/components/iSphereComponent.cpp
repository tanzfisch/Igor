// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iSphereComponent.h>

namespace igor
{
    iEntityComponentPtr iSphereComponent::getCopy()
    {
        iSphereComponent *component = new iSphereComponent();
        component->_radius = _radius;
        component->_offset = _offset;
        return component;
    }

    iEntityComponentPtr iSphereComponent::createInstance()
    {
        return new iSphereComponent();
    }

    const iaString &iSphereComponent::getTypeName()
    {
        static const iaString name("igor_sphere_component");
        return name;
    }

    const iaString &iSphereComponent::getDisplayName()
    {
        static const iaString name("Sphere");
        return name;
    }

    const iaString &iSphereComponent::getCategory()
    {
        static const iaString category("Physics");
        return category;
    }

    float64 iSphereComponent::getRadius() const
    {
        return _radius;
    }

    const iaVector3d &iSphereComponent::getOffset() const
    {
        return _offset;
    }

    void iSphereComponent::setRadius(float64 radius)
    {
        _radius = radius;
        increaseVersion();
    }

    void iSphereComponent::setOffset(const iaVector3d &offset)
    {
        _offset = offset;
        increaseVersion();
    }

    std::vector<iaString> iSphereComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("Radius: ") + iaString::toString(_radius) + iaString(" Offset: ") + iaString::toString(_offset));

        return result;
    }
}