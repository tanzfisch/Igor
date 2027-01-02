// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/iEntitySystemModule.h>

#include <igor/entities/systems/iAnimationSystem.h>
#include <igor/entities/systems/iScriptSystem.h>
#include <igor/entities/systems/iSpriteRenderSystem.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iVelocitySystem.h>
#include <igor/entities/systems/iCameraSystem.h>
#include <igor/entities/systems/iMeshRenderSystem.h>
#include <igor/entities/systems/iLightSystem.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/entities/systems/iLODSystem.h>
#include <igor/entities/systems/iAudioSystem.h>
#include <igor/entities/systems/iParticleSimulationSystem.h>
#include <igor/entities/systems/iParticleRenderSystem.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/systems/iPhysicsDebugRenderSystem.h>
#include <igor/entities/systems/iWaterSystem.h>

#include <igor/entities/components/iQuadtreeComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iSpriteRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iCameraComponent.h>
#include <igor/entities/components/iCircleComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iPrefabComponent.h>
#include <igor/entities/components/iVelocityComponent.h>
#include <igor/entities/components/iGlobalBoundaryComponent.h>
#include <igor/entities/components/iAnimationComponent.h>
#include <igor/entities/components/iUserDataComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/components/iWaterComponent.h>

#include <igor/entities/traversal/iEntityCopyTraverser.h>

#include <igor/resources/profiler/iProfiler.h>

#include <igor/system/iTimer.h>

namespace igor
{

