// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/iEntityScene.h>

#include <algorithm>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iCameraSystem.h>
#include <igor/renderer/iRenderer.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/system/iClipboard.h>

namespace igor
{
    iEntityScene::iEntityScene(const iaString &name)
    {
        setName(name);

        _root = new iEntity("root");
        _root->_scene = this;
    }

    iEntityScene::~iEntityScene()
    {
        _deleteQueueMutex.lock();
        _deleteQueue.clear();
        _deleteQueueMutex.unlock();

        delete _root;

        _systemsMutex.lock();
        for (int i = 0; i < (int)iEntitySystemStage::StageCount; ++i)
        {
            auto &stage = _systems[i];
            {
                for (const auto &pair : stage)
                {
                    delete pair.second;
                }
            }
            stage.clear();
        }
        _systemsMutex.unlock();
    }

    void iEntityScene::clear()
    {
        _deleteQueueMutex.lock();
        _deleteQueue.clear();
        _deleteQueueMutex.unlock();

        _processQueueMutex.lock();
        _processQueue.clear();
        _processQueueMutex.unlock();

        delete _root;

        int32 maxdepth = 200;
        while (!_entities.empty() && maxdepth > 0)
        {
            flushQueues();
            maxdepth--;
        }

        if(maxdepth == 0)
        {
            con_err("could not clear scene");
        }

        _root = new iEntity("root");
        _root->_scene = this;
    }

    void iEntityScene::initializeQuadtree(const iaRectangled &rect, const uint32 splitThreshold, const uint32 maxDepth)
    {
        _quadtree = std::make_unique<iQuadtreed>(rect, splitThreshold, maxDepth);
    }

    iQuadtreed &iEntityScene::getQuadtree() const
    {
        con_assert(_quadtree != nullptr, "Quadtree was not initialized");
        return *_quadtree;
    }

    bool iEntityScene::hasQuadtree() const
    {
        return _quadtree != nullptr;
    }

    void iEntityScene::initializeOctree(const iAACubed &cube, const uint32 splitThreshold, const uint32 maxDepth)
    {
        _octree = std::make_unique<iOctreed>(cube, splitThreshold, maxDepth);
    }

    iOctreed &iEntityScene::getOctree() const
    {
        con_assert(_octree != nullptr, "Octree was not initialized");
        return *_octree;
    }

    bool iEntityScene::hasOctree() const
    {
        return _octree != nullptr;
    }

    void iEntityScene::onUpdate(const iaTime &time, iEntitySystemStage stageIndex)
    {
        con_assert((int)stageIndex < (int)iEntitySystemStage::StageCount, "out of range stage");

        if (stageIndex == iEntitySystemStage::System)
        {
            flushQueues();
        }

        if (_renderEngine == nullptr)
        {
            return;
        }

        _systemsMutex.lock();
        const auto stage = _systems[(int)stageIndex];
        _systemsMutex.unlock();

        for (const auto &pair : stage)
        {
            pair.second->onUpdate(iEntitySceneUpdateContext{time, stageIndex, this, _renderEngine});
        }
    }

    void iEntityScene::setRenderEngine(iRenderEnginePtr renderEngine)
    {
        _renderEngine = renderEngine;
    }

    void iEntityScene::flushQueues()
    {
        _deleteQueueMutex.lock();
        const auto deleteQueue = std::move(_deleteQueue);
        _deleteQueueMutex.unlock();

        for (auto entity : deleteQueue)
        {
            _mutex.lock();
            auto iter = _entities.find(entity->getID());
            if (iter == _entities.end())
            {
                _mutex.unlock();
                continue;
            }
            _entities.erase(iter);
            _mutex.unlock();

            iEntitySystemModule::getInstance().getDestroyEntityEvent()(entity);

            _processQueueMutex.lock();
            _processQueue.erase(std::remove(_processQueue.begin(), _processQueue.end(), entity), _processQueue.end());
            _processQueueMutex.unlock();

            delete entity;
        }

        _processQueueMutex.lock();
        const auto processQueue = std::move(_processQueue);
        _processQueueMutex.unlock();

        std::vector<iEntityPtr> processAgain;

        for (auto entity : processQueue)
        {
            if (!entity->processComponents())
            {
                processAgain.push_back(entity);
            }
        }

        _processQueueMutex.lock();
        _processQueue.insert(_processQueue.end(), processAgain.begin(), processAgain.end());
        _processQueueMutex.unlock();
    }

