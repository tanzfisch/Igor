// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iLODSystem.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>

#include <limits>

namespace igor
{
    iLODSystem::iLODSystem()
    {
        _switchView = createView<iTransformComponent, iLODSwitchComponent>();
        _triggerView = createView<iTransformComponent, iLODTriggerComponent>();
    }

    iEntitySystemPtr iLODSystem::createInstance()
    {
        return new iLODSystem();
    }

    const iaString &iLODSystem::getTypeName()
    {
        static const iaString typeName("igor_lod_system");
        return typeName;
    }

    iEntitySystemStage iLODSystem::getStage() const
    {
        return iEntitySystemStage::System;
    }

    void iLODSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        auto scene = context._scene;

        for (auto switchEntity : _switchView->getEntities())
        {
            auto switchTransform = switchEntity->getComponent<iTransformComponent>();
            auto lodSwitch = switchEntity->getComponent<iLODSwitchComponent>();
            const iaVector3d &switchPos = switchTransform->getWorldPosition();

            float64 minDistance = std::numeric_limits<float64>::max();
            bool hasTrigger = false;

            const auto &explicitTriggers = lodSwitch->getTriggers();
            if (!explicitTriggers.empty())
            {
                for (const auto &triggerID : explicitTriggers)
                {
                    iEntityPtr triggerEntity = scene->getEntity(triggerID);
                    if (triggerEntity == nullptr || !triggerEntity->isActive())
                    {
                        continue;
                    }

                    auto triggerTransform = triggerEntity->getComponent<iTransformComponent>();
                    if (triggerTransform == nullptr)
                    {
                        continue;
                    }

                    const float64 dist = switchPos.distance(triggerTransform->getWorldPosition());
                    if (dist < minDistance)
                    {
                        minDistance = dist;
                    }
                    hasTrigger = true;
                }
            }
            else
            {
                for (auto triggerEntity : _triggerView->getEntities())
                {
                    auto triggerTransform = triggerEntity->getComponent<iTransformComponent>();
                    const float64 dist = switchPos.distance(triggerTransform->getWorldPosition());
                    if (dist < minDistance)
                    {
                        minDistance = dist;
                    }
                    hasTrigger = true;
                }
            }

            if (hasTrigger)
            {
                lodSwitch->update(minDistance);
            }
        }
    }
}
