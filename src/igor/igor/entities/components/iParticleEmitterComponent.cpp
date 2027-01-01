// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iParticleEmitterComponent.h>

namespace igor
{
    iEntityComponentPtr iParticleEmitterComponent::createInstance()
    {
        return new iParticleEmitterComponent();
    }

    const iaString &iParticleEmitterComponent::getTypeName()
    {
        static const iaString name("igor_particle_emitter_component");
        return name;
    }

    const iaString &iParticleEmitterComponent::getDisplayName()
    {
        static const iaString name("Particle Emitter");
        return name;
    }

    const iaString &iParticleEmitterComponent::getCategory()
    {
        static const iaString category("Effects");
        return category;
    }

    iEntityComponentPtr iParticleEmitterComponent::getCopy()
    {
        auto copy = new iParticleEmitterComponent();
        copy->_emitter = _emitter;
        copy->_worldMatrix = _worldMatrix;
        return copy;
    }

    void iParticleEmitterComponent::setEmitterType(iEmitterType emitterType)
    {
        _emitter.setType(emitterType);
        increaseVersion();
    }

    iEmitterType iParticleEmitterComponent::getEmitterType() const
    {
        return _emitter.getType();
    }

    void iParticleEmitterComponent::setSize(float32 size)
    {
        _emitter.setSize(size);
        increaseVersion();
    }

    float32 iParticleEmitterComponent::getSize() const
    {
        return _emitter.getSize();
    }

    void iParticleEmitterComponent::addTriangle(const iEmitterTriangle &triangle)
    {
        _emitter.addTriangle(triangle);
        increaseVersion();
    }

    void iParticleEmitterComponent::clearTriangles()
    {
        _emitter.clearTriangles();
        increaseVersion();
    }

    void iParticleEmitterComponent::setWorldMatrix(const iaMatrixd &worldMatrix)
    {
        _worldMatrix = worldMatrix;
        _emitter.setWorldMatrix(worldMatrix);
    }

    const iaMatrixd &iParticleEmitterComponent::getWorldMatrix() const
    {
        return _worldMatrix;
    }

    iParticleEmitter &iParticleEmitterComponent::getParticleEmitter()
    {
        return _emitter;
    }

    const iParticleEmitter &iParticleEmitterComponent::getParticleEmitter() const
    {
        return _emitter;
    }

    std::vector<iaString> iParticleEmitterComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Size: ") + iaString::toString(_emitter.getSize()));
        return result;
    }
}
