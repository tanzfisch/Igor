// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iParticleRenderSystem.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>

namespace igor
{
    iParticleRenderSystem::iParticleRenderSystem()
    {
        _view = createView<iTransformComponent, iParticleSystemComponent>();
    }

    iEntitySystemPtr iParticleRenderSystem::createInstance()
    {
        return new iParticleRenderSystem();
    }

    const iaString &iParticleRenderSystem::getTypeName()
    {
        static const iaString typeName("igor_particle_render_system");
        return typeName;
    }

    iEntitySystemStage iParticleRenderSystem::getStage() const
    {
        return iEntitySystemStage::Render;
    }

    void iParticleRenderSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        for (auto entity : _view->getEntities())
        {
            auto transform = entity->getComponent<iTransformComponent>();
            auto ps = entity->getComponent<iParticleSystemComponent>();
            ps->render(transform->getWorldMatrix());
        }
    }
}
