// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iParticleSimulationSystem.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>

namespace igor
{
    iParticleSimulationSystem::iParticleSimulationSystem()
    {
        _emitterView = createView<iTransformComponent, iParticleEmitterComponent>();
        _particleView = createView<iTransformComponent, iParticleSystemComponent>();
    }

    iEntitySystemPtr iParticleSimulationSystem::createInstance()
    {
        return new iParticleSimulationSystem();
    }

    const iaString &iParticleSimulationSystem::getTypeName()
    {
        static const iaString typeName("igor_particle_simulation_system");
        return typeName;
    }

    iEntitySystemStage iParticleSimulationSystem::getStage() const
    {
        return iEntitySystemStage::System;
    }

    void iParticleSimulationSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        for (auto entity : _emitterView->getEntities())
        {
            auto transform = entity->getComponent<iTransformComponent>();
            auto emitter = entity->getComponent<iParticleEmitterComponent>();
            emitter->setWorldMatrix(transform->getWorldMatrix());
        }

        auto scene = context._scene;
        for (auto entity : _particleView->getEntities())
        {
            auto ps = entity->getComponent<iParticleSystemComponent>();
            if (!ps->getEmitter().isValid())
            {
                continue;
            }

            iEntityPtr emitterEntity = scene->getEntity(ps->getEmitter());
            if (emitterEntity == nullptr || !emitterEntity->isActive())
            {
                continue;
            }

            auto emitterComp = emitterEntity->getComponent<iParticleEmitterComponent>();
            if (emitterComp != nullptr)
            {
                iaMatrixd inverse = entity->getComponent<iTransformComponent>()->getWorldMatrix();
                if (inverse.invert())
                {
                    ps->getParticleSystem().setParticleSystemMatrix(inverse);
                }
                ps->updateSimulation(emitterComp->getParticleEmitter());
            }
        }
    }
}
