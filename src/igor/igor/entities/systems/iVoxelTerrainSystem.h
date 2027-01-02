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

#ifndef IGOR_VOXEL_TERRAIN_SYSTEM_H
#define IGOR_VOXEL_TERRAIN_SYSTEM_H

#include <igor/entities/iEntitySystem.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <vector>

namespace igor
{
    /*! voxel terrain system

    Drives all active iVoxelTerrainComponent entities each update:
    tracks observer position, discovers/updates/deletes voxel blocks,
    submits background voxel and mesh generation tasks, and applies
    finished meshes and LOD visibility on the main thread.
    */
    class IGOR_API iVoxelTerrainSystem : public iEntitySystem
    {
    public:
        /*! initializes entity view
        */
        iVoxelTerrainSystem();

        /*! creates instance of this system type
        */
        static iEntitySystemPtr createInstance();

        /*! \returns type name of system
        */
        static const iaString &getTypeName();

        /*! updates all voxel terrains in the system's view

        \param context the update context
        */
        void onUpdate(const iEntitySceneUpdateContext &context) override;

        /*! updates all active voxel terrain entities in the given scene

        Useful for driving voxel terrain updates directly (e.g. headless tests without a render engine).

        \param context the update context
        */
        void updateScene(const iEntitySceneUpdateContext &context);

        /*! \returns processing stage this system wants to run in
        */
        iEntitySystemStage getStage() const override;

        /*! sets an override observer entity (possibly from another scene, e.g. editor viewport camera)

        Used when a terrain component has no explicit observer set.

        \param sceneID scene containing the override observer entity
        \param observerID entity ID of the override observer
        */
        void setOverrideObserver(const iEntitySceneID &sceneID, const iEntityID &observerID);

        /*! clears any override observer
        */
        void clearOverrideObserver();

    private:
        /*! scene id of optional override observer
        */
        iEntitySceneID _overrideObserverScene = iEntitySceneID::getInvalid();

        /*! entity id of optional override observer
        */
        iEntityID _overrideObserverEntity = iEntityID::getInvalid();

        /*! number of mesh tasks that may still be started in the current frame
        */
        int32 _meshTaskBudget = 0;

        /*! number of collision tasks that may still be started in the current frame
        */
        int32 _collisionTaskBudget = 0;

        /*! terrain-local voxel positions of the observer and the collision anchors of the terrain being updated
        */
        std::vector<iaVector3d> _collisionCenters;

        /*! terrain-local voxel positions the lowest-LOD blocks are discovered around (observer and collision anchors)
        */
        std::vector<iaVector3I> _discoveryCenters;
        /*! view of entities with voxel terrain component
        */
        iEntityViewPtr _view = nullptr;

        /*! updates a single terrain entity
        */
        void updateTerrain(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain);

        /*! discovers lowest-LOD blocks near observer and queues distant ones for deletion
        */
        void discoverBlocks(iVoxelTerrainComponentPtr terrain, const iaVector3I &observerPosition);

        /*! updates all blocks and their visibility
        */
        void updateBlocks(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, const iaVector3I &observerPosition);

        /*! recursively updates a block and its children
        */
        void updateBlock(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, const iaVector3I &observerPosition);

        /*! updates block entity active states for LOD visibility, coarse LODs first
        */
        void updateVisibility(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain);

        /*! decides whether a block shows its children and activates or deactivates its entity accordingly

        \param ancestorsShown true if all ancestors of the block show their children
        */
        bool updateBlockVisibility(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, bool ancestorsShown);

        /*! \returns true if showing the children of this block cannot put them next to a visible leaf two LODs coarser
        */
        bool canShowChildren(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! activates or deactivates the entity of a block if it differs from the requested state
        */
        bool setBlockEntityActive(iEntityScenePtr scene, iVoxelBlock *voxelBlock, bool active);

        /*! \returns true if the block has an entity whose components are loaded, so it can actually be drawn
        */
        bool isBlockDrawable(iEntityScenePtr scene, const iVoxelBlock *voxelBlock);

        /*! starts or finalizes background mesh generation for a block
        */
        void updateMesh(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, const iaVector3I &observerPosition);

        /*! applies completed background mesh generation on the main thread
        */
        void finalizeMesh(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! applies queued voxel edit operations
        */
        void applyVoxelOperations(iVoxelTerrainComponentPtr terrain);

        /*! applies one voxel edit operation to intersecting lowest-LOD blocks
        */
        void applyVoxelOperation(iVoxelTerrainComponentPtr terrain, std::shared_ptr<iVoxelOperation> voxelOperation);

        /*! creates a new voxel block at given LOD and position
        */
        iVoxelBlock *createVoxelBlock(iVoxelTerrainComponentPtr terrain, uint32 lod, iaVector3I positionInLOD, uint8 childAddress);

        /*! collects a block and its descendants for deferred deletion
        */
        void collectBlocksToDelete(iVoxelTerrainComponentPtr terrain, iVoxelBlock *currentBlock, std::vector<iVoxelBlock *> &dst);

        /*! deletes queued blocks that no longer have active children or tasks
        */
        void deleteBlocks(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain);

        /*! returns true if block has no children and no pending background tasks
        */
        bool canBeDeleted(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! destroys a block's entity and removes it from block maps
        */
        void deleteBlock(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! marks a block and its 6 neighbours as having dirty neighbour LODs
        */
        void setNeighboursDirty(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! updates in-range flag and dirties neighbours on change
        */
        void setInRange(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock, bool inRange);

        /*! finds and links 6-connected neighbours in the same LOD
        */
        void attachNeighbours(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! unlinks 6-connected neighbours before deletion
        */
        void detachNeighbours(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! computes 6-bit neighbour LOD transition mask for contouring cubes
        */
        uint8 calcLODTransition(iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! collects the collision centers and updates the colliders of all LOD 0 blocks
        */
        void updateCollisions(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain);

        /*! \returns true if the block is within the collision radius of any collision center
        */
        bool isInCollisionRange(iVoxelTerrainComponentPtr terrain, const iVoxelBlock *voxelBlock) const;

        /*! updates the collider of one LOD 0 block
        */
        void updateBlockCollision(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! installs a finished collider, replacing the previous collider without a gap
        */
        void finalizeBlockCollision(iEntityScenePtr scene, iEntityPtr terrainEntity, iVoxelTerrainComponentPtr terrain, iVoxelBlock *voxelBlock);

        /*! removes the collider of a block and discards its pending collision task result
        */
        void removeBlockCollision(iEntityScenePtr scene, iVoxelBlock *voxelBlock);

        /*! releases the result of a finished collision task without installing it
        */
        void discardCollisionTaskResult(iVoxelBlock *voxelBlock);
    };

} // namespace igor

#endif // IGOR_VOXEL_TERRAIN_SYSTEM_H
