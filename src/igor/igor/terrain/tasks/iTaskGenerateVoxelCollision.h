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

#ifndef IGOR_TASKGENERATEVOXELCOLLISION_H
#define IGOR_TASKGENERATEVOXELCOLLISION_H

#include <igor/resources/mesh/iMesh.h>
#include <igor/threading/tasks/iTask.h>

#include <atomic>
#include <memory>

namespace igor
{
    /*! shared input/output payload for background voxel block collision generation
    */
    struct iVoxelCollisionTaskData
    {
        /*! mesh the collision is built from
        */
        iMeshPtr _mesh;

        /*! physics material ID of the mesh collision
        */
        int64 _materialID = 0;

        /*! collision configuration finalized by the worker thread
        */
        uint64 _collisionConfigID = 0;

        /*! set true once the worker thread has finished finalizing the collision configuration
        */
        std::atomic<bool> _finished{false};

        /*! releases a collision configuration that was not installed
        */
        ~iVoxelCollisionTaskData();
    };

    /*! background task that builds the physics collision of a voxel block mesh
    */
    class IGOR_API iTaskGenerateVoxelCollision : public iTask
    {

    public:
        /*! initializes task

        \param taskData shared input/output collision task data
        \param priority task priority
        */
        iTaskGenerateVoxelCollision(std::shared_ptr<iVoxelCollisionTaskData> taskData, uint32 priority);

        /*! does nothing
        */
        virtual ~iTaskGenerateVoxelCollision() = default;

    protected:
        /*! builds and finalizes the collision configuration on worker thread
        */
        void run() override;

    private:
        /*! shared task payload
        */
        std::shared_ptr<iVoxelCollisionTaskData> _taskData;
    };

} // namespace igor

#endif // IGOR_TASKGENERATEVOXELCOLLISION_H