    iEntitySystemModule::iEntitySystemModule()
    {
        registerComponentType<iSpriteRenderComponent>(iSpriteRenderComponent::createInstance, iSpriteRenderComponent::getTypeName());
        registerComponentType<iTransformComponent>(iTransformComponent::createInstance, iTransformComponent::getTypeName());
        registerComponentType<iLightComponent>(iLightComponent::createInstance, iLightComponent::getTypeName());
        registerComponentType<iQuadtreeComponent>(iQuadtreeComponent::createInstance, iQuadtreeComponent::getTypeName());
        registerComponentType<iOctreeComponent>(iOctreeComponent::createInstance, iOctreeComponent::getTypeName());
        registerComponentType<iCircleComponent>(iCircleComponent::createInstance, iCircleComponent::getTypeName());
        registerComponentType<iSphereComponent>(iSphereComponent::createInstance, iSphereComponent::getTypeName());
        registerComponentType<iVelocityComponent>(iVelocityComponent::createInstance, iVelocityComponent::getTypeName());
        registerComponentType<iScriptComponent>(iScriptComponent::createInstance, iScriptComponent::getTypeName());
        registerComponentType<iUserDataComponent>(iUserDataComponent::createInstance, iUserDataComponent::getTypeName());
        registerComponentType<iGlobalBoundaryComponent>(iGlobalBoundaryComponent::createInstance, iGlobalBoundaryComponent::getTypeName());
        registerComponentType<iCameraComponent>(iCameraComponent::createInstance, iCameraComponent::getTypeName());
        registerComponentType<iAnimationComponent>(iAnimationComponent::createInstance, iAnimationComponent::getTypeName());
        registerComponentType<iMeshRenderComponent>(iMeshRenderComponent::createInstance, iMeshRenderComponent::getTypeName());
        registerComponentType<iMeshReferenceComponent>(iMeshReferenceComponent::createInstance, iMeshReferenceComponent::getTypeName());
        registerComponentType<iPrefabComponent>(iPrefabComponent::createInstance, iPrefabComponent::getTypeName());
        registerComponentType<iVoxelTerrainComponent>(iVoxelTerrainComponent::createInstance, iVoxelTerrainComponent::getTypeName());
        registerComponentType<iSkyBoxComponent>(iSkyBoxComponent::createInstance, iSkyBoxComponent::getTypeName());
        registerComponentType<iLODSwitchComponent>(iLODSwitchComponent::createInstance, iLODSwitchComponent::getTypeName());
        registerComponentType<iLODTriggerComponent>(iLODTriggerComponent::createInstance, iLODTriggerComponent::getTypeName());
        registerComponentType<iAudioSourceComponent>(iAudioSourceComponent::createInstance, iAudioSourceComponent::getTypeName());
        registerComponentType<iAudioListenerComponent>(iAudioListenerComponent::createInstance, iAudioListenerComponent::getTypeName());
        registerComponentType<iParticleEmitterComponent>(iParticleEmitterComponent::createInstance, iParticleEmitterComponent::getTypeName());
        registerComponentType<iParticleSystemComponent>(iParticleSystemComponent::createInstance, iParticleSystemComponent::getTypeName());
        registerComponentType<iPhysicsBodyComponent>(iPhysicsBodyComponent::createInstance, iPhysicsBodyComponent::getTypeName());
        registerComponentType<iCharacterControllerComponent>(iCharacterControllerComponent::createInstance, iCharacterControllerComponent::getTypeName());
        registerComponentType<iWaterComponent>(iWaterComponent::createInstance, iWaterComponent::getTypeName());

        registerSystemType(iAnimationSystem::createInstance, iAnimationSystem::getTypeName());
        registerSystemType(iScriptSystem::createInstance, iScriptSystem::getTypeName());
        registerSystemType(iCameraSystem::createInstance, iCameraSystem::getTypeName());
        registerSystemType(iLightSystem::createInstance, iLightSystem::getTypeName());
        registerSystemType(iMeshRenderSystem::createInstance, iMeshRenderSystem::getTypeName());
        registerSystemType(iSpriteRenderSystem::createInstance, iSpriteRenderSystem::getTypeName());
        registerSystemType(iTransformSystem::createInstance, iTransformSystem::getTypeName());
        registerSystemType(iVelocitySystem::createInstance, iVelocitySystem::getTypeName());
        registerSystemType(iVoxelTerrainSystem::createInstance, iVoxelTerrainSystem::getTypeName());
        registerSystemType(iSkyBoxSystem::createInstance, iSkyBoxSystem::getTypeName());
        registerSystemType(iLODSystem::createInstance, iLODSystem::getTypeName());
        registerSystemType(iAudioSystem::createInstance, iAudioSystem::getTypeName());
        registerSystemType(iParticleSimulationSystem::createInstance, iParticleSimulationSystem::getTypeName());
        registerSystemType(iParticleRenderSystem::createInstance, iParticleRenderSystem::getTypeName());
        registerSystemType(iPhysicsSystem::createInstance, iPhysicsSystem::getTypeName());
        registerSystemType(iPhysicsDebugRenderSystem::createInstance, iPhysicsDebugRenderSystem::getTypeName());
        registerSystemType(iWaterSystem::createInstance, iWaterSystem::getTypeName());

        _simulationFrameTime = iTimer::getInstance().getTime();
    }

    void iEntitySystemModule::registerSystemType(iEntitySystemFactory factoryFunction, const iaString &systemTypeName)
    {
        if (_registeredSystemTypes.find(systemTypeName) != _registeredSystemTypes.end())
        {
            con_warn("system \"" << systemTypeName << "\" already registered");
            return;
        }

        iEntitySystemTypeInfo info(factoryFunction, systemTypeName);
        _registeredSystemTypes[systemTypeName] = info;
    }

    iEntitySystemPtr iEntitySystemModule::createSystem(const iaString &systemTypeName) const
    {
        auto iter = _registeredSystemTypes.find(systemTypeName);
        if (iter == _registeredSystemTypes.end())
        {
            con_err("system \"" << systemTypeName << "\" not registered");
            return nullptr;
        }

        return iter->second._factory();
    }

