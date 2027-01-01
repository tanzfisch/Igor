// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/terrain/data/iVoxelData.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{

    iTaskGenerateVoxels::iTaskGenerateVoxels(std::shared_ptr<iVoxelBlockInfo> voxelBlockInfo,
                                             std::shared_ptr<iVoxelData> voxelData,
                                             uint32 priority,
                                             iVoxelTerrainGenerateDelegate generateVoxelsDelegate)
        : iTask(nullptr, priority, false),
          _generateVoxelsDelegate(generateVoxelsDelegate),
          _voxelBlockInfo(std::move(voxelBlockInfo)),
          _voxelData(std::move(voxelData))
    {
    }

    void iTaskGenerateVoxels::run()
    {
        con_assert(_voxelBlockInfo != nullptr, "zero pointer");
        con_assert(_voxelBlockInfo->_voxelData != nullptr, "zero pointer");

        if (_voxelBlockInfo != nullptr &&
            _voxelBlockInfo->_voxelData != nullptr &&
            _generateVoxelsDelegate.isValid())
        {
            _generateVoxelsDelegate(_voxelBlockInfo.get());

            iVoxelData *data = _voxelBlockInfo->_voxelData;
            if (_checkIsoLevel && !_voxelBlockInfo->_transition && data != nullptr && data->hasData())
            {
                bool hasInside = false;
                bool hasOutside = false;
                for (int64 x = 0; x < data->getWidth() && !(hasInside && hasOutside); ++x)
                {
                    for (int64 z = 0; z < data->getDepth() && !(hasInside && hasOutside); ++z)
                    {
                        const iaRLE<uint8, uint8> &pole = data->getDensityPole(x, z);
                        for (int64 y = 0; y < data->getHeight(); ++y)
                        {
                            if (iContouringCubes::isInside(pole.getValue(static_cast<uint8>(y)), _isoLevel))
                            {
                                hasInside = true;
                            }
                            else
                            {
                                hasOutside = true;
                            }

                            if (hasInside && hasOutside)
                            {
                                break;
                            }
                        }
                    }
                }
                _voxelBlockInfo->_transition = hasInside && hasOutside;
            }
        }
    }

    void iTaskGenerateVoxels::setTerrainGenerator(const std::shared_ptr<iVoxelTerrainGenerator> &terrainGenerator)
    {
        _terrainGenerator = terrainGenerator;
    }

    void iTaskGenerateVoxels::setIsoLevel(float64 isoLevel)
    {
        _checkIsoLevel = true;
        _isoLevel = isoLevel;
    }

} // namespace igor
