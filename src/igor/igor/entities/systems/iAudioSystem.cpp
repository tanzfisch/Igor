// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iAudioSystem.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>

namespace igor
{
    iAudioSystem::iAudioSystem()
    {
        _sourceView = createView<iTransformComponent, iAudioSourceComponent>();
        _listenerView = createView<iTransformComponent, iAudioListenerComponent>();
    }

    iEntitySystemPtr iAudioSystem::createInstance()
    {
        return new iAudioSystem();
    }

    const iaString &iAudioSystem::getTypeName()
    {
        static const iaString typeName("igor_audio_system");
        return typeName;
    }

    iEntitySystemStage iAudioSystem::getStage() const
    {
        return iEntitySystemStage::System;
    }

    void iAudioSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        for (auto entity : _listenerView->getEntities())
        {
            auto transform = entity->getComponent<iTransformComponent>();
            auto listener = entity->getComponent<iAudioListenerComponent>();
            listener->updateTransform(transform->getWorldMatrix());
        }

        for (auto entity : _sourceView->getEntities())
        {
            auto transform = entity->getComponent<iTransformComponent>();
            auto source = entity->getComponent<iAudioSourceComponent>();
            source->updateTransform(transform->getWorldMatrix());
        }
    }
}