    iEntityScenePtr iEntitySystemModule::createScene(const iaString &name, const iEntitySceneID &id, bool addIgorSystems)
    {
        iEntityScenePtr scene = new iEntityScene(name);
        if (id.isValid())
        {
            scene->_id = id;
        }

        _mutex.lock();
        con_assert(_scenes.find(scene->getID()) == _scenes.end(), "scene id collision");

        _scenes[scene->getID()] = scene;
        _inactiveScenes.push_back(scene);
        _mutex.unlock();

        if (!addIgorSystems)
        {
            return scene;
        }

        scene->addSystem(iScriptSystem::getTypeName()); // update
        scene->addSystem(iAnimationSystem::getTypeName()); // update
        scene->addSystem(iVelocitySystem::getTypeName()); // update
        scene->addSystem(iVoxelTerrainSystem::getTypeName()); // system

        scene->addSystem(iTransformSystem::getTypeName()); // system
        scene->addSystem(iLODSystem::getTypeName());
        scene->addSystem(iAudioSystem::getTypeName());
        scene->addSystem(iParticleSimulationSystem::getTypeName());
        scene->addSystem(iPhysicsSystem::getTypeName());

        scene->addSystem(iCameraSystem::getTypeName()); // pre render
        scene->addSystem(iSkyBoxSystem::getTypeName());
        scene->addSystem(iMeshRenderSystem::getTypeName()); // pre render
        
        scene->addSystem(iLightSystem::getTypeName()); // render       
        scene->addSystem(iSpriteRenderSystem::getTypeName()); // render
        scene->addSystem(iParticleRenderSystem::getTypeName());
        scene->addSystem(iWaterSystem::getTypeName());
        scene->addSystem(iPhysicsDebugRenderSystem::getTypeName());

        return scene;
    }

    const std::unordered_map<iaString, iEntitySystemTypeInfo> &iEntitySystemModule::getRegisteredSystemTypes() const
    {
        return _registeredSystemTypes;
    }

    iEntityComponentMask iEntitySystemModule::getComponentMask(const std::type_index &typeID)
    {
        iEntityComponentMask result;

        _mutex.lock();
        auto iter = _registeredComponentTypes.find(typeID);
        if (iter != _registeredComponentTypes.end())
        {
            result = iter->second._mask;
        }
        else
        {
            con_err("component type not registered " << typeID.name());
        }
        _mutex.unlock();

        return result;
    }

    iEntityScenePtr iEntitySystemModule::getScene(const iEntitySceneID &sceneID)
    {
        iEntityScenePtr result = nullptr;

        _mutex.lock();
        auto iter = _scenes.find(sceneID);
        if (iter != _scenes.end())
        {
            result = iter->second;
        }
        _mutex.unlock();

        return result;
    }

    void iEntitySystemModule::destroyScene(iEntityScenePtr scene)
    {
        con_assert(scene != nullptr, "null pointer");
        destroyScene(scene->getID());
    }

    void iEntitySystemModule::destroyScene(const iEntitySceneID &sceneID)
    {
        _mutex.lock();
        auto iter = _scenes.find(sceneID);
        if (iter == _scenes.end())
        {
            _mutex.unlock();
            con_warn("scene with id " << sceneID << " not found");
            return;
        }

        iEntityScenePtr scene = iter->second;
        _scenes.erase(iter);

        auto activeIter = std::find(_activeScenes.begin(), _activeScenes.end(), scene);
        if (activeIter != _activeScenes.end())
        {
            _activeScenes.erase(activeIter);
        }
        auto inactiveIter = std::find(_inactiveScenes.begin(), _inactiveScenes.end(), scene);
        if (inactiveIter != _inactiveScenes.end())
        {
            _inactiveScenes.erase(inactiveIter);
        }

        _mutex.unlock();

        delete scene;
    }

    void iEntitySystemModule::setSimulationRate(float64 simulationRate)
    {
        _simulationRate = simulationRate;
    }

    float64 iEntitySystemModule::getSimulationRate()
    {
        return _simulationRate;
    }

    void iEntitySystemModule::onUpdate(bool runtime)
    {
        const iaTime timeDelta = iaTime::fromSeconds(1.0 / _simulationRate);
        const iaTime currentTime = iTimer::getInstance().getTime();

        _mutex.lock();
        std::vector<iEntityScenePtr> scenes = _activeScenes;
        _mutex.unlock();

        int32 maxUpdateCount = 10;

        while ((_simulationFrameTime + timeDelta < currentTime) &&
               maxUpdateCount > 0)
        {
            for (auto scene : scenes)
            {
                scene->onUpdate(_simulationFrameTime, iEntitySystemStage::System);

                if (runtime)
                {
                    scene->onUpdate(_simulationFrameTime, iEntitySystemStage::Update);
                }
            }
            _simulationFrameTime += timeDelta;
            maxUpdateCount--;
        };

        if (maxUpdateCount <= 0)
        {
            _simulationFrameTime = currentTime;
            con_debug("loosing frames");
        }

        uint64 entityCount = 0;
        for (auto scene : scenes)
        {
            entityCount += scene->_entities.size();
        }
        iProfiler::setValue("entity count", entityCount);
    }

