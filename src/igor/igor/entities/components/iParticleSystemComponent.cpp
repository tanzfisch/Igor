// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iParticleSystemComponent.h>

#include <igor/renderer/iRenderer.h>

namespace igor
{
    iEntityComponentPtr iParticleSystemComponent::createInstance()
    {
        return new iParticleSystemComponent();
    }

    const iaString &iParticleSystemComponent::getTypeName()
    {
        static const iaString name("igor_particle_system_component");
        return name;
    }

    const iaString &iParticleSystemComponent::getDisplayName()
    {
        static const iaString name("Particle System");
        return name;
    }

    const iaString &iParticleSystemComponent::getCategory()
    {
        static const iaString category("Effects");
        return category;
    }

    iEntityComponentPtr iParticleSystemComponent::getCopy()
    {
        auto copy = new iParticleSystemComponent();
        copy->_particleSystem = _particleSystem;
        copy->_emitterID = _emitterID;
        copy->_material = _material;
        return copy;
    }

    void iParticleSystemComponent::reset()
    {
        _finishedNotified = false;
        _particleSystem.reset();
    }

    void iParticleSystemComponent::start()
    {
        _finishedNotified = false;
        _particleSystem.start();
    }

    void iParticleSystemComponent::stop()
    {
        _particleSystem.stop();
    }

    bool iParticleSystemComponent::isRunning()
    {
        return _particleSystem.isRunning();
    }

    bool iParticleSystemComponent::isFinished() const
    {
        return _particleSystem.isFinished();
    }

    void iParticleSystemComponent::setMaxParticleCount(uint16 max)
    {
        _particleSystem.setMaxParticleCount(max);
        increaseVersion();
    }

    uint16 iParticleSystemComponent::getMaxParticleCount() const
    {
        return _particleSystem.getMaxParticleCount();
    }

    void iParticleSystemComponent::setLoop(bool loop)
    {
        _particleSystem.setLoop(loop);
        increaseVersion();
    }

    bool iParticleSystemComponent::isLooped() const
    {
        return _particleSystem.isLooped();
    }

    void iParticleSystemComponent::setEmitter(const iEntityID &emitterID)
    {
        _emitterID = emitterID;
        increaseVersion();
    }

    const iEntityID &iParticleSystemComponent::getEmitter() const
    {
        return _emitterID;
    }

    void iParticleSystemComponent::setMaterial(iMaterialPtr material)
    {
        _material = material;
        increaseVersion();
    }

    iMaterialPtr iParticleSystemComponent::getMaterial() const
    {
        return _material;
    }

    iParticleSystem &iParticleSystemComponent::getParticleSystem()
    {
        return _particleSystem;
    }

    const iParticleSystem &iParticleSystemComponent::getParticleSystem() const
    {
        return _particleSystem;
    }

    iEntityParticleSystemFinishedEvent &iParticleSystemComponent::getFinishedEvent()
    {
        return _finishedEvent;
    }

    const iAABoxd &iParticleSystemComponent::getBoundingBox() const
    {
        return _particleSystem.getBoundingBox();
    }

    void iParticleSystemComponent::updateSimulation(iParticleEmitter &emitter)
    {
        _particleSystem.onUpdate(emitter);

        if (_particleSystem.isFinished() && !_finishedNotified)
        {
            _finishedNotified = true;
            if (getEntity() != nullptr)
            {
                _finishedEvent(getEntity()->getID());
            }
        }
    }

    void iParticleSystemComponent::render(const iaMatrixd &worldMatrix)
    {
        if (_particleSystem.getVertexArray() == nullptr || _material == nullptr)
        {
            return;
        }

        iRenderer::getInstance().setModelMatrix(worldMatrix);
        iRenderer::getInstance().drawBuffer(_particleSystem.getVertexArray(), iRenderPrimitive::Points, _material);
    }

    std::vector<iaString> iParticleSystemComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("MaxParticles: ") + iaString::toString(_particleSystem.getMaxParticleCount()));
        return result;
    }
}
