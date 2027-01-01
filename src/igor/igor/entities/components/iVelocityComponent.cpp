// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iVelocityComponent.h>

namespace igor
{

    iVelocityComponent::iVelocityComponent(const iaVector3d &velocity, const iaVector3d &angularVelocity)
        : _velocity(velocity), _angularVelocity(angularVelocity)
    {
    }

    iEntityComponentPtr iVelocityComponent::createInstance()
    {
        return new iVelocityComponent();
    }

    const iaString &iVelocityComponent::getTypeName()
    {
        static const iaString name("igor_velocity_component");
        return name;
    }

    const iaString &iVelocityComponent::getDisplayName()
    {
        static const iaString name("Velocity");
        return name;
    }

    const iaString &iVelocityComponent::getCategory()
    {
        static const iaString category("Transform");
        return category;
    }

    void iVelocityComponent::setVelocity(const iaVector3d &velocity)
    {
        _velocity = velocity;
        increaseVersion();
    }

    void iVelocityComponent::setAngularVelocity(const iaVector3d &angularVelocity)
    {
        _angularVelocity = angularVelocity;
        increaseVersion();
    }

    std::vector<iaString> iVelocityComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("Vel: ") + iaString::toString(_velocity));
        result.push_back(iaString("AVl: ") + iaString::toString(_angularVelocity));

        return result;
    }       
}