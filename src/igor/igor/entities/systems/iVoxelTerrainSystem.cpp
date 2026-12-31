// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iVoxelTerrainSystem.h>

#include <igor/data/iIntersection.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/iEntityScene.h>
#include <igor/generation/iContouringCubes.h>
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
    namespace
    {
        const iaVector3I s_childOffsetPosition[8] = {
            iaVector3I(0, 0, 0),
            iaVector3I(1, 0, 0),
            iaVector3I(1, 0, 1),
            iaVector3I(0, 0, 1),
            iaVector3I(0, 1, 0),
            iaVector3I(1, 1, 0),
            iaVector3I(1, 1, 1),
            iaVector3I(0, 1, 1)};
    } // namespace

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
        return iEntitySystemStage::Update;
    }

    void iVoxelTerrainSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        iEntityScenePtr scene = context._scene;
        if (scene == nullptr)
        {
            return;
        }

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

    void iVoxelTerrainSystem::updateTerrain(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain)
    {
        deleteBlocks(scene, terrain);

        if (terrain->_observer.isValid())
        {
            iEntityPtr observer = scene->getEntity(terrain->_observer);
            if (observer != nullptr)
            {
                iaVector3d observerWorldPos;
                auto observerTransform = observer->getComponent<iTransformComponent>();
                if (observerTransform != nullptr)
                {
                    observerWorldPos = observerTransform->getWorldPosition();
                }

                // convert observer position into terrain-local space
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

                // terrain-local world units to voxel coordinates
                // exact for powers of two
                localPos *= std::ldexp(1.0, -terrain->_voxelSizeExponent);

                const iaVector3I observerPosition = localPos.convert<int64>();

                discoverBlocks(terrain, observerPosition);
                updateBlocks(scene, terrainEntity, terrain, observerPosition);
            }
        }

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
        min /= worldBlockSize;
        max /= worldBlockSize;

        if (min._x < 0)
        {
            min._x = 0;
        }
        if (min._y < 0)
        {
            min._y = 0;
        }
        if (min._z < 0)
        {
            min._z = 0;
        }

        if (max._x > terrain->_maxDiscoveryBoundaries._x)
        {
            max._x = terrain->_maxDiscoveryBoundaries._x;
        }
        if (max._y > terrain->_maxDiscoveryBoundaries._y)
        {
            max._y = terrain->_maxDiscoveryBoundaries._y;
        }
        if (max._z > terrain->_maxDiscoveryBoundaries._z)
        {
            max._z = terrain->_maxDiscoveryBoundaries._z;
        }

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

        if (terrain->_dirtyDiscovery || observerPosition.distance2(terrain->_lastDiscoveryPosition) > worldBlockSize * worldBlockSize)
        {
            terrain->_dirtyDiscovery = false;
            terrain->_lastDiscoveryPosition = observerPosition;

            iaVector3I center = observerPosition;
            center /= worldBlockSize;

            iaVector3I start(center);
            start._x -= terrain->_voxelBlockDiscoveryDistance;
            start._y -= terrain->_voxelBlockDiscoveryDistance;
            start._z -= terrain->_voxelBlockDiscoveryDistance;

            iaVector3I stop(center);
            stop._x += terrain->_voxelBlockDiscoveryDistance;
            stop._y += terrain->_voxelBlockDiscoveryDistance;
            stop._z += terrain->_voxelBlockDiscoveryDistance;

            if (start._x < 0)
            {
                start._x = 0;
            }
            if (start._y < 0)
            {
                start._y = 0;
            }
            if (start._z < 0)
            {
                start._z = 0;
            }

            if (stop._x > terrain->_maxDiscoveryBoundaries._x)
            {
                stop._x = terrain->_maxDiscoveryBoundaries._x;
            }
            if (stop._y > terrain->_maxDiscoveryBoundaries._y)
            {
                stop._y = terrain->_maxDiscoveryBoundaries._y;
            }
            if (stop._z > terrain->_maxDiscoveryBoundaries._z)
            {
                stop._z = terrain->_maxDiscoveryBoundaries._z;
            }

            auto voxelBlocksToDelete = terrain->_voxelBlocks[terrain->_lowestLOD];
            auto &voxelBlocks = terrain->_voxelBlocks[terrain->_lowestLOD];
            iaVector3I voxelBlockPosition;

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

            for (auto &iter : voxelBlocksToDelete)
            {
                collectBlocksToDelete(terrain, iter.second, terrain->_voxelBlocksToDelete);
            }
        }
    }

    void iVoxelTerrainSystem::collectBlocksToDelete(iVoxelTerrainComponentPtr terrain, iVoxelBlock *currentBlock, std::vector<iVoxelBlock *> &dst)
    {
        // surviving neighbours have to recompute their neighbour LOD mask, otherwise they keep
        // stitching towards a block that no longer exists (or miss a transition that is now needed)
        setNeighboursDirty(terrain, currentBlock);
        detachNeighbours(terrain, currentBlock);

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

        // distance in tiles of current lod in all three dimensions
        iaVector3I distance = observerPosition;
        distance /= voxelBlock->_size;
        distance -= voxelBlock->_positionInLOD;
        distance._x = std::abs(distance._x);
        distance._y = std::abs(distance._y);
        distance._z = std::abs(distance._z);

        bool inRange = false;

        if (voxelBlock->_lod == terrain->_lowestLOD)
        {
            if (distance._x <= terrain->_voxelBlockDiscoveryDistance &&
                distance._y <= terrain->_voxelBlockDiscoveryDistance &&
                distance._z <= terrain->_voxelBlockDiscoveryDistance)
            {
                inRange = true;
            }
        }

        // clipmap ring rule: a block is refined (its children are shown instead of itself) if its Chebyshev
        // distance to the observer's block at its own LOD is at most R. Top-level blocks are always refined,
        // because they are never meshed, and LOD 0 blocks are never refined.
        // Hysteresis: a refined block only becomes un-refined once the distance exceeds R + 1. The band is applied
        // at every LOD alike, so the refined region at LOD k-1 still ends at least one block (of LOD k-1) inside the
        // refined region at LOD k, and adjacent leaves never differ by more than one LOD.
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
            // children are in range exactly if their parent is refined
            const bool childrenInRange = refined;

            for (int i = 0; i < 8; ++i)
            {
                auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
                if (childIter != terrain->_voxelBlocksMap.end())
                {
                    setInRange(terrain, childIter->second.get(), childrenInRange);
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
            // every in-range block gets generated (top-level blocks are always generated so they can create children)
            if (voxelBlock->_inRange || voxelBlock->_lod == terrain->_lowestLOD)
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
                const uint32 priority = (terrain->_lowestLOD - voxelBlock->_lod) * 100 + static_cast<uint32>(std::min<int64>(chebyshev, 99));

                auto *task = new iTaskGenerateVoxels(voxelBlock->_voxelBlockInfo, voxelBlock->_voxelData, priority, terrain->_generateVoxelsDelegate);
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

    void iVoxelTerrainSystem::setBlockEntityActive(iEntityScenePtr scene, iVoxelBlock *voxelBlock, bool active)
    {
        if (!voxelBlock->_entityID.isValid())
        {
            return;
        }

        iEntityPtr blockEntity = scene->getEntity(voxelBlock->_entityID);
        if (blockEntity != nullptr && blockEntity->isLocallyActive() != active)
        {
            blockEntity->setActive(active);
        }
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

        // components of a newly created entity are loaded later, when the scene flushes its queues in the
        // System stage. Until then the block is not in the octree and the mesh render system cannot draw it.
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
        // A block B at LOD k shows children of LOD k-1. Those children touch a leaf two LODs coarser (LOD k+1)
        // exactly if some block N of LOD k that touches B (by face, edge or corner) is not represented at LOD k,
        // i.e. N does not exist, is not in range, or its parent does not show its children (so an ancestor of N
        // is the visible leaf). Therefore B may only show its children if every such N exists, is in range and
        // its parent shows its children. Blocks outside the discovery boundaries have no terrain and are ignored.
        // Because parents are decided before their children (coarse LODs first), and a parent only shows children
        // if it is in range itself, this also holds while blocks are still loading: a child is only ever shown
        // next to blocks that are represented at its own LOD or one level coarser.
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
                    if (position._x < 0 || position._y < 0 || position._z < 0 ||
                        position._x >= terrain->_maxDiscoveryBoundaries._x * extentScale ||
                        position._y >= terrain->_maxDiscoveryBoundaries._y * extentScale ||
                        position._z >= terrain->_maxDiscoveryBoundaries._z * extentScale)
                    {
                        continue;
                    }

                    auto neighbourIter = blocks.find(position);
                    if (neighbourIter == blocks.end())
                    {
                        // An Empty ancestor never creates children and draws no mesh, so it cannot form a seam.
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
        // coarse LODs first so that parents have decided before their children and neighbours
        for (int64 lod = static_cast<int64>(terrain->_lowestLOD); lod >= 0; --lod)
        {
            for (auto &pair : terrain->_voxelBlocks[lod])
            {
                updateBlockVisibility(scene, terrain, pair.second, true);
            }
        }
    }

    void iVoxelTerrainSystem::updateBlockVisibility(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, bool ancestorsShown)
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
            return;
        }

        if (voxelBlock->_state == iVoxelBlockState::Empty)
        {
            // empty blocks have no children and no mesh, they cover their volume with nothing
            setBlockEntityActive(scene, voxelBlock, false);
            return;
        }

        const bool isTopLevel = voxelBlock->_lod == terrain->_lowestLOD;
        const bool hasMesh = voxelBlock->_entityID.isValid() && scene->getEntity(voxelBlock->_entityID) != nullptr;
        // finished for display: generated, and if it has a mesh, that mesh can actually be drawn
        const bool isFinished = (voxelBlock->_state == iVoxelBlockState::Ready || voxelBlock->_state == iVoxelBlockState::Empty) &&
                                (!hasMesh || isBlockDrawable(scene, voxelBlock));

        bool allChildrenFinished = voxelBlock->_children[0] != iVoxelBlock::INVALID_VOXELBLOCKID;
        bool anyChildDrawn = false;
        for (int i = 0; i < 8 && allChildrenFinished; ++i)
        {
            auto childIter = terrain->_voxelBlocksMap.find(voxelBlock->_children[i]);
            if (childIter == terrain->_voxelBlocksMap.end())
            {
                allChildrenFinished = false;
                break;
            }

            const iVoxelBlock *child = childIter->second.get();
            bool childFinished =
                child->_state == iVoxelBlockState::Ready ||
                child->_state == iVoxelBlockState::Empty ||
                (child->_state == iVoxelBlockState::GeneratingMesh && child->_entityID.isValid());
            // a child whose entity was created in this update is not drawable until its components are loaded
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
                // refined: keep drawing this block until all children are finished, then switch to them
                showChildren = allChildrenFinished;
            }
            else
            {
                // un-refined: keep drawing the children until this block is finished (ready or empty)
                showChildren = !isFinished && (anyChildDrawn || allChildrenFinished);
            }

            if (showChildren && !canShowChildren(terrain, voxelBlock))
            {
                // the balance check falls back to this block, but if this block cannot be drawn yet and its
                // children are, keep the children until it can, rather than leaving a gap
                if (!hasMesh || isBlockDrawable(scene, voxelBlock) || !anyChildDrawn)
                {
                    showChildren = false;
                }
            }

            // top-level blocks have no mesh, so they always pass visibility on to their children once possible
            if (isTopLevel && !showChildren && allChildrenFinished && canShowChildren(terrain, voxelBlock))
            {
                showChildren = true;
            }
        }

        voxelBlock->_childrenShown = showChildren;

        if (showChildren || isTopLevel)
        {
            setBlockEntityActive(scene, voxelBlock, false);
        }
        else
        {
            setBlockEntityActive(scene, voxelBlock, hasMesh);
        }
    }

    uint8 iVoxelTerrainSystem::calcLODTransition(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock)
    {
        uint8 result = 0;

        if (voxelBlock->_lod >= terrain->_lowestLOD)
        {
            return result;
        }

        static const uint8 masks[6] = {
            HIGHER_NEIGHBOR_LOD_XPOSITIVE,
            HIGHER_NEIGHBOR_LOD_XNEGATIVE,
            HIGHER_NEIGHBOR_LOD_YPOSITIVE,
            HIGHER_NEIGHBOR_LOD_YNEGATIVE,
            HIGHER_NEIGHBOR_LOD_ZPOSITIVE,
            HIGHER_NEIGHBOR_LOD_ZNEGATIVE};

        for (int i = 0; i < 6; ++i)
        {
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
                if (parent != terrain->_voxelBlocksMap.end() && parent->second->_voxelData != nullptr)
                {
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

                    const iaVector3I observerBlock = observerPosition / static_cast<int64>(voxelBlock->_size);
                    const int64 meshDistance = std::max(std::abs(observerBlock._x - voxelBlock->_positionInLOD._x),
                                                        std::max(std::abs(observerBlock._y - voxelBlock->_positionInLOD._y),
                                                                 std::abs(observerBlock._z - voxelBlock->_positionInLOD._z)));
                    // coarse LODs first, and within a LOD the blocks nearest to the observer first
                    const uint32 priority = (terrain->_lowestLOD - voxelBlock->_lod) * 100 + static_cast<uint32>(std::min<int64>(meshDistance, 99));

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

                iEntityPtr blockEntity = scene->createEntity(blockName);
                blockEntity->setParent(terrainEntity);

                // block meshes are in voxel units; the block entity scale applies the voxel size,
                // so children of the block (e.g. props) are scaled with it
                const float64 voxelSize = std::ldexp(1.0, terrain->_voxelSizeExponent);
                const float64 blockSize = static_cast<float64>(voxelBlock->_size) * voxelSize;
                const iaVector3d position(static_cast<float64>(voxelBlock->_positionInLOD._x) * blockSize,
                                          static_cast<float64>(voxelBlock->_positionInLOD._y) * blockSize,
                                          static_cast<float64>(voxelBlock->_positionInLOD._z) * blockSize);

                blockEntity->addComponent(new iTransformComponent(position, iaQuaterniond(), iaVector3d(voxelSize, voxelSize, voxelSize)));

                // the octree uses the sphere offset and radius in world units, so scale them by the voxel size
                const float64 halfSize = blockSize * 0.5;
                // radius covers full cube half-diagonal (sqrt(3)/2 ~= 0.866) plus contouring overlap
                blockEntity->addComponent(new iSphereComponent(blockSize * 0.9, iaVector3d(halfSize, halfSize, halfSize)));

                if (scene->hasOctree())
                {
                    blockEntity->addComponent(new iOctreeComponent());
                }

                auto meshRender = blockEntity->addComponent(new iMeshRenderComponent());
                meshRender->addMesh(mesh, terrain->_material);

                // TODO(physics): attach entity physics collision component for lod == 0
                // once an entity physics component exists (using terrain->_physicsMaterialID)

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

        // invoke props callback on main thread once per LOD 0 block so it can safely spawn prop entities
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

} // namespace igor