    void iEntityScene::setName(const iaString &name)
    {
        _name = name;
    }

    const iaString &iEntityScene::getName() const
    {
        return _name;
    }

    iEntityPtr iEntityScene::createEntity(iEntityPtr srcEntity, bool copyID)
    {
        iEntityPtr entity = new iEntity(srcEntity->getName());
        if (copyID)
        {
            entity->_id = srcEntity->getID();
        }

        _mutex.lock();
        if (!copyID)
        {
            while (_entities.find(entity->getID()) != _entities.end() ||
                   (_root != nullptr && entity->getID() == _root->getID()))
            {
                entity->_id = iEntityID();
            }
        }

        if (_entities.find(entity->getID()) != _entities.end())
        {
            con_err("Entity id collision " << entity->getID() << " with " << _entities[entity->getID()]->getName());            
        }

        _entities[entity->getID()] = entity;
        entity->_scene = this;
        entity->setParent(_root);
        _mutex.unlock();

        iEntitySystemModule::getInstance().getCreatedEntityEvent()(entity);

        const auto componentTypes = srcEntity->getComponentTypes();
        for (const auto &typeIndex : componentTypes)
        {
            entity->addComponent(typeIndex, srcEntity->getComponent(typeIndex)->getCopy());
        }

        return entity;
    }

    iEntityPtr iEntityScene::createEntity(const iaString &name, const iEntityID &id)
    {
        iEntityPtr entity = new iEntity(name);
        if (id.isValid())
        {
            entity->_id = id;
        }

        _mutex.lock();
        if (!id.isValid())
        {
            while (_entities.find(entity->getID()) != _entities.end() ||
                   (_root != nullptr && entity->getID() == _root->getID()))
            {
                entity->_id = iEntityID();
            }
        }

        if (_entities.find(entity->getID()) != _entities.end())
        {
            con_err("Entity id collision " << entity->getID() << " with " << _entities[entity->getID()]->getName());            
        }

        _entities[entity->getID()] = entity;
        entity->_scene = this;
        entity->setParent(_root);
        _mutex.unlock();

        iEntitySystemModule::getInstance().getCreatedEntityEvent()(entity);

        return entity;
    }

    iEntityPtr iEntityScene::getRootEntity() const
    {
        return _root;
    }

    iEntityPtr iEntityScene::getEntity(iEntityID entityID)
    {
        iEntityPtr result = nullptr;

        iaMutex::iaScopedLock lock(_mutex);

        auto iter = _entities.find(entityID);
        if (iter != _entities.end())
        {
            return iter->second;
        }

        if (_root->getID() == entityID)
        {
            return _root;
        }

        return nullptr;
    }

    void iEntityScene::destroyEntity(iEntityPtr entity)
    {
        con_assert(entity != nullptr, "zero pointer");
        _deleteQueueMutex.lock();
        _deleteQueue.push_back(entity);
        _deleteQueueMutex.unlock();
    }

    void iEntityScene::destroyEntity(iEntityID entityID)
    {
        auto entity = getEntity(entityID);
        if (entity == nullptr)
        {
            return;
        }
        destroyEntity(entity);
    }

    const iEntitySceneID &iEntityScene::getID() const
    {
        return _id;
    }

    void iEntityScene::onComponentToProcess(iEntityPtr entity, const std::type_index &typeID)
    {
        _processQueueMutex.lock();
        if (std::find(_processQueue.begin(), _processQueue.end(), entity) == _processQueue.end())
        {
            _processQueue.push_back(entity);
        }
        _processQueueMutex.unlock();
    }

    void iEntityScene::onComponentAdded(iEntityPtr entity, const std::type_index &typeID)
    {
        // TODO this seems such a waste
        // make no send to lock the list if we can manipulate the pointers in it. need to rework this
        _systemsMutex.lock();
        const auto stages = _systems;
        _systemsMutex.unlock();
        for (auto stage : stages)
        {
            for (auto pair : stage)
            {
                pair.second->onComponentAdded(entity, typeID);
            }
        }
    }

