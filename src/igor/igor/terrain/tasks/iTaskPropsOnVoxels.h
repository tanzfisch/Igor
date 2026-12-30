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

#ifndef IGOR_TASKPROPSONVOXELS_H
#define IGOR_TASKPROPSONVOXELS_H

#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/threading/tasks/iTask.h>

#include <iaux/data/iaSphere.h>
#include <iaux/math/iaVector3.h>
#include <iaux/system/iaEvent.h>
using namespace iaux;

#include <vector>

namespace igor
{
    class iVoxelData;

    /*! information passed to the props placement delegate for a LOD 0 voxel block
    */
    struct iVoxelBlockPropsInfo
    {
        /*! minimum voxel coordinates of the block in terrain-local space
        */
        iaVector3I _min;

        /*! maximum voxel coordinates of the block in terrain-local space
        */
        iaVector3I _max;

        /*! entity id of the terrain entity
        */
        iEntityID _terrainEntityID = iEntityID::getInvalid();

        /*! entity id of the block entity (if created)
        */
        iEntityID _blockEntityID = iEntityID::getInvalid();

        /*! scene id containing the terrain entity
        */
        iEntitySceneID _sceneID = iEntitySceneID::getInvalid();
    };

    /*! callback for placing props on terrain
    */
    typedef iaDelegate<void, iVoxelBlockPropsInfo> iVoxelTerrainPlacePropsDelegate;

    class IGOR_API iTaskPropsOnVoxels : public iTask
    {

    public:
        iTaskPropsOnVoxels(iVoxelBlockPropsInfo voxelBlockPropsInfo, uint32 priority, iVoxelTerrainPlacePropsDelegate placePropsDelegate);

        /*! does nothing
        */
        virtual ~iTaskPropsOnVoxels() = default;

    protected:
        /*! runs the task
        */
        void run() override;

    private:
        /*! delegate that places the props
        */
        iVoxelTerrainPlacePropsDelegate _placePropsDelegate;

        /*! the data to work with
        */
        iVoxelBlockPropsInfo _voxelBlockPropsInfo;
    };
    
} // namespace igor

#endif // IGOR_TASKPROPSONVOXELS_H