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

#ifndef IGOR_VOXELBLOCK_H
#define IGOR_VOXELBLOCK_H

#include <igor/entities/iEntity.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/threading/iTaskManager.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/threading/tasks/iTask.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

#include <memory>
#include <vector>

namespace igor
{
    /*! state which a voxel block is in
    */
    enum class iVoxelBlockState : uint8
    {
        Initial,
        Setup,
        GeneratingVoxel,
        GeneratingMesh,
        Ready,
        Empty
    };

    struct iVoxelBlockInfo;
    struct iVoxelMeshTaskData;
    struct iVoxelCollisionTaskData;
    class iVoxelOperation;

    /*! voxel block (or tile) of a specific LOD
    */
    struct iVoxelBlock
    {

    public:
        /*! invalid voxel block id definition
        */
        static constexpr uint64 INVALID_VOXELBLOCKID = 0;

        /*! block cubic size

        \bug can't be changed right now
        */
        static constexpr int32 VOXEL_BLOCK_SIZE = 32;

        /*! block overlap

        \bug can't be changed right now
        */
        static constexpr int32 VOXEL_BLOCK_OVERLAP = 2;

        /*! block ID
        */
        uint64 _id = INVALID_VOXELBLOCKID;

        /*! bit mask with current neighbors LOD settings
        */
        uint8 _neighboursLOD = 0;

        /*! if dirty the tile has to be regenerated
        */
        bool _dirty = true;

        /*! if true mesh is in visible range (and SHOULD be visible)

        but can be actually not rendered because e.g. the mesh is not ready yet
        */
        bool _inRange = false;

        /*! if true neighbours changed and we might have to regenerate the mesh
        */
        bool _dirtyNeighbours = true;

        /*! if true the ring rule wants this block refined (its children shown instead of itself)

        kept across updates so the refinement can use hysteresis
        */
        bool _refined = false;

        /*! if true this block currently shows its children instead of itself
        */
        bool _childrenShown = false;

        /*! if true this block is within the collision radius of the observer or a collision anchor
        */
        bool _collisionNeeded = false;

        /*! if true props placement has been triggered for this LOD 0 block
        */
        bool _propsPlaced = false;

        /*! id of voxel generation task

        there is only one at a time needed
        */
        iTaskID _voxelGenerationTaskID = iTask::INVALID_TASK_ID;

        /*! id of mesh generation task
        */
        iTaskID _meshGenerationTaskID = iTask::INVALID_TASK_ID;

        /*! shared payload with active mesh generation task
        */
        std::shared_ptr<iVoxelMeshTaskData> _meshTaskData;

        /*! id of child entity representing this block in the entity scene
        */
        iEntityID _entityID = iEntityID::getInvalid();

        /*! latest mesh generated for this block (may be null if the block produced no geometry)
        */
        iMeshPtr _mesh;

        /*! id of child entity holding the physics collider of this block
        */
        iEntityID _collisionEntityID = iEntityID::getInvalid();

        /*! mesh the current collider was built from
        */
        iMeshPtr _collisionMesh;

        /*! mesh the pending collision task is building a collider for
        */
        iMeshPtr _pendingCollisionMesh;

        /*! id of collision generation task
        */
        iTaskID _collisionTaskID = iTask::INVALID_TASK_ID;

        /*! shared payload with active collision generation task
        */
        std::shared_ptr<iVoxelCollisionTaskData> _collisionTaskData;

        /*! every time the tile changes this counter goes up
        */
        uint16 _mutationCounter = 0;

        /*! index position of block relative to parent
        */
        uint8 _childAddress = 0;

        /*! blocks position as index in corresponding LOD
        */
        iaVector3I _positionInLOD;

        /*! level of detail of this block
        */
        uint32 _lod = 0;

        /*! world size of block
        */
        uint32 _size = 0;

        /*! current state of the block
        */
        iVoxelBlockState _state = iVoxelBlockState::Initial;

        /*! the actual voxel data
        */
        std::shared_ptr<iVoxelData> _voxelData;

        /*! voxel block info needed to generate voxel data
        */
        std::shared_ptr<iVoxelBlockInfo> _voxelBlockInfo;

        /*! id of parenting block
        */
        uint64 _parent = INVALID_VOXELBLOCKID;

        /*! ids of children
        */
        uint64 _children[8] = {
            INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID,
            INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID};

        /*! ids of neighbours in same LOD
        */
        uint64 _neighbours[6] = {
            INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID,
            INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID, INVALID_VOXELBLOCKID};

        /*! voxel operations pending on this block
        */
        std::vector<std::shared_ptr<iVoxelOperation>> _voxelOperations;
    };

} // namespace igor

#endif // IGOR_VOXELBLOCK_H