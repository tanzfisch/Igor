// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iWaterSystem.h>

#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iWaterComponent.h>

namespace igor
{
    iWaterSystem::iWaterSystem()
    {
        _view = createView<iTransformComponent, iWaterComponent>();
    }

    iEntitySystemPtr iWaterSystem::createInstance()
    {
        return new iWaterSystem();
    }

    const iaString &iWaterSystem::getTypeName()
    {
        static const iaString typeName("igor_water_system");
        return typeName;
    }

    iEntitySystemStage iWaterSystem::getStage() const
    {
        return iEntitySystemStage::Render;
    }

    void iWaterSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        const float64 timeSeconds = context._time.getSeconds();
        for (auto entity : _view->getEntities())
        {
            auto transform = entity->getComponent<iTransformComponent>();
            auto water = entity->getComponent<iWaterComponent>();
            water->render(timeSeconds, transform->getWorldPosition()._y);
        }
    }
}