    void iEntityScene::onComponentRemoved(iEntityPtr entity, const std::type_index &typeID)
    {
        // TODO this seems such a waste
        _systemsMutex.lock();
        const auto stages = _systems;
        _systemsMutex.unlock();
        for (auto stage : stages)
        {
            for (auto pair : stage)
            {
                pair.second->onComponentRemoved(entity, typeID);
            }
        }
    }

    void iEntityScene::onComponentToRemove(iEntityPtr entity, const std::type_index &typeID)
    {
        // TODO this seems such a waste
        _systemsMutex.lock();
        const auto stages = _systems;
        _systemsMutex.unlock();
        for (auto stage : stages)
        {
            for (auto pair : stage)
            {
                pair.second->onComponentToRemove(entity, typeID);
            }
        }
    }

    void iEntityScene::onEntityStructureChanged(iEntityPtr entity)
    {
        // TODO this seems such a waste
        _systemsMutex.lock();
        const auto stages = _systems;
        _systemsMutex.unlock();
        for (auto stage : stages)
        {
            for (auto pair : stage)
            {
                pair.second->onEntityStructureChanged(entity);
            }
        }
    }

    iEntitySystemPtr iEntityScene::getSystem(const iaString &systemName)
    {
        iEntitySystemPtr result = nullptr;

        _systemsMutex.lock();
        for (const auto &stage : _systems)
        {
            for (const auto &entry : stage)
            {
                if (entry.first == systemName)
                {
                    result = entry.second;
                    break;
                }
            }
            if (result != nullptr)
            {
                break;
            }
        }
        _systemsMutex.unlock();

        return result;
    }

    const std::vector<iaString> iEntityScene::getSystems()
    {
        std::vector<iaString> result;

        _systemsMutex.lock();

        for (int i = 0; i < (int)iEntitySystemStage::StageCount; ++i)
        {
            auto &stage = _systems[i];
            for (const auto &pair : stage)
            {
                result.push_back(pair.first);
            }
        }

        _systemsMutex.unlock();

        return result;
    }

    void iEntityScene::addSystem(const iaString &systemName)
    {
        iEntitySystemPtr system = iEntitySystemModule::getInstance().createSystem(systemName);

        if(system == nullptr)
        {
            return;
        }

        _systemsMutex.lock();
        auto &stage = _systems[(int)system->getStage()];

        auto iter = std::find_if(stage.begin(), stage.end(), [systemName](const std::pair<iaString, iEntitySystemPtr> &element)
                                 { return element.first == systemName; });
        if (iter != stage.end())
        {
            con_err("system \"" << systemName << "\" already added to scene");
            delete system;
            _systemsMutex.unlock();
            return;
        }

        stage.emplace_back(systemName, system);
        system->_scene = this;

        iCameraSystem *cameraSystem = dynamic_cast<iCameraSystem *>(system);
        if (cameraSystem != nullptr)
        {
            _cameraSystem = cameraSystem;
        }
        _systemsMutex.unlock();

        _mutex.lock();
        auto entities = _entities;
        _mutex.unlock();

        for (const auto &pair : entities)
        {
            system->onEntityStructureChanged(pair.second);
        }
    }

    void iEntityScene::removeSystem(const iaString &systemName)
    {
        _systemsMutex.lock();

        for (int i = 0; i < (int)iEntitySystemStage::StageCount; ++i)
        {
            auto &stage = _systems[i];
            const auto iter = std::find_if(stage.begin(), stage.end(), [systemName](const std::pair<iaString, iEntitySystemPtr> &element)
                                           { return element.first == systemName; });
            if (iter == stage.end())
            {
                continue;
            }

            iter->second->_scene = nullptr;

            if (iter->second == _cameraSystem)
            {
                _cameraSystem = nullptr;
            }

            delete iter->second;
            stage.erase(iter);
            break;
        }

        _systemsMutex.unlock();
    }

    std::vector<iEntityPtr> iEntityScene::getCameras() const
    {
        if (_cameraSystem != nullptr)
        {
            return _cameraSystem->getCameras();
        }

        return std::vector<iEntityPtr>();
    }

