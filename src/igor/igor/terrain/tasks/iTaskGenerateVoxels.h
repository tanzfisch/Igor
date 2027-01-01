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

#ifndef IGOR_TASKGENERATEVOXELS_H
#define IGOR_TASKGENERATEVOXELS_H

#include <igor/threading/tasks/iTask.h>

#include <iaux/data/iaSphere.h>
#include <iaux/math/iaVector3.h>
#include <iaux/system/iaEvent.h>
using namespace iaux;

#include <memory>
#include <vector>

namespace igor
{
    class iVoxelData;
    class iVoxelTerrainGenerator;

    /*! voxel block information

    contains information needed to be able to generate the voxel data for specified voxel block
    */
    struct iVoxelBlockInfo
    {
        /*! absolute position of voxel block in LOD voxel coordinates
        */
        iaVector3I _positionInLOD;

        /*! level of detail dependent offset to absolute grid
        */
        iaVector3f _lodOffset;

        /*! level of detail of this block
        */
        uint32 _lod = 0;

        /*! size of voxel block in voxel
        */
        uint64 _size = 0;

        /*! the destination voxel data structure
        */
        iVoxelData *_voxelData = nullptr;

        /*! true if the generated voxel data contains an air to solid transition
        */
        bool _transition = false;
    };

    /*! callback to generate voxel data
    */
    typedef iaDelegate<void, iVoxelBlockInfo *> iVoxelTerrainGenerateDelegate;

    /*! task to generate voxels.

    the actual voxel generation happens in the callback function to be implemented by application
    */
    class IGOR_API iTaskGenerateVoxels : public iTask
    {

    public:
        /*! initializes member variables

        \param voxelBlockInfo the voxel block to generate the data for
        \param voxelData shared voxel data kept alive for the duration of the task
        \param priority the priority to run this task with
        \param generateVoxelsDelegate the delegate to do the actual work
        */
        iTaskGenerateVoxels(std::shared_ptr<iVoxelBlockInfo> voxelBlockInfo,
                            std::shared_ptr<iVoxelData> voxelData,
                            uint32 priority,
                            iVoxelTerrainGenerateDelegate generateVoxelsDelegate);

        /*! does nothing
        */
        virtual ~iTaskGenerateVoxels() = default;

        /*! additionally detects transitions across an iso level after generation

        generators usually report a transition only between density zero and density above zero.
        With the halfway iso rule used by contouring cubes, a block without any zero density can still contain the iso surface

        \param isoLevel iso level in rescaled density space (0.0-1.0)
        */
        void setIsoLevel(float64 isoLevel);

        /*! keeps the built-in terrain generator alive for the duration of the task

        Set before adding the task to the task manager.

        \param terrainGenerator the terrain generator used by the generate delegate
        */
        void setTerrainGenerator(const std::shared_ptr<iVoxelTerrainGenerator> &terrainGenerator);

    protected:
        /*! runs the task
        */
        void run() override;

    private:
        /*! keeps the built-in terrain generator alive while the task runs
        */
        std::shared_ptr<iVoxelTerrainGenerator> _terrainGenerator;

        /*! delegate that generates the voxels
        */
        iVoxelTerrainGenerateDelegate _generateVoxelsDelegate;

        /*! the block info to work with
        */
        std::shared_ptr<iVoxelBlockInfo> _voxelBlockInfo;

        /*! true if iso transitions are detected after generation
        */
        bool _checkIsoLevel = false;

        /*! iso level for the transition detection
        */
        float64 _isoLevel = 0.5;

        /*! keeps voxel data alive while task runs
        */
        std::shared_ptr<iVoxelData> _voxelData;
    };
} // namespace igor

#endif // IGOR_TASKGENERATEVOXELS_H