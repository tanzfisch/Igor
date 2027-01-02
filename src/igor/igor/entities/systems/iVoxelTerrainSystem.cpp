// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iVoxelTerrainSystem.h>

#include <igor/data/iIntersection.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsBody.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/traversal/iEntityTransformTraverser.h>
#include <igor/generation/iContouringCubes.h>
#include <igor/terrain/tasks/iTaskGenerateVoxelCollision.h>
#include <igor/terrain/tasks/iTaskGenerateVoxelMesh.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>
#include <igor/threading/iTaskManager.h>

#include <iaux/math/iaMatrix.h>
#include <iaux/system/iaConsole.h>
using namespace iaux;

#include <cmath>

#define HIGHER_NEIGHBOR_LOD_XPOSITIVE 0x20
#define HIGHER_NEIGHBOR_LOD_XNEGATIVE 0x10
#define HIGHER_NEIGHBOR_LOD_YPOSITIVE 0x08
#define HIGHER_NEIGHBOR_LOD_YNEGATIVE 0x04
#define HIGHER_NEIGHBOR_LOD_ZPOSITIVE 0x02
#define HIGHER_NEIGHBOR_LOD_ZNEGATIVE 0x01

namespace igor
{

    const iaVector3I s_childOffsetPosition[8] = {
        iaVector3I(0, 0, 0),
        iaVector3I(1, 0, 0),
        iaVector3I(1, 0, 1),
        iaVector3I(0, 0, 1),
        iaVector3I(0, 1, 0),
        iaVector3I(1, 1, 0),
        iaVector3I(1, 1, 1),
        iaVector3I(0, 1, 1)
    };
    
    static const int32 MESH_TASKS_PER_FRAME = 4;
    static const int32 COLLISION_TASKS_PER_FRAME = 4;

    static uint32 calcVoxelTaskPriority(uint32 lowestLOD, uint32 lod, int64 distance)
    {
        return (lowestLOD - lod) * 100 + static_cast<uint32>(std::min<int64>(std::max<int64>(0, distance), 99));
    }

    static bool cancelQueuedVoxelTask(iTaskID &taskID)
    {
        if (taskID != iTask::INVALID_TASK_ID && iTaskManager::isInstantiated() &&
            iTaskManager::getInstance().cancelQueuedTask(taskID))
        {
            taskID = iTask::INVALID_TASK_ID;
            return true;
        }
        return false;
    }

    static int64 lowerDiscoveryBoundary(int64 maxDiscoveryBoundary, int64 minDiscoveryBoundary)
    {
        return maxDiscoveryBoundary >= iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY ? -maxDiscoveryBoundary : minDiscoveryBoundary;
    }

    static int64 floorDiv(int64 value, int64 divisor)
    {
        const int64 quotient = value / divisor;
        return (value % divisor != 0 && ((value < 0) != (divisor < 0))) ? quotient - 1 : quotient;
    }

    static iaVector3I floorDiv(const iaVector3I &value, int64 divisor)
    {
        return iaVector3I(floorDiv(value._x, divisor), floorDiv(value._y, divisor), floorDiv(value._z, divisor));
    }

    iVoxelTerrainSystem::iVoxelTerrainSystem()
    {
        _view = createView<iVoxelTerrainComponent>("voxel_terrain");
    }

    iEntitySystemPtr iVoxelTerrainSystem::createInstance()
    {
        return new iVoxelTerrainSystem();
    }

    const iaString &iVoxelTerrainSystem::getTypeName()
    {
        static const iaString typeName("igor_voxel_terrain_system");
        return typeName;
    }

    iEntitySystemStage iVoxelTerrainSystem::getStage() const
    {
        return iEntitySystemStage::System;
    }

    void iVoxelTerrainSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        iEntityScenePtr scene = context._scene;
        if (scene == nullptr)
        {
            return;
        }

        _meshTaskBudget = MESH_TASKS_PER_FRAME;
        _collisionTaskBudget = COLLISION_TASKS_PER_FRAME;

