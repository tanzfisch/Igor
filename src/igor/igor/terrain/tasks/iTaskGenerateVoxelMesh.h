//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef IGOR_TASKGENERATEVOXELMESH_H
#define IGOR_TASKGENERATEVOXELMESH_H

#include <igor/resources/mesh/iMesh.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/threading/tasks/iTask.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

#include <atomic>
#include <memory>

namespace igor
{
    /*! shared input/output payload for background voxel mesh generation
    */
    struct iVoxelMeshTaskData
    {
        /*! owned copy of block voxel data (deleted after meshing or on destruction)
        */
        iVoxelData *_voxelData = nullptr;

        /*! owned copy of parent LOD voxel data (deleted after meshing or on destruction)
        */
        iVoxelData *_voxelDataNextLOD = nullptr;

        /*! voxel offset to next LOD
        */
        iaVector3I _voxelOffsetToNextLOD;

        /*! block LOD
        */
        uint32 _lod = 0;

        /*! neighbour LOD transition bitmask
        */
        uint8 _neighboursLOD = 0;

        /*! iso level for contouring cubes in rescaled density space (0.0-1.0)
        */
        float64 _isoLevel = 0.5;

        /*! generated mesh result (may be null if block produced no geometry)
        */
        iMeshPtr _mesh;

        /*! set true once the worker thread has finished writing _mesh
        */
        std::atomic<bool> _finished{false};

        /*! cleans up any remaining voxel data copies if task was aborted before running
        */
        ~iVoxelMeshTaskData()
        {
            delete _voxelData;
            _voxelData = nullptr;
            delete _voxelDataNextLOD;
            _voxelDataNextLOD = nullptr;
        }
    };

    /*! background task that generates a voxel block mesh via contouring cubes
    */
    class IGOR_API iTaskGenerateVoxelMesh : public iTask
    {

    public:
        /*! initializes task

        \param taskData shared input/output mesh task data
        \param priority task priority
        */
        iTaskGenerateVoxelMesh(std::shared_ptr<iVoxelMeshTaskData> taskData, uint32 priority);

        /*! does nothing
        */
        virtual ~iTaskGenerateVoxelMesh() = default;

    protected:
        /*! runs the selected mesher on worker thread
        */
        void run() override;

    private:
        /*! shared task payload
        */
        std::shared_ptr<iVoxelMeshTaskData> _taskData;
    };

} // namespace igor

#endif // IGOR_TASKGENERATEVOXELMESH_H
