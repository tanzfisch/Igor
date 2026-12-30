// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/tasks/iTaskGenerateVoxelMesh.h>

#include <igor/generation/iContouringCubes.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{

    iTaskGenerateVoxelMesh::iTaskGenerateVoxelMesh(std::shared_ptr<iVoxelMeshTaskData> taskData, uint32 priority)
        : iTask(nullptr, priority, false),
          _taskData(std::move(taskData))
    {
    }

    void iTaskGenerateVoxelMesh::run()
    {
        con_assert(_taskData != nullptr, "zero pointer");
        if (_taskData == nullptr)
        {
            return;
        }

        if (_taskData->_voxelData != nullptr)
        {
            const int64 width = _taskData->_voxelData->getWidth();
            const int64 height = _taskData->_voxelData->getHeight();
            const int64 depth = _taskData->_voxelData->getDepth();

            iContouringCubes contouringCubes;
            contouringCubes.setVoxelData(_taskData->_voxelData);
            contouringCubes.setIsoLevel(_taskData->_isoLevel);
            contouringCubes.setVoxelDataNextLOD(_taskData->_voxelDataNextLOD);
            contouringCubes.setNextLODVoxelOffset(_taskData->_voxelOffsetToNextLOD);

            iMeshPtr mesh = contouringCubes.compile(iaVector3I(), iaVector3I(width, height, depth), _taskData->_lod, _taskData->_neighboursLOD);
            if (mesh != nullptr)
            {
                mesh->setKeepRawData(true);
            }

            _taskData->_mesh = mesh;
        }

        delete _taskData->_voxelData;
        _taskData->_voxelData = nullptr;

        delete _taskData->_voxelDataNextLOD;
        _taskData->_voxelDataNextLOD = nullptr;

        _taskData->_finished.store(true, std::memory_order_release);
    }

} // namespace igor
