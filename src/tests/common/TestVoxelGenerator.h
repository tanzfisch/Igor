// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#ifndef IGOR_TEST_VOXEL_GENERATOR_H
#define IGOR_TEST_VOXEL_GENERATOR_H

#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <atomic>

namespace
{
    using namespace igor;

    struct TestVoxelGenerator
    {
        std::atomic<int32> _generateCount{0};
        std::atomic<int32> _propsCount{0};
        iEntityID _lastPropsTerrainID;
        iEntitySceneID _lastPropsSceneID;

        void generateFlatPlane(iVoxelBlockInfo *voxelBlockInfo)
        {
            _generateCount++;

            const uint32 lodFactor = 1u << voxelBlockInfo->_lod;
            iVoxelData *voxelData = voxelBlockInfo->_voxelData;
            const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * static_cast<int64>(lodFactor));
            const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;
            const uint64 size = voxelBlockInfo->_size;

            voxelData->setClearValue(0);
            voxelData->initData(size, size, size);

            bool hasSolid = false;
            bool hasAir = false;

            for (int64 x = 0; x < voxelData->getWidth(); ++x)
            {
                for (int64 z = 0; z < voxelData->getDepth(); ++z)
                {
                    for (int64 y = 0; y < voxelData->getHeight(); ++y)
                    {
                        const float64 worldY = y * static_cast<float64>(lodFactor) + offset._y + lodOffset._y;
                        if (worldY < 10.0)
                        {
                            voxelData->setVoxelDensity(iaVector3I(x, y, z), 255);
                            hasSolid = true;
                        }
                        else
                        {
                            hasAir = true;
                        }
                    }
                }
            }

            voxelBlockInfo->_transition = hasSolid && hasAir;
        }

        void onPlaceProps(iVoxelBlockPropsInfo info)
        {
            _propsCount++;
            _lastPropsTerrainID = info._terrainEntityID;
            _lastPropsSceneID = info._sceneID;
        }
    };
} // namespace

#endif // IGOR_TEST_VOXEL_GENERATOR_H