    void iEntitySystemModule::onPreRender(iEntityScenePtr scene)
    {
        scene->onUpdate(_simulationFrameTime, iEntitySystemStage::PreRender);
    }

    void iEntitySystemModule::onRender(iEntityScenePtr scene)
    {
        scene->onUpdate(_simulationFrameTime, iEntitySystemStage::Render);
    }

    void iEntitySystemModule::activateScene(iEntityScenePtr scene)
    {
        _mutex.lock();
        auto iter = std::find(_inactiveScenes.begin(), _inactiveScenes.end(), scene);
        if (iter != _inactiveScenes.end())
        {
            _inactiveScenes.erase(iter);
            _activeScenes.push_back(scene);
        }
        _mutex.unlock();
    }

    void iEntitySystemModule::deactivateScene(iEntityScenePtr scene)
    {
        _mutex.lock();
        auto iter = std::find(_activeScenes.begin(), _activeScenes.end(), scene);
        if (iter != _activeScenes.end())
        {
            _activeScenes.erase(iter);
            _inactiveScenes.push_back(scene);
        }
        _mutex.unlock();
    }

    std::vector<iEntityScenePtr> iEntitySystemModule::getActiveScenes()
    {
        std::vector<iEntityScenePtr> result;
        _mutex.lock();
        result = _activeScenes;
        _mutex.unlock();
        return result;
    }

    std::vector<iEntityScenePtr> iEntitySystemModule::getInactiveScenes()
    {
        std::vector<iEntityScenePtr> result;
        _mutex.lock();
        result = _inactiveScenes;
        _mutex.unlock();
        return result;
    }

    iCreatedEntityEvent &iEntitySystemModule::getCreatedEntityEvent()
    {
        return _createdEntityEvent;
    }

    iEntityChangedEvent &iEntitySystemModule::getEntityChangedEvent()
    {
        return _entityChangeEvent;
    }

    iDestroyEntityEvent &iEntitySystemModule::getDestroyEntityEvent()
    {
        return _destroyEntityEvent;
    }

    iHierarchyChangedEvent &iEntitySystemModule::getHierarchyChangedEvent()
    {
        return _hierarchyChangedEvent;
    }

    iEntityNameChangedEvent &iEntitySystemModule::getEntityNameChangedEvent()
    {
        return _entityNameChangedEvent;
    }

    void iEntitySystemModule::clear()
    {
        _mutex.lock();
        std::vector<iEntitySceneID> ids;

        for (const auto &pair : _scenes)
        {
            ids.push_back(pair.first);
        }
        _mutex.unlock();

        for (const auto &id : ids)
        {
            destroyScene(id);
        }

        con_assert(_scenes.empty() && _activeScenes.empty() && _inactiveScenes.empty(), "clean up failed");
    }

    void iEntitySystemModule::insert(iPrefabPtr prefab, iEntityPtr dstEntity)
    {
        iEntityCopyTraverser traverser(dstEntity, true);
        iEntityScenePtr prefabScene = getScene(prefab->getSceneID());
        traverser.traverse(prefabScene);
    }

    void iEntitySystemModule::insert(iEntityPtr srcEntity, iEntityPtr dstEntity)
    {
        if (srcEntity == dstEntity)
        {
            con_err("Can't copy on it self");
            return;
        }

        iEntityCopyTraverser traverser(dstEntity, false);
        traverser.traverse(srcEntity);
    }

    const std::unordered_map<std::type_index, iEntityComponentTypeInfo> &iEntitySystemModule::getRegisteredComponentTypes() const
    {
        return _registeredComponentTypes;
    }

} // namespace igor