    iEntityPtr iEntityScene::getActiveCamera() const
    {
        if (_cameraSystem != nullptr)
        {
            return _cameraSystem->getActiveCamera();
        }

        return nullptr;
    }

    const std::vector<iEntityPtr> iEntityScene::getEntities()
    {
        _mutex.lock();
        std::vector<iEntityPtr> result;
        for (const auto &pair : _entities)
        {
            result.push_back(pair.second);
        }
        _mutex.unlock();

        std::sort(result.begin(), result.end(), [](iEntityPtr a, iEntityPtr b)
                  { return a->getName() < b->getName(); });

        return result;
    }

    void iEntityScene::setSelection(const std::vector<iEntityID> &selection)
    {
        _selection = selection;
        _entitySelectionChangedEvent(getID(), _selection);
    }

    const std::vector<iEntityID> &iEntityScene::getSelection() const
    {
        return _selection;
    }

    void iEntityScene::clearSelection()
    {
        _selection.clear();
        _entitySelectionChangedEvent(getID(), _selection);
    }

    iEntitySelectionChangeEvent &iEntityScene::getEntitySelectionChangeEvent()
    {
        return _entitySelectionChangedEvent;
    }

    void iEntityScene::cut(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
    {
        con_assert(sceneID.isValid(), "invalid scene id");

        if (entities.empty())
        {
            return;
        }

        std::vector<iaUUID> IDs = {1};                           // 1 means this is a cut operation
        IDs.push_back(sceneID);                                  // scene id
        IDs.insert(IDs.end(), entities.begin(), entities.end()); // selected entities
        iClipboard::getInstance().copyEntityIDs(IDs);
    }

    void iEntityScene::copy(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
    {
        con_assert(sceneID.isValid(), "invalid scene id");

        if (entities.empty())
        {
            return;
        }

        std::vector<iaUUID> IDs = {0};                           // 0 means this is a copy operation
        IDs.push_back(sceneID);                                  // scene id
        IDs.insert(IDs.end(), entities.begin(), entities.end()); // selected entities
        iClipboard::getInstance().copyEntityIDs(IDs);
    }

    void iEntityScene::cut()
    {
        cut(getID(), _selection);
    }

    void iEntityScene::copy()
    {
        copy(getID(), _selection);
    }

    void iEntityScene::paste(const iEntitySceneID &sceneID, const iEntityID &entityID)
    {
        auto dstScene = iEntitySystemModule::getInstance().getScene(sceneID);
        if (dstScene == nullptr)
        {
            return;
        }
        auto dstEntity = dstScene->getEntity(entityID);
        if (dstEntity == nullptr)
        {
            return;
        }

        std::vector<iaUUID> IDs = iClipboard::getInstance().pasteEntityIDs();
        if (IDs.size() < 3)
        {
            return;
        }
        bool move = IDs[0].isValid();
        auto srcScene = iEntitySystemModule::getInstance().getScene(IDs[1]);
        for (int i = 2; i < IDs.size(); ++i)
        {
            auto srcEntity = srcScene->getEntity(IDs[i]);

            iEntitySystemModule::getInstance().insert(srcEntity, dstEntity);

            if (move)
            {
                srcScene->destroyEntity(srcEntity);
            }
        }
    }

    void iEntityScene::paste()
    {
        if (_selection.size() != 1)
        {
            return;
        }

        paste(getID(), _selection[0]);
    }

    void iEntityScene::duplicate(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
    {
        auto scene = iEntitySystemModule::getInstance().getScene(sceneID);
        if (scene == nullptr)
        {
            return;
        }

        for (const auto &entityID : entities)
        {
            auto entity = scene->getEntity(entityID);
            if (entity == nullptr)
            {
                continue;
            }

            auto parent = entity->getParent();
            if (parent == nullptr)
            {
                continue;
            }

            iEntitySystemModule::getInstance().insert(entity, parent);
        }
    }

    void iEntityScene::duplicate()
    {
        duplicate(getID(), _selection);
    }

    void iEntityScene::onDeactivate()
    {
        _entitySelectionChangedEvent.block(true);
    }

    void iEntityScene::onActivate()
    {
        _entitySelectionChangedEvent.block(false);
    }

} // igor
