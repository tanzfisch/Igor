// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/iVoxelTerrainGenerator.h>

#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/data/iVoxelData.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

#include <cmath>

namespace igor
{
    iVoxelTerrainGenerator::iVoxelTerrainGenerator()
    {
        _perlinNoise.generateBase(_seed);
    }

    void iVoxelTerrainGenerator::setSeed(uint32 seed)
    {
        if (seed != _seed)
        {
            _seed = seed;
            _perlinNoise.generateBase(_seed);
        }
    }

    uint32 iVoxelTerrainGenerator::getSeed() const
    {
        return _seed;
    }

    void iVoxelTerrainGenerator::setOctaves(int64 octaves)
    {
        con_assert(octaves >= 1, "octaves out of range");
        if (octaves < 1)
        {
            return;
        }

        _octaves = octaves;
    }

    int64 iVoxelTerrainGenerator::getOctaves() const
    {
        return _octaves;
    }

    void iVoxelTerrainGenerator::setFrequency(float64 frequency)
    {
        con_assert(std::isfinite(frequency) && frequency > 0.0, "frequency out of range");
        if (!std::isfinite(frequency) || frequency <= 0.0)
        {
            return;
        }

        _frequency = frequency;
    }

    float64 iVoxelTerrainGenerator::getFrequency() const
    {
        return _frequency;
    }

    void iVoxelTerrainGenerator::setPersistence(float64 persistence)
    {
        con_assert(std::isfinite(persistence) && persistence >= 0.0, "persistence out of range");
        if (!std::isfinite(persistence) || persistence < 0.0)
        {
            return;
        }

        _persistence = persistence;
    }

    float64 iVoxelTerrainGenerator::getPersistence() const
    {
        return _persistence;
    }

    void iVoxelTerrainGenerator::setHeightRange(float64 minHeight, float64 maxHeight)
    {
        const bool valid = std::isfinite(minHeight) && std::isfinite(maxHeight) && minHeight <= maxHeight;
        con_assert(valid, "height range out of range");
        if (!valid)
        {
            return;
        }

        _minHeight = minHeight;
        _maxHeight = maxHeight;
    }

    float64 iVoxelTerrainGenerator::getMinHeight() const
    {
        return _minHeight;
    }

    float64 iVoxelTerrainGenerator::getMaxHeight() const
    {
        return _maxHeight;
    }

    void iVoxelTerrainGenerator::generate(iVoxelBlockInfo *voxelBlockInfo)
    {
        con_assert(voxelBlockInfo != nullptr && voxelBlockInfo->_voxelData != nullptr, "invalid voxel block info");

        const uint32 lodFactor = 1u << voxelBlockInfo->_lod;
        iVoxelData *voxelData = voxelBlockInfo->_voxelData;
        const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * static_cast<int64>(lodFactor));
        const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;
        const uint64 size = voxelBlockInfo->_size;

        voxelData->setClearValue(0);
        voxelData->initData(size, size, size);

        constexpr float64 halfTransitionWidth = 2.0;
        const float64 heightAmplitude = _maxHeight - _minHeight;

        // fast-out for blocks completely above the maximum possible surface height
        const float64 minWorldY = offset._y + lodOffset._y;
        if (minWorldY > _maxHeight + halfTransitionWidth)
        {
            voxelBlockInfo->_transition = false;
            return;
        }

        bool hasSolid = false;
        bool hasAir = false;

        for (int64 x = 0; x < voxelData->getWidth(); ++x)
        {
            const float64 worldX = x * static_cast<float64>(lodFactor) + offset._x + lodOffset._x;
            for (int64 z = 0; z < voxelData->getDepth(); ++z)
            {
                const float64 worldZ = z * static_cast<float64>(lodFactor) + offset._z + lodOffset._z;
                const float64 hills = _perlinNoise.getValue(iaVector2d(worldX * _frequency, worldZ * _frequency), _octaves, _persistence);
                const float64 terrainHeight = _minHeight + hills * heightAmplitude;

                for (int64 y = 0; y < voxelData->getHeight(); ++y)
                {
                    const float64 worldY = y * static_cast<float64>(lodFactor) + offset._y + lodOffset._y;
                    const float64 diff = terrainHeight - worldY;

                    if (diff > halfTransitionWidth)
                    {
                        voxelData->setVoxelDensity(iaVector3I(x, y, z), 255);
                        hasSolid = true;
                    }
                    else if (diff > -halfTransitionWidth)
                    {
                        const float64 density = (diff + halfTransitionWidth) / (2.0 * halfTransitionWidth);
                        voxelData->setVoxelDensity(iaVector3I(x, y, z), static_cast<uint8>(density * 254.0) + 1);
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
} // namespace igor