        for (auto entity : _view->getEntities())
        {
            if (!entity->isActive())
            {
                continue;
            }

            auto terrain = entity->getComponent<iVoxelTerrainComponent>();
            if (terrain != nullptr)
            {
                updateTerrain(scene, entity, terrain);
            }
        }
    }

    void iVoxelTerrainSystem::updateScene(const iEntitySceneUpdateContext &context)
    {
        iEntityScenePtr scene = context._scene;
        if (scene == nullptr)
        {
            return;
        }

        _meshTaskBudget = MESH_TASKS_PER_FRAME;
        _collisionTaskBudget = COLLISION_TASKS_PER_FRAME;

        for (auto entity : scene->getEntities())
        {
            if (!entity->isActive())
            {
                continue;
            }

            auto terrain = entity->getComponent<iVoxelTerrainComponent>();
            if (terrain != nullptr)
            {
                updateTerrain(scene, entity, terrain);
            }
        }
    }

    void iVoxelTerrainSystem::setOverrideObserver(const iEntitySceneID &sceneID, const iEntityID &observerID)
    {
        _overrideObserverScene = sceneID;
        _overrideObserverEntity = observerID;
    }

    void iVoxelTerrainSystem::clearOverrideObserver()
    {
        _overrideObserverScene = iEntitySceneID::getInvalid();
        _overrideObserverEntity = iEntityID::getInvalid();
    }

    void iVoxelTerrainSystem::updateTerrain(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain)
    {
        deleteBlocks(scene, terrain);

        iEntityPtr observer = nullptr;
        if (terrain->_observer.isValid())
        {
            observer = scene->getEntity(terrain->_observer);
        }
        else if (_overrideObserverEntity.isValid() && iEntitySystemModule::isInstantiated())
        {
            iEntityScenePtr overrideScene = iEntitySystemModule::getInstance().getScene(_overrideObserverScene);
            if (overrideScene != nullptr)
            {
                observer = overrideScene->getEntity(_overrideObserverEntity);
            }
        }
        else
        {
            observer = scene->getActiveCamera();
        }

        _discoveryCenters.clear();
        _collisionCenters.clear();
        iaVector3d observerLocalVoxelPosition;

        if (observer != nullptr)
        {
            {
                iaVector3d observerWorldPos;
                auto observerTransform = observer->getComponent<iTransformComponent>();
                if (observerTransform != nullptr)
                {
                    observerWorldPos = observerTransform->getWorldPosition();
                }

                iaVector3d localPos = observerWorldPos;
                auto terrainTransform = terrainEntity->getComponent<iTransformComponent>();
                if (terrainTransform != nullptr)
                {
                    iaMatrixd invWorld = terrainTransform->getWorldMatrix();
                    if (invWorld.invert())
                    {
                        localPos = invWorld * observerWorldPos;
                    }
                    else
                    {
                        localPos = observerWorldPos - terrainTransform->getWorldPosition();
                    }
                }

                localPos *= std::ldexp(1.0, -terrain->_voxelSizeExponent);

                const iaVector3I observerPosition(static_cast<int64>(std::floor(localPos._x)),
                                                     static_cast<int64>(std::floor(localPos._y)),
                                                     static_cast<int64>(std::floor(localPos._z)));

                observerLocalVoxelPosition = localPos;
                _discoveryCenters.push_back(observerPosition);

                for (const auto &anchorID : terrain->_collisionAnchors)
                {
                    if (!terrain->_collisionEnabled)
                    {
                        break;
                    }

                    iEntityPtr anchor = scene->getEntity(anchorID);
                    if (anchor == nullptr || !anchor->isActive())
                    {
                        continue;
                    }

                    iaVector3d anchorWorldPos;
                    auto anchorTransform = anchor->getComponent<iTransformComponent>();
                    if (anchorTransform != nullptr)
                    {
                        anchorWorldPos = anchorTransform->getWorldPosition();
                    }

                    iaVector3d anchorLocalPos = anchorWorldPos;
                    if (terrainTransform != nullptr)
                    {
                        iaMatrixd invWorld = terrainTransform->getWorldMatrix();
                        if (invWorld.invert())
                        {
                            anchorLocalPos = invWorld * anchorWorldPos;
                        }
                        else
                        {
                            anchorLocalPos = anchorWorldPos - terrainTransform->getWorldPosition();
                        }
                    }

                    anchorLocalPos *= std::ldexp(1.0, -terrain->_voxelSizeExponent);
                    _discoveryCenters.push_back(iaVector3I(static_cast<int64>(std::floor(anchorLocalPos._x)),
                                                          static_cast<int64>(std::floor(anchorLocalPos._y)),
                                                          static_cast<int64>(std::floor(anchorLocalPos._z))));
                }

                _collisionCenters.clear();
                if (terrain->_collisionEnabled && iPhysics::isInstantiated())
                {
                    _collisionCenters.push_back(observerLocalVoxelPosition);
                    for (size_t i = 1; i < _discoveryCenters.size(); ++i)
                    {
                        const iaVector3I &center = _discoveryCenters[i];
                        _collisionCenters.push_back(iaVector3d(static_cast<float64>(center._x), static_cast<float64>(center._y), static_cast<float64>(center._z)));
                    }
                }

                discoverBlocks(terrain, observerPosition);
                updateBlocks(scene, terrainEntity, terrain, observerPosition);
            }
        }

        updateCollisions(scene, terrainEntity, terrain);

        applyVoxelOperations(terrain);
    }

    void iVoxelTerrainSystem::applyVoxelOperations(iVoxelTerrainComponentPtr terrain)
    {
        terrain->_operationsQueueMutex.lock();
        const auto operations = std::move(terrain->_operationsQueue);
        terrain->_operationsQueue.clear();
        terrain->_operationsQueueMutex.unlock();

        for (const auto &op : operations)
        {
            applyVoxelOperation(terrain, op);
        }
    }

    void iVoxelTerrainSystem::applyVoxelOperation(iVoxelTerrainComponentPtr terrain, std::shared_ptr<iVoxelOperation> voxelOperation)
    {
        iAABoxI boundings;
        voxelOperation->getBoundings(boundings);

        iaVector3I min = boundings._center;
        min -= boundings._halfWidths;
        iaVector3I max = boundings._center;
        max += boundings._halfWidths;

        const int64 lodFactor = static_cast<int64>(1LL << terrain->_lowestLOD);
        const int64 worldBlockSize = iVoxelBlock::VOXEL_BLOCK_SIZE * lodFactor;
        min = floorDiv(min, worldBlockSize);
        max = floorDiv(max, worldBlockSize);

        min._x = std::max(min._x, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._x, terrain->_minDiscoveryBoundaries._x));
        min._y = std::max(min._y, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._y, terrain->_minDiscoveryBoundaries._y));
        min._z = std::max(min._z, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._z, terrain->_minDiscoveryBoundaries._z));

        max._x = std::min(max._x, terrain->_maxDiscoveryBoundaries._x);
        max._y = std::min(max._y, terrain->_maxDiscoveryBoundaries._y);
        max._z = std::min(max._z, terrain->_maxDiscoveryBoundaries._z);

        auto &voxelBlocks = terrain->_voxelBlocks[terrain->_lowestLOD];
        iaVector3I voxelBlockPosition;

        for (int64 voxelBlockX = min._x; voxelBlockX <= max._x; ++voxelBlockX)
        {
            for (int64 voxelBlockY = min._y; voxelBlockY <= max._y; ++voxelBlockY)
            {
                for (int64 voxelBlockZ = min._z; voxelBlockZ <= max._z; ++voxelBlockZ)
                {
                    voxelBlockPosition.set(voxelBlockX, voxelBlockY, voxelBlockZ);
                    iVoxelBlock *voxelBlock = nullptr;
                    auto blockIter = voxelBlocks.find(voxelBlockPosition);
                    if (blockIter != voxelBlocks.end())
                    {
                        voxelBlock = (*blockIter).second;
                    }
                    else
                    {
                        voxelBlock = createVoxelBlock(terrain, terrain->_lowestLOD, voxelBlockPosition, 0);
                    }

                    voxelBlock->_voxelOperations.push_back(voxelOperation);
                }
            }
        }
    }

    void iVoxelTerrainSystem::updateBlocks(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, const iaVector3I &observerPosition)
    {
        for (auto &lodBlocks : terrain->_voxelBlocks)
        {
            for (auto &pair : lodBlocks)
            {
                pair.second->_collisionNeeded = terrain->_collisionEnabled && isInCollisionRange(terrain, pair.second);
            }
        }

        auto &voxelBlocks = terrain->_voxelBlocks[terrain->_lowestLOD];

        for (auto &pair : voxelBlocks)
        {
            updateBlock(scene, terrainEntity, terrain, pair.second, observerPosition);
        }

        updateVisibility(scene, terrain);
    }

    void iVoxelTerrainSystem::deleteBlocks(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain)
    {
        auto iter = terrain->_voxelBlocksToDelete.begin();
        while (iter != terrain->_voxelBlocksToDelete.end())
        {
            if (canBeDeleted(scene, nullptr, terrain, *iter))
            {
                deleteBlock(scene, terrain, *iter);
                iter = terrain->_voxelBlocksToDelete.erase(iter);
            }
            else
            {
                ++iter;
            }
        }
    }

    bool iVoxelTerrainSystem::canBeDeleted(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        for (int i = 0; i < 8; ++i)
        {
            if (voxelBlock->_children[i] != iVoxelBlock::INVALID_VOXELBLOCKID)
            {
                return false;
            }
        }

        if (voxelBlock->_meshGenerationTaskID != iTask::INVALID_TASK_ID)
        {
            if (iTaskManager::isInstantiated() &&
                iTaskManager::getInstance().getTask(voxelBlock->_meshGenerationTaskID) != nullptr)
            {
                return false;
            }

            voxelBlock->_meshGenerationTaskID = iTask::INVALID_TASK_ID;
            voxelBlock->_meshTaskData.reset();
        }

        if (voxelBlock->_voxelGenerationTaskID != iTask::INVALID_TASK_ID)
        {
            if (iTaskManager::isInstantiated() &&
                iTaskManager::getInstance().getTask(voxelBlock->_voxelGenerationTaskID) != nullptr)
            {
                return false;
            }

            voxelBlock->_voxelGenerationTaskID = iTask::INVALID_TASK_ID;
        }

        if (voxelBlock->_collisionTaskID != iTask::INVALID_TASK_ID)
        {
            if (iTaskManager::isInstantiated() &&
                iTaskManager::getInstance().getTask(voxelBlock->_collisionTaskID) != nullptr)
            {
                return false;
            }

            voxelBlock->_collisionTaskID = iTask::INVALID_TASK_ID;
            discardCollisionTaskResult(voxelBlock);
        }

        return true;
    }

    void iVoxelTerrainSystem::deleteBlock(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        auto parent = terrain->_voxelBlocksMap.find(voxelBlock->_parent);
        if (parent != terrain->_voxelBlocksMap.end())
        {
            for (int i = 0; i < 8; ++i)
            {
                if (parent->second->_children[i] == voxelBlock->_id)
                {
                    parent->second->_children[i] = iVoxelBlock::INVALID_VOXELBLOCKID;
                }
            }
        }

        if (voxelBlock->_entityID.isValid() && scene != nullptr)
        {
            scene->destroyEntity(voxelBlock->_entityID);
            voxelBlock->_entityID = iEntityID::getInvalid();
        }

        removeBlockCollision(scene, voxelBlock);

        auto blockIter = terrain->_voxelBlocksMap.find(voxelBlock->_id);
        if (blockIter != terrain->_voxelBlocksMap.end())
        {
            terrain->_voxelBlocksMap.erase(blockIter);
        }
    }

    void iVoxelTerrainSystem::setNeighboursDirty(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        voxelBlock->_dirtyNeighbours = true;

        for (int i = 0; i < 6; ++i)
        {
            auto neighbour = terrain->_voxelBlocksMap.find(voxelBlock->_neighbours[i]);
            if (neighbour != terrain->_voxelBlocksMap.end())
            {
                neighbour->second->_dirtyNeighbours = true;
            }
            else
            {
                voxelBlock->_neighbours[i] = iVoxelBlock::INVALID_VOXELBLOCKID;
            }
        }
    }

    iVoxelBlock *iVoxelTerrainSystem::createVoxelBlock(iVoxelTerrainComponentPtr terrain, uint32 lod, iaVector3I positionInLOD, uint8 childAddress)
    {
        con_assert(lod <= terrain->_lowestLOD, "lod out of range");

        auto block = std::make_unique<iVoxelBlock>();
        iVoxelBlock *result = block.get();

        result->_positionInLOD = positionInLOD;
        result->_positionInLOD += s_childOffsetPosition[childAddress];

        result->_lod = lod;
        result->_size = iVoxelBlock::VOXEL_BLOCK_SIZE * (1u << lod);
        result->_childAddress = childAddress;
        result->_id = terrain->_nextVoxelBlockID++;

        terrain->_voxelBlocks[lod][result->_positionInLOD] = result;
        terrain->_voxelBlocksMap[result->_id] = std::move(block);

        return result;
    }

    void iVoxelTerrainSystem::discoverBlocks(iVoxelTerrainComponentPtr terrain, const iaVector3I &observerPosition)
    {
        const int64 lodFactor = static_cast<int64>(1LL << terrain->_lowestLOD);
        const int64 worldBlockSize = iVoxelBlock::VOXEL_BLOCK_SIZE * lodFactor;

        bool centersMoved = terrain->_dirtyDiscovery || _discoveryCenters.size() != terrain->_lastDiscoveryCenters.size();
        for (size_t i = 0; !centersMoved && i < _discoveryCenters.size(); ++i)
        {
            centersMoved = _discoveryCenters[i].distance2(terrain->_lastDiscoveryCenters[i]) > worldBlockSize * worldBlockSize;
        }

        if (centersMoved)
        {
            terrain->_dirtyDiscovery = false;
            terrain->_lastDiscoveryPosition = observerPosition;
            terrain->_lastDiscoveryCenters = _discoveryCenters;

            auto voxelBlocksToDelete = terrain->_voxelBlocks[terrain->_lowestLOD];
            auto &voxelBlocks = terrain->_voxelBlocks[terrain->_lowestLOD];
            iaVector3I voxelBlockPosition;

            for (const auto &discoveryCenter : _discoveryCenters)
            {
                iaVector3I center = floorDiv(discoveryCenter, worldBlockSize);

                iaVector3I start(center);
                start._x -= terrain->_voxelBlockDiscoveryDistance._x;
                start._y -= terrain->_voxelBlockDiscoveryDistance._y;
                start._z -= terrain->_voxelBlockDiscoveryDistance._z;

                iaVector3I stop(center);
                stop._x += terrain->_voxelBlockDiscoveryDistance._x;
                stop._y += terrain->_voxelBlockDiscoveryDistance._y;
                stop._z += terrain->_voxelBlockDiscoveryDistance._z;

                start._x = std::max(start._x, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._x, terrain->_minDiscoveryBoundaries._x));
                start._y = std::max(start._y, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._y, terrain->_minDiscoveryBoundaries._y));
                start._z = std::max(start._z, lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._z, terrain->_minDiscoveryBoundaries._z));

                stop._x = std::min(stop._x, terrain->_maxDiscoveryBoundaries._x);
                stop._y = std::min(stop._y, terrain->_maxDiscoveryBoundaries._y);
                stop._z = std::min(stop._z, terrain->_maxDiscoveryBoundaries._z);

                for (int64 voxelBlockX = start._x; voxelBlockX < stop._x; ++voxelBlockX)
                {
                    for (int64 voxelBlockY = start._y; voxelBlockY < stop._y; ++voxelBlockY)
                    {
                        for (int64 voxelBlockZ = start._z; voxelBlockZ < stop._z; ++voxelBlockZ)
                        {
                            voxelBlockPosition.set(voxelBlockX, voxelBlockY, voxelBlockZ);

                            auto blockIter = voxelBlocks.find(voxelBlockPosition);
                            if (blockIter == voxelBlocks.end())
                            {
                                createVoxelBlock(terrain, terrain->_lowestLOD, voxelBlockPosition, 0);
                            }
                            else
                            {
                                auto blockToDeleteIter = voxelBlocksToDelete.find(voxelBlockPosition);
                                if (blockToDeleteIter != voxelBlocksToDelete.end())
                                {
                                    voxelBlocksToDelete.erase(blockToDeleteIter);
                                }
                            }
                        }
                    }
                }
            }

            for (auto &iter : voxelBlocksToDelete)
            {
                collectBlocksToDelete(terrain, iter.second, terrain->_voxelBlocksToDelete);
            }
        }
    }

    void iVoxelTerrainSystem::collectBlocksToDelete(iVoxelTerrainComponentPtr terrain, iVoxelBlock *currentBlock, std::vector<iVoxelBlock *> &dst)
    {
        setNeighboursDirty(terrain, currentBlock);
        detachNeighbours(terrain, currentBlock);

        cancelQueuedVoxelTask(currentBlock->_voxelGenerationTaskID);
        if (cancelQueuedVoxelTask(currentBlock->_meshGenerationTaskID))
        {
            currentBlock->_meshTaskData.reset();
        }
        if (cancelQueuedVoxelTask(currentBlock->_collisionTaskID))
        {
            currentBlock->_collisionTaskData.reset();
            currentBlock->_pendingCollisionMesh = nullptr;
        }

        auto foundBlock = terrain->_voxelBlocks[currentBlock->_lod].find(currentBlock->_positionInLOD);
        if (foundBlock != terrain->_voxelBlocks[currentBlock->_lod].end())
        {
            terrain->_voxelBlocks[currentBlock->_lod].erase(foundBlock);
            dst.push_back(currentBlock);

            for (int i = 0; i < 8; ++i)
            {
                auto child = terrain->_voxelBlocksMap.find(currentBlock->_children[i]);
                if (child != terrain->_voxelBlocksMap.end())
                {
                    collectBlocksToDelete(terrain, child->second.get(), dst);
                }
            }
        }
    }

    void iVoxelTerrainSystem::setInRange(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, bool inRange)
    {
        if (voxelBlock->_inRange != inRange)
        {
            voxelBlock->_inRange = inRange;
            setNeighboursDirty(terrain, voxelBlock);
        }
    }

    void iVoxelTerrainSystem::detachNeighbours(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        static const int opposite[6] = {1, 0, 3, 2, 5, 4};

        for (int i = 0; i < 6; ++i)
        {
            auto neighbour = terrain->_voxelBlocksMap.find(voxelBlock->_neighbours[i]);
            if (neighbour != terrain->_voxelBlocksMap.end())
            {
                neighbour->second->_neighbours[opposite[i]] = iVoxelBlock::INVALID_VOXELBLOCKID;
            }
            voxelBlock->_neighbours[i] = iVoxelBlock::INVALID_VOXELBLOCKID;
        }
    }

    void iVoxelTerrainSystem::attachNeighbours(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        static const iaVector3I offsets[6] = {
            iaVector3I(1, 0, 0),
            iaVector3I(-1, 0, 0),
            iaVector3I(0, 1, 0),
            iaVector3I(0, -1, 0),
            iaVector3I(0, 0, 1),
            iaVector3I(0, 0, -1)};
        static const int opposite[6] = {1, 0, 3, 2, 5, 4};

        const auto &voxelBlocks = terrain->_voxelBlocks[voxelBlock->_lod];

        for (int i = 0; i < 6; ++i)
        {
            if (voxelBlock->_neighbours[i] == iVoxelBlock::INVALID_VOXELBLOCKID)
            {
                iaVector3I neighbourPos = voxelBlock->_positionInLOD;
                neighbourPos += offsets[i];

                auto neighbour = voxelBlocks.find(neighbourPos);
                if (neighbour != voxelBlocks.end())
                {
                    voxelBlock->_neighbours[i] = neighbour->second->_id;
                    neighbour->second->_neighbours[opposite[i]] = voxelBlock->_id;
                }
            }
        }
    }

    void iVoxelTerrainSystem::updateBlock(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, const iaVector3I &observerPosition)
    {
        if (voxelBlock->_state == iVoxelBlockState::Empty)
        {
            if (!voxelBlock->_voxelOperations.empty())
            {
                voxelBlock->_voxelData = std::make_shared<iVoxelData>();
                voxelBlock->_voxelData->setClearValue(0);
                voxelBlock->_voxelBlockInfo->_voxelData = voxelBlock->_voxelData.get();
                voxelBlock->_voxelData->initData(voxelBlock->_voxelBlockInfo->_size, voxelBlock->_voxelBlockInfo->_size, voxelBlock->_voxelBlockInfo->_size);

                voxelBlock->_voxelBlockInfo->_transition = true;
                voxelBlock->_state = iVoxelBlockState::GeneratingVoxel;
            }
            else
            {
                return;
            }
        }

        iaVector3I distance = observerPosition;
        distance = floorDiv(distance, static_cast<int64>(voxelBlock->_size));
        if (iTaskManager::isInstantiated())
        {
            if (voxelBlock->_voxelGenerationTaskID != iTask::INVALID_TASK_ID || voxelBlock->_meshGenerationTaskID != iTask::INVALID_TASK_ID)
            {
                const iaVector3I observerBlock = floorDiv(observerPosition, static_cast<int64>(voxelBlock->_size));
                const int64 taskDistance = std::max(std::abs(observerBlock._x - voxelBlock->_positionInLOD._x),
                                                    std::max(std::abs(observerBlock._y - voxelBlock->_positionInLOD._y),
                                                             std::abs(observerBlock._z - voxelBlock->_positionInLOD._z)));
                const uint32 priority = calcVoxelTaskPriority(terrain->_lowestLOD, voxelBlock->_lod, taskDistance);
                iTaskManager::getInstance().setTaskPriority(voxelBlock->_voxelGenerationTaskID, priority);
                iTaskManager::getInstance().setTaskPriority(voxelBlock->_meshGenerationTaskID, priority);
            }
        }
        distance -= voxelBlock->_positionInLOD;
        distance._x = std::abs(distance._x);
        distance._y = std::abs(distance._y);
        distance._z = std::abs(distance._z);

        bool inRange = false;

        if (voxelBlock->_lod == terrain->_lowestLOD)
        {
            if (distance._x <= terrain->_voxelBlockDiscoveryDistance._x &&
                distance._y <= terrain->_voxelBlockDiscoveryDistance._y &&
                distance._z <= terrain->_voxelBlockDiscoveryDistance._z)
            {
                inRange = true;
            }
        }

        const int64 chebyshev = std::max(distance._x, std::max(distance._y, distance._z));
        bool refined = false;
        if (voxelBlock->_lod == terrain->_lowestLOD)
        {
            refined = true;
        }
        else if (voxelBlock->_lod > 0 && voxelBlock->_inRange)
        {
            const int64 threshold = voxelBlock->_refined ? terrain->_lodRingRadius + 1 : terrain->_lodRingRadius;
            refined = chebyshev <= threshold;
        }
        voxelBlock->_refined = refined;

        if (voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID)
        {
            const bool childrenInRange = refined;

            for (int i = 0; i < 8; ++i)
            {
                auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
                if (childIter != terrain->_voxelBlocksMap.end())
                {
                    iVoxelBlock *child = childIter->second.get();
                    setInRange(terrain, child, childrenInRange);
                }
            }
        }

        if (voxelBlock->_lod == terrain->_lowestLOD)
        {
            setInRange(terrain, voxelBlock, inRange);
        }

        switch (voxelBlock->_state)
        {
        case iVoxelBlockState::Initial:
            if (voxelBlock->_inRange || voxelBlock->_collisionNeeded || voxelBlock->_lod == terrain->_lowestLOD)
            {
                voxelBlock->_state = iVoxelBlockState::Setup;
            }
            break;

        case iVoxelBlockState::Setup:
        {
            if (voxelBlock->_voxelBlockInfo == nullptr && terrain->_generateVoxelsDelegate.isValid())
            {
                voxelBlock->_voxelData = std::make_shared<iVoxelData>();
                voxelBlock->_voxelData->setClearValue(0);

                voxelBlock->_voxelBlockInfo = std::make_shared<iVoxelBlockInfo>();
                voxelBlock->_voxelBlockInfo->_size = iVoxelBlock::VOXEL_BLOCK_SIZE + iVoxelBlock::VOXEL_BLOCK_OVERLAP;
                voxelBlock->_voxelBlockInfo->_positionInLOD = voxelBlock->_positionInLOD;
                voxelBlock->_voxelBlockInfo->_voxelData = voxelBlock->_voxelData.get();
                voxelBlock->_voxelBlockInfo->_lodOffset = iContouringCubes::calcLODOffset(voxelBlock->_lod);
                voxelBlock->_voxelBlockInfo->_lod = voxelBlock->_lod;

                // coarse LODs first, and within a LOD the blocks nearest to the observer first
                const uint32 priority = calcVoxelTaskPriority(terrain->_lowestLOD, voxelBlock->_lod, chebyshev);

                auto *task = new iTaskGenerateVoxels(voxelBlock->_voxelBlockInfo, voxelBlock->_voxelData, priority, terrain->_generateVoxelsDelegate);
                if (terrain->usesBuiltInTerrainGenerator())
                {
                    task->setTerrainGenerator(terrain->_activeTerrainGenerator);
                }
                task->setIsoLevel(terrain->_isoLevel);
                voxelBlock->_voxelGenerationTaskID = iTaskManager::getInstance().addTask(task);
                voxelBlock->_state = iVoxelBlockState::GeneratingVoxel;
            }
        }
        break;

        case iVoxelBlockState::GeneratingVoxel:
        {
            iTask *task = iTaskManager::getInstance().getTask(voxelBlock->_voxelGenerationTaskID);
            if (task == nullptr)
            {
                voxelBlock->_voxelGenerationTaskID = iTask::INVALID_TASK_ID;

                if (!voxelBlock->_voxelBlockInfo->_transition)
                {
                    voxelBlock->_voxelData.reset();
                    voxelBlock->_voxelBlockInfo->_voxelData = nullptr;
                    voxelBlock->_state = iVoxelBlockState::Empty;
                }
                else
                {
                    if (voxelBlock->_lod != 0)
                    {
                        if (voxelBlock->_children[0] == iVoxelBlock::INVALID_VOXELBLOCKID)
                        {
                            const uint32 childLOD = voxelBlock->_lod - 1;
                            iaVector3I positionInLOD = voxelBlock->_positionInLOD;
                            positionInLOD *= 2;

                            for (uint8 i = 0; i < 8; ++i)
                            {
                                iVoxelBlock *child = createVoxelBlock(terrain, childLOD, positionInLOD, i);
                                voxelBlock->_children[i] = child->_id;
                                child->_parent = voxelBlock->_id;
                            }

                            //   4-----5
                            //  /|    /|
                            // 7-----6 |
                            // | 0---|-1
                            // |/    |/
                            // 3-----2

                            auto &blocks = terrain->_voxelBlocksMap;
                            blocks[voxelBlock->_children[0]]->_neighbours[0] = voxelBlock->_children[1];
                            blocks[voxelBlock->_children[1]]->_neighbours[1] = voxelBlock->_children[0];

                            blocks[voxelBlock->_children[3]]->_neighbours[0] = voxelBlock->_children[2];
                            blocks[voxelBlock->_children[2]]->_neighbours[1] = voxelBlock->_children[3];

                            blocks[voxelBlock->_children[4]]->_neighbours[0] = voxelBlock->_children[5];
                            blocks[voxelBlock->_children[5]]->_neighbours[1] = voxelBlock->_children[4];

                            blocks[voxelBlock->_children[7]]->_neighbours[0] = voxelBlock->_children[6];
                            blocks[voxelBlock->_children[6]]->_neighbours[1] = voxelBlock->_children[7];

                            blocks[voxelBlock->_children[0]]->_neighbours[2] = voxelBlock->_children[4];
                            blocks[voxelBlock->_children[4]]->_neighbours[3] = voxelBlock->_children[0];

                            blocks[voxelBlock->_children[1]]->_neighbours[2] = voxelBlock->_children[5];
                            blocks[voxelBlock->_children[5]]->_neighbours[3] = voxelBlock->_children[1];

                            blocks[voxelBlock->_children[2]]->_neighbours[2] = voxelBlock->_children[6];
                            blocks[voxelBlock->_children[6]]->_neighbours[3] = voxelBlock->_children[2];

                            blocks[voxelBlock->_children[3]]->_neighbours[2] = voxelBlock->_children[7];
                            blocks[voxelBlock->_children[7]]->_neighbours[3] = voxelBlock->_children[3];

                            blocks[voxelBlock->_children[0]]->_neighbours[4] = voxelBlock->_children[3];
                            blocks[voxelBlock->_children[3]]->_neighbours[5] = voxelBlock->_children[0];

                            blocks[voxelBlock->_children[1]]->_neighbours[4] = voxelBlock->_children[2];
                            blocks[voxelBlock->_children[2]]->_neighbours[5] = voxelBlock->_children[1];

                            blocks[voxelBlock->_children[4]]->_neighbours[4] = voxelBlock->_children[7];
                            blocks[voxelBlock->_children[7]]->_neighbours[5] = voxelBlock->_children[4];

                            blocks[voxelBlock->_children[5]]->_neighbours[4] = voxelBlock->_children[6];
                            blocks[voxelBlock->_children[6]]->_neighbours[5] = voxelBlock->_children[5];

                            for (int i = 0; i < 8; ++i)
                            {
                                attachNeighbours(terrain, blocks[voxelBlock->_children[i]].get());
                            }
                        }
                    }

                    if (voxelBlock->_lod == terrain->_lowestLOD)
                    {
                        voxelBlock->_state = iVoxelBlockState::Ready; // cannot generate mesh for lowest lod
                    }
                    else
                    {
                        if (!voxelBlock->_voxelOperations.empty())
                        {
                            voxelBlock->_state = iVoxelBlockState::Ready;
                        }
                        else
                        {
                            voxelBlock->_state = iVoxelBlockState::GeneratingMesh;
                        }
                    }
                }
            }
        }
        break;

        case iVoxelBlockState::GeneratingMesh:
            updateMesh(scene, terrainEntity, terrain, voxelBlock, observerPosition);
            break;

        case iVoxelBlockState::Ready:
        {
            if (voxelBlock->_inRange)
            {
                if (voxelBlock->_dirtyNeighbours)
                {
                    const uint8 neighborsLOD = calcLODTransition(terrain, voxelBlock);
                    if (voxelBlock->_neighboursLOD != neighborsLOD)
                    {
                        voxelBlock->_neighboursLOD = neighborsLOD;
                        voxelBlock->_dirty = true;
                    }

                    voxelBlock->_dirtyNeighbours = false;
                }
            }

            if (!voxelBlock->_voxelOperations.empty())
            {
                for (const auto &op : voxelBlock->_voxelOperations)
                {
                    op->apply(voxelBlock);
                }

                voxelBlock->_dirty = true;

                if (voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID)
                {
                    const int64 lodFactor = static_cast<int64>(1LL << (voxelBlock->_lod - 1));
                    const int64 halfVoxelBlockSize = (iVoxelBlock::VOXEL_BLOCK_SIZE + iVoxelBlock::VOXEL_BLOCK_OVERLAP) / 2 * lodFactor;

                    for (int i = 0; i < 8; ++i)
                    {
                        auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
                        if (childIter == terrain->_voxelBlocksMap.end())
                        {
                            continue;
                        }

                        iVoxelBlock *child = childIter->second.get();

                        iAABoxI box;
                        box._halfWidths.set(halfVoxelBlockSize, halfVoxelBlockSize, halfVoxelBlockSize);
                        box._center = child->_positionInLOD * iVoxelBlock::VOXEL_BLOCK_SIZE;
                        box._center *= lodFactor;
                        box._center._x += halfVoxelBlockSize;
                        box._center._y += halfVoxelBlockSize;
                        box._center._z += halfVoxelBlockSize;

                        iAABoxI opbox;
                        for (const auto &op : voxelBlock->_voxelOperations)
                        {
                            op->getBoundings(opbox);
                            if (iIntersection::intersects(opbox, box))
                            {
                                child->_voxelOperations.push_back(op);
                            }
                        }
                    }
                }

                voxelBlock->_voxelOperations.clear();
            }

            if (voxelBlock->_dirty && voxelBlock->_lod != terrain->_lowestLOD)
            {
                if (voxelBlock->_meshGenerationTaskID == iTask::INVALID_TASK_ID)
                {
                    voxelBlock->_state = iVoxelBlockState::GeneratingMesh;
                    voxelBlock->_dirty = false;
                }
            }
        }
        break;
        }

        if (voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID)
        {
            for (int i = 0; i < 8; ++i)
            {
                auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
                if (childIter != terrain->_voxelBlocksMap.end())
                {
                    updateBlock(scene, terrainEntity, terrain, childIter->second.get(), observerPosition);
                }
            }
        }
    }

    bool iVoxelTerrainSystem::setBlockEntityActive(iEntityScenePtr scene, iVoxelBlock *voxelBlock, bool active)
    {
        if (!voxelBlock->_entityID.isValid())
        {
            return false;
        }

        iEntityPtr blockEntity = scene->getEntity(voxelBlock->_entityID);
        if (blockEntity != nullptr && blockEntity->isLocallyActive() != active)
        {
            blockEntity->setActive(active);
            return active;
        }

        return false;
    }

    bool iVoxelTerrainSystem::isBlockDrawable(iEntityScenePtr scene, const iVoxelBlock *voxelBlock)
    {
        if (!voxelBlock->_entityID.isValid())
        {
            return false;
        }

        iEntityPtr blockEntity = scene->getEntity(voxelBlock->_entityID);
        if (blockEntity == nullptr)
        {
            return false;
        }

        auto meshRender = blockEntity->getComponent<iMeshRenderComponent>();
        if (meshRender == nullptr ||
            (meshRender->getState() != iEntityComponentState::Active && meshRender->getState() != iEntityComponentState::Inactive))
        {
            return false;
        }

        if (scene->hasOctree())
        {
            auto octree = blockEntity->getComponent<iOctreeComponent>();
            if (octree == nullptr ||
                (octree->getState() != iEntityComponentState::Active && octree->getState() != iEntityComponentState::Inactive))
            {
                return false;
            }
        }

        return true;
    }

    bool iVoxelTerrainSystem::canShowChildren(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        if (voxelBlock->_lod >= terrain->_lowestLOD)
        {
            return true;
        }

        const int64 extentScale = static_cast<int64>(1LL << (terrain->_lowestLOD - voxelBlock->_lod));
        const auto &blocks = terrain->_voxelBlocks[voxelBlock->_lod];

        for (int64 dx = -1; dx <= 1; ++dx)
        {
            for (int64 dy = -1; dy <= 1; ++dy)
            {
                for (int64 dz = -1; dz <= 1; ++dz)
                {
                    if (dx == 0 && dy == 0 && dz == 0)
                    {
                        continue;
                    }

                    const iaVector3I position = voxelBlock->_positionInLOD + iaVector3I(dx, dy, dz);
                    if (position._x < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._x, terrain->_minDiscoveryBoundaries._x) * extentScale ||
                        position._y < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._y, terrain->_minDiscoveryBoundaries._y) * extentScale ||
                        position._z < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._z, terrain->_minDiscoveryBoundaries._z) * extentScale ||
                        position._x >= terrain->_maxDiscoveryBoundaries._x * extentScale ||
                        position._y >= terrain->_maxDiscoveryBoundaries._y * extentScale ||
                        position._z >= terrain->_maxDiscoveryBoundaries._z * extentScale)
                    {
                        continue;
                    }

                    auto neighbourIter = blocks.find(position);
                    if (neighbourIter == blocks.end())
                    {
                        bool coveredByEmpty = false;
                        for (uint32 ancLod = voxelBlock->_lod + 1; ancLod <= terrain->_lowestLOD; ++ancLod)
                        {
                            const uint32 shift = ancLod - voxelBlock->_lod;
                            const iaVector3I ancPos(position._x >> shift, position._y >> shift, position._z >> shift);
                            auto ancIter = terrain->_voxelBlocks[ancLod].find(ancPos);
                            if (ancIter != terrain->_voxelBlocks[ancLod].end())
                            {
                                if (ancIter->second->_state == iVoxelBlockState::Empty)
                                {
                                    bool ancVisible = true;
                                    uint64 pId = ancIter->second->_parent;
                                    while (pId != iVoxelBlock::INVALID_VOXELBLOCKID)
                                    {
                                        auto pIter = terrain->_voxelBlocksMap.find(pId);
                                        if (pIter == terrain->_voxelBlocksMap.end() || !pIter->second->_childrenShown)
                                        {
                                            ancVisible = false;
                                            break;
                                        }
                                        pId = pIter->second->_parent;
                                    }
                                    if (ancVisible)
                                    {
                                        coveredByEmpty = true;
                                    }
                                }
                                break;
                            }
                        }
                        if (coveredByEmpty)
                        {
                            continue;
                        }
                        return false;
                    }

                    const iVoxelBlock *neighbour = neighbourIter->second;
                    if (!neighbour->_inRange)
                    {
                        return false;
                    }

                    auto parentIter = terrain->_voxelBlocksMap.find(neighbour->_parent);
                    if (parentIter == terrain->_voxelBlocksMap.end() || !parentIter->second->_childrenShown)
                    {
                        return false;
                    }
                }
            }
        }

        return true;
    }

    void iVoxelTerrainSystem::updateVisibility(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain)
    {
        bool activatedAny = false;
        // coarse LODs first so that parents have decided before their children and neighbours
        for (int64 lod = static_cast<int64>(terrain->_lowestLOD); lod >= 0; --lod)
        {
            for (auto &pair : terrain->_voxelBlocks[lod])
            {
                if (updateBlockVisibility(scene, terrain, pair.second, true))
                {
                    activatedAny = true;
                }
            }
        }

        if (activatedAny)
        {
            iEntityTransformTraverser traverser;
            traverser.traverse(scene);
        }
    }

    bool iVoxelTerrainSystem::updateBlockVisibility(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, bool ancestorsShown)
    {
        if (voxelBlock->_lod != terrain->_lowestLOD)
        {
            auto parentIter = terrain->_voxelBlocksMap.find(voxelBlock->_parent);
            ancestorsShown = parentIter != terrain->_voxelBlocksMap.end() && parentIter->second->_childrenShown &&
                             ancestorsShown;
        }

        voxelBlock->_childrenShown = false;

        if (!ancestorsShown)
        {
            setBlockEntityActive(scene, voxelBlock, false);
            return false;
        }

        if (voxelBlock->_state == iVoxelBlockState::Empty)
        {
            setBlockEntityActive(scene, voxelBlock, false);
            return false;
        }

        const bool isTopLevel = voxelBlock->_lod == terrain->_lowestLOD;
        const bool hasMesh = voxelBlock->_entityID.isValid() && scene->getEntity(voxelBlock->_entityID) != nullptr;
        const bool isFinished = (voxelBlock->_state == iVoxelBlockState::Ready || voxelBlock->_state == iVoxelBlockState::Empty) &&
                                (!hasMesh || isBlockDrawable(scene, voxelBlock));

        const bool hasChildren = voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID;
        bool allChildrenFinished = hasChildren;
        bool anyChildDrawn = false;
        for (int i = 0; hasChildren && i < 8; ++i)
        {
            auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
            if (childIter == terrain->_voxelBlocksMap.end())
            {
                allChildrenFinished = false;
                continue;
            }

            const iVoxelBlock *child = childIter->second.get();
            bool childFinished =
                child->_state == iVoxelBlockState::Ready ||
                child->_state == iVoxelBlockState::Empty ||
                (child->_state == iVoxelBlockState::GeneratingMesh && child->_entityID.isValid());
            
            if (childFinished && child->_entityID.isValid() && !isBlockDrawable(scene, child))
            {
                childFinished = false;
            }

            if (!childFinished)
            {
                allChildrenFinished = false;
            }

            if (child->_entityID.isValid())
            {
                iEntityPtr childEntity = scene->getEntity(child->_entityID);
                if (childEntity != nullptr && childEntity->isLocallyActive())
                {
                    anyChildDrawn = true;
                }
            }
        }

        if (voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID)
        {
            for (int i = 0; i < 8; ++i)
            {
                auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
                if (childIter != terrain->_voxelBlocksMap.end() && childIter->second->_childrenShown)
                {
                    anyChildDrawn = true;
                }
            }
        }

        bool showChildren = false;
        if (voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID)
        {
            if (voxelBlock->_refined || isTopLevel)
            {
                showChildren = allChildrenFinished;
            }
            else
            {
                showChildren = !isFinished && (anyChildDrawn || allChildrenFinished);
            }

            if (showChildren && !canShowChildren(terrain, voxelBlock))
            {
                if (isFinished || !anyChildDrawn)
                {
                    showChildren = false;
                }
            }

            if (isTopLevel && !showChildren && allChildrenFinished && canShowChildren(terrain, voxelBlock))
            {
                showChildren = true;
            }
        }

        voxelBlock->_childrenShown = showChildren;

        if (showChildren || isTopLevel)
        {
            return setBlockEntityActive(scene, voxelBlock, false);
        }
        else
        {
            return setBlockEntityActive(scene, voxelBlock, hasMesh);
        }
    }

    uint8 iVoxelTerrainSystem::calcLODTransition(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        uint8 result = 0;

        if (voxelBlock->_lod >= terrain->_lowestLOD)
        {
            return result;
        }

        static const iaVector3I offsets[6] = {
            iaVector3I(1, 0, 0),
            iaVector3I(-1, 0, 0),
            iaVector3I(0, 1, 0),
            iaVector3I(0, -1, 0),
            iaVector3I(0, 0, 1),
            iaVector3I(0, 0, -1)};

        static const uint8 masks[6] = {
            HIGHER_NEIGHBOR_LOD_XPOSITIVE,
            HIGHER_NEIGHBOR_LOD_XNEGATIVE,
            HIGHER_NEIGHBOR_LOD_YPOSITIVE,
            HIGHER_NEIGHBOR_LOD_YNEGATIVE,
            HIGHER_NEIGHBOR_LOD_ZPOSITIVE,
            HIGHER_NEIGHBOR_LOD_ZNEGATIVE};

        const int64 extentScale = static_cast<int64>(1LL << (terrain->_lowestLOD - voxelBlock->_lod));
        const int64 maxX = terrain->_maxDiscoveryBoundaries._x * extentScale;
        const int64 maxY = terrain->_maxDiscoveryBoundaries._y * extentScale;
        const int64 maxZ = terrain->_maxDiscoveryBoundaries._z * extentScale;

        for (int i = 0; i < 6; ++i)
        {
            const iaVector3I neighbourPos = voxelBlock->_positionInLOD + offsets[i];
            if (neighbourPos._x < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._x, terrain->_minDiscoveryBoundaries._x) * extentScale ||
                neighbourPos._y < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._y, terrain->_minDiscoveryBoundaries._y) * extentScale ||
                neighbourPos._z < lowerDiscoveryBoundary(terrain->_maxDiscoveryBoundaries._z, terrain->_minDiscoveryBoundaries._z) * extentScale ||
                neighbourPos._x >= maxX || neighbourPos._y >= maxY || neighbourPos._z >= maxZ)
            {
                continue;
            }

            auto neighbour = terrain->_voxelBlocksMap.find(voxelBlock->_neighbours[i]);
            if (neighbour != terrain->_voxelBlocksMap.end())
            {
                if (!neighbour->second->_inRange)
                {
                    result |= masks[i];
                }
            }
            else
            {
                result |= masks[i];
            }
        }

        return result;
    }

    void iVoxelTerrainSystem::updateMesh(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, const iaVector3I &observerPosition)
    {
        if (voxelBlock->_meshGenerationTaskID == iTask::INVALID_TASK_ID)
        {
            if (voxelBlock->_voxelData != nullptr)
            {
                auto parent = terrain->_voxelBlocksMap.find(voxelBlock->_parent);
                if (parent != terrain->_voxelBlocksMap.end() && parent->second->_voxelData != nullptr &&
                    _meshTaskBudget > 0)
                {
                    _meshTaskBudget--;
                    voxelBlock->_mutationCounter++;

                    iaVector3I voxelOffsetToNextLOD(s_childOffsetPosition[voxelBlock->_childAddress]);
                    voxelOffsetToNextLOD *= iVoxelBlock::VOXEL_BLOCK_SIZE / 2;

                    auto taskData = std::make_shared<iVoxelMeshTaskData>();
                    taskData->_voxelData = new iVoxelData();
                    voxelBlock->_voxelData->getCopy(*taskData->_voxelData);

                    taskData->_voxelDataNextLOD = new iVoxelData();
                    parent->second->_voxelData->getCopy(*taskData->_voxelDataNextLOD);

                    taskData->_voxelOffsetToNextLOD = voxelOffsetToNextLOD;
                    taskData->_lod = voxelBlock->_lod;
                    taskData->_neighboursLOD = voxelBlock->_neighboursLOD;
                    taskData->_isoLevel = terrain->_isoLevel;

                    const iaVector3I observerBlock = floorDiv(observerPosition, static_cast<int64>(voxelBlock->_size));
                    const int64 meshDistance = std::max(std::abs(observerBlock._x - voxelBlock->_positionInLOD._x),
                                                        std::max(std::abs(observerBlock._y - voxelBlock->_positionInLOD._y),
                                                                 std::abs(observerBlock._z - voxelBlock->_positionInLOD._z)));
                    
                    const uint32 priority = calcVoxelTaskPriority(terrain->_lowestLOD, voxelBlock->_lod, meshDistance);

                    auto *task = new iTaskGenerateVoxelMesh(taskData, priority);
                    voxelBlock->_meshTaskData = taskData;
                    voxelBlock->_meshGenerationTaskID = iTaskManager::getInstance().addTask(task);
                    voxelBlock->_dirty = false;
                }
            }
        }
        else
        {
            finalizeMesh(scene, terrainEntity, terrain, voxelBlock);
        }
    }

    void iVoxelTerrainSystem::finalizeMesh(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        if (voxelBlock->_meshTaskData == nullptr)
        {
            voxelBlock->_meshGenerationTaskID = iTask::INVALID_TASK_ID;
            voxelBlock->_state = iVoxelBlockState::Ready;
            return;
        }

        if (!voxelBlock->_meshTaskData->_finished.load(std::memory_order_acquire))
        {
            return;
        }

        if (iTaskManager::getInstance().getTask(voxelBlock->_meshGenerationTaskID) != nullptr)
        {
            return;
        }

        iMeshPtr mesh = voxelBlock->_meshTaskData->_mesh;
        voxelBlock->_meshGenerationTaskID = iTask::INVALID_TASK_ID;
        voxelBlock->_meshTaskData.reset();
        voxelBlock->_mesh = mesh;

        if (mesh != nullptr)
        {
            if (!voxelBlock->_entityID.isValid())
            {
                iaString blockName("voxel_block_");
                blockName += iaString::toString(voxelBlock->_positionInLOD._x);
                blockName += "_";
                blockName += iaString::toString(voxelBlock->_positionInLOD._y);
                blockName += "_";
                blockName += iaString::toString(voxelBlock->_positionInLOD._z);
                blockName += "_lod";
                blockName += iaString::toString(voxelBlock->_lod);

                const float64 voxelSize = std::ldexp(1.0, terrain->_voxelSizeExponent);
                const float64 blockSize = static_cast<float64>(voxelBlock->_size) * voxelSize;
                const iaVector3d position(static_cast<float64>(voxelBlock->_positionInLOD._x) * blockSize,
                                          static_cast<float64>(voxelBlock->_positionInLOD._y) * blockSize,
                                          static_cast<float64>(voxelBlock->_positionInLOD._z) * blockSize);

                if (scene->hasOctree())
                {
                    iaMatrixd terrainMatrix;
                    terrainMatrix.identity();
                    auto terrainTransform = terrainEntity->getComponent<iTransformComponent>();
                    if (terrainTransform != nullptr)
                    {
                        terrainMatrix = terrainTransform->getWorldMatrix();
                    }

                    const float64 halfSize = blockSize * 0.5;
                    const iaVector3d worldCenter = terrainMatrix * (position + iaVector3d(halfSize, halfSize, halfSize));
                    if (!iIntersection::intersects(worldCenter, scene->getOctree().getVolume()))
                    {
                        voxelBlock->_state = iVoxelBlockState::Ready;
                        return;
                    }
                }

                iEntityPtr blockEntity = scene->createEntity(blockName);
                blockEntity->setParent(terrainEntity);

                blockEntity->addComponent(new iTransformComponent(position, iaQuaterniond(), iaVector3d(voxelSize, voxelSize, voxelSize)));

                const float64 halfSize = blockSize * 0.5;
                blockEntity->addComponent(new iSphereComponent(blockSize * 0.9, iaVector3d(halfSize, halfSize, halfSize)));

                if (scene->hasOctree())
                {
                    blockEntity->addComponent(new iOctreeComponent());
                }

                auto meshRender = blockEntity->addComponent(new iMeshRenderComponent());
                meshRender->addMesh(mesh, terrain->_material);

                blockEntity->setActive(false);
                voxelBlock->_entityID = blockEntity->getID();
            }
            else
            {
                iEntityPtr blockEntity = scene->getEntity(voxelBlock->_entityID);
                if (blockEntity != nullptr)
                {
                    auto meshRender = blockEntity->getComponent<iMeshRenderComponent>();
                    if (meshRender != nullptr)
                    {
                        meshRender->clearMeshes();
                        meshRender->addMesh(mesh, terrain->_material);
                    }
                }
            }
        }
        else if (voxelBlock->_entityID.isValid())
        {
            scene->destroyEntity(voxelBlock->_entityID);
            voxelBlock->_entityID = iEntityID::getInvalid();
        }

        if (voxelBlock->_lod == 0 && !voxelBlock->_propsPlaced && terrain->_placePropsDelegate.isValid())
        {
            iVoxelBlockPropsInfo info;
            info._min = voxelBlock->_positionInLOD * iVoxelBlock::VOXEL_BLOCK_SIZE;
            info._max = info._min;
            info._max._x += iVoxelBlock::VOXEL_BLOCK_SIZE;
            info._max._y += iVoxelBlock::VOXEL_BLOCK_SIZE;
            info._max._z += iVoxelBlock::VOXEL_BLOCK_SIZE;
            info._terrainEntityID = terrainEntity->getID();
            info._blockEntityID = voxelBlock->_entityID;
            info._sceneID = scene->getID();

            voxelBlock->_propsPlaced = true;
            terrain->_placePropsDelegate(info);
        }

        voxelBlock->_state = iVoxelBlockState::Ready;
    }


    static float64 distanceToInterval(float64 value, float64 min, float64 max)
    {
        if (value < min)
        {
            return min - value;
        }
        if (value > max)
        {
            return value - max;
        }
        return 0.0;
    }

    bool iVoxelTerrainSystem::isInCollisionRange(iVoxelTerrainComponentPtr terrain, const iVoxelBlock *voxelBlock) const
    {
        if (_collisionCenters.empty())
        {
            return false;
        }

        const float64 blockSize = static_cast<float64>(voxelBlock->_size);
        const float64 radius = static_cast<float64>(terrain->_collisionRadius) * static_cast<float64>(iVoxelBlock::VOXEL_BLOCK_SIZE);
        const iaVector3d min(static_cast<float64>(voxelBlock->_positionInLOD._x) * blockSize,
                             static_cast<float64>(voxelBlock->_positionInLOD._y) * blockSize,
                             static_cast<float64>(voxelBlock->_positionInLOD._z) * blockSize);
        const iaVector3d max = min + iaVector3d(blockSize, blockSize, blockSize);

        for (const auto &center : _collisionCenters)
        {
            const float64 dx = distanceToInterval(center._x, min._x, max._x);
            const float64 dy = distanceToInterval(center._y, min._y, max._y);
            const float64 dz = distanceToInterval(center._z, min._z, max._z);
            if (std::max(dx, std::max(dy, dz)) <= radius)
            {
                return true;
            }
        }

        return false;
    }

    void iVoxelTerrainSystem::discardCollisionTaskResult(iVoxelBlock *voxelBlock)
    {
        if (voxelBlock->_collisionTaskData != nullptr && voxelBlock->_collisionTaskData->_collisionConfigID != 0 &&
            iPhysics::isInstantiated())
        {
            iPhysics::getInstance().releaseCollisionConfig(voxelBlock->_collisionTaskData->_collisionConfigID);
            voxelBlock->_collisionTaskData->_collisionConfigID = 0;
        }

        voxelBlock->_collisionTaskData.reset();
        voxelBlock->_pendingCollisionMesh = nullptr;
    }

    void iVoxelTerrainSystem::removeBlockCollision(iEntityScenePtr scene, iVoxelBlock *voxelBlock)
    {
        if (voxelBlock->_collisionEntityID.isValid() && scene != nullptr)
        {
            scene->destroyEntity(voxelBlock->_collisionEntityID);
        }
        voxelBlock->_collisionEntityID = iEntityID::getInvalid();
        voxelBlock->_collisionMesh = nullptr;

        if (voxelBlock->_collisionTaskID != iTask::INVALID_TASK_ID && cancelQueuedVoxelTask(voxelBlock->_collisionTaskID))
        {
            voxelBlock->_collisionTaskData.reset();
            voxelBlock->_pendingCollisionMesh = nullptr;
        }
    }

    void iVoxelTerrainSystem::finalizeBlockCollision(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        if (!voxelBlock->_collisionTaskData->_finished.load(std::memory_order_acquire))
        {
            return;
        }

        if (iTaskManager::getInstance().getTask(voxelBlock->_collisionTaskID) != nullptr)
        {
            return;
        }

        voxelBlock->_collisionTaskID = iTask::INVALID_TASK_ID;
        iMeshPtr mesh = voxelBlock->_pendingCollisionMesh;
        const uint64 configID = voxelBlock->_collisionTaskData->_collisionConfigID;
        voxelBlock->_collisionTaskData->_collisionConfigID = 0;
        voxelBlock->_collisionTaskData.reset();
        voxelBlock->_pendingCollisionMesh = nullptr;

        const bool wanted = terrain->_collisionEnabled && voxelBlock->_collisionNeeded && voxelBlock->_mesh == mesh && mesh != nullptr;
        if (!wanted || configID == 0)
        {
            if (configID != 0 && iPhysics::isInstantiated())
            {
                iPhysics::getInstance().releaseCollisionConfig(configID);
            }
            return;
        }

        const float64 voxelSize = std::ldexp(1.0, terrain->_voxelSizeExponent);
        const float64 blockSize = static_cast<float64>(voxelBlock->_size) * voxelSize;
        const iaVector3d position(static_cast<float64>(voxelBlock->_positionInLOD._x) * blockSize,
                                  static_cast<float64>(voxelBlock->_positionInLOD._y) * blockSize,
                                  static_cast<float64>(voxelBlock->_positionInLOD._z) * blockSize);

        iaString blockName("voxel_block_collision_");
        blockName += iaString::toString(voxelBlock->_positionInLOD._x);
        blockName += "_";
        blockName += iaString::toString(voxelBlock->_positionInLOD._y);
        blockName += "_";
        blockName += iaString::toString(voxelBlock->_positionInLOD._z);

        iEntityPtr collisionEntity = scene->createEntity(blockName);
        collisionEntity->setParent(terrainEntity);
        collisionEntity->addComponent(new iTransformComponent(position, iaQuaterniond(), iaVector3d(voxelSize, voxelSize, voxelSize)));

        auto physBody = collisionEntity->addComponent(new iPhysicsBodyComponent());
        physBody->setMass(0.0);
        physBody->setMaterial(static_cast<int64>(terrain->_physicsMaterialID));
        physBody->addMesh(mesh, static_cast<int64>(terrain->_physicsMaterialID));
        physBody->finalizeCollision(false);

        if (voxelBlock->_collisionEntityID.isValid())
        {
            scene->destroyEntity(voxelBlock->_collisionEntityID);
        }
        voxelBlock->_collisionEntityID = collisionEntity->getID();
        voxelBlock->_collisionMesh = mesh;

        iPhysics::getInstance().releaseCollisionConfig(configID);
    }

    void iVoxelTerrainSystem::updateBlockCollision(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        if (voxelBlock->_collisionTaskID != iTask::INVALID_TASK_ID)
        {
            finalizeBlockCollision(scene, terrainEntity, terrain, voxelBlock);
        }

        if (voxelBlock->_collisionEntityID.isValid())
        {
            iEntityPtr collisionEntity = scene->getEntity(voxelBlock->_collisionEntityID);
            if (collisionEntity != nullptr)
            {
                auto body = collisionEntity->getComponent<iPhysicsBodyComponent>();
                auto transform = collisionEntity->getComponent<iTransformComponent>();
                if (body != nullptr && transform != nullptr && body->isInitialized() && iPhysics::getInstance().isBody(body->getBodyID()))
                {
                    iPhysicsBody *physicsBody = iPhysics::getInstance().getBody(body->getBodyID());
                    iaMatrixd bodyMatrix;
                    physicsBody->getMatrix(bodyMatrix);
                    if (bodyMatrix != transform->getWorldMatrix())
                    {
                        physicsBody->setMatrix(transform->getWorldMatrix());
                    }
                }
            }
        }

        const bool wanted = terrain->_collisionEnabled && voxelBlock->_collisionNeeded && voxelBlock->_mesh != nullptr &&
                            voxelBlock->_mesh->hasRawData() && iPhysics::isInstantiated();

        if (!wanted)
        {
            if (voxelBlock->_collisionEntityID.isValid())
            {
                scene->destroyEntity(voxelBlock->_collisionEntityID);
                voxelBlock->_collisionEntityID = iEntityID::getInvalid();
                voxelBlock->_collisionMesh = nullptr;
            }
            return;
        }

        if (voxelBlock->_collisionMesh == voxelBlock->_mesh && voxelBlock->_collisionEntityID.isValid())
        {
            return;
        }

        if (voxelBlock->_collisionTaskID != iTask::INVALID_TASK_ID || _collisionTaskBudget <= 0 || !iTaskManager::isInstantiated())
        {
            return;
        }

        _collisionTaskBudget--;
        auto taskData = std::make_shared<iVoxelCollisionTaskData>();
        taskData->_mesh = voxelBlock->_mesh;
        taskData->_materialID = static_cast<int64>(terrain->_physicsMaterialID);
        voxelBlock->_collisionTaskData = taskData;
        voxelBlock->_pendingCollisionMesh = voxelBlock->_mesh;
        voxelBlock->_collisionTaskID = iTaskManager::getInstance().addTask(new iTaskGenerateVoxelCollision(taskData, 0));
    }

    void iVoxelTerrainSystem::updateCollisions(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain)
    {
        if (terrain->_voxelBlocks.empty())
        {
            return;
        }

        for (auto &pair : terrain->_voxelBlocks[0])
        {
            updateBlockCollision(scene, terrainEntity, terrain, pair.second);
        }
    }

} // namespace igor
