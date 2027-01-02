// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iPhysicsSystem.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/physics/iPhysics.h>

namespace igor
{
    iPhysicsSystem::iPhysicsSystem()
    {
        _view = createView<iTransformComponent, iPhysicsBodyComponent>();
    }

    iEntitySystemPtr iPhysicsSystem::createInstance()
    {
        return new iPhysicsSystem();
    }

    const iaString &iPhysicsSystem::getTypeName()
    {
        static const iaString typeName("igor_physics_system");
        return typeName;
    }

    iEntitySystemStage iPhysicsSystem::getStage() const
    {
        return iEntitySystemStage::System;
    }

    void iPhysicsSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        for (auto entity : _view->getEntities())
        {
            auto bodyComp = entity->getComponent<iPhysicsBodyComponent>();
            if (!bodyComp->isInitialized())
            {
                auto transform = entity->getComponent<iTransformComponent>();
                bodyComp->initPhysicsBody(entity, transform->getWorldMatrix());
            }
            else if (bodyComp->isKinematic())
            {
                auto transform = entity->getComponent<iTransformComponent>();
                bodyComp->syncKinematicBody(transform->getWorldMatrix(), 1.0 / iPhysics::getInstance().getSimulationRate());
            }
        }
    }
}
