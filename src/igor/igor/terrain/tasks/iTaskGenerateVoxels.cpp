// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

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
        }
    }

} // namespace igor
