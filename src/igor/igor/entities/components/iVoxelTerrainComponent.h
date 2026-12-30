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

#ifndef IGOR_VOXEL_TERRAIN_COMPONENT_H
#define IGOR_VOXEL_TERRAIN_COMPONENT_H

#include <igor/data/iAABox.h>
#include <igor/entities/iEntity.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/operations/iVoxelOperation.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>
#include <igor/terrain/tasks/iTaskPropsOnVoxels.h>

#include <iaux/data/iaSphere.h>
#include <iaux/math/iaVector3.h>
#include <iaux/system/iaMutex.h>
using namespace iaux;

#include <memory>
#include <unordered_map>
#include <vector>

namespace igor
{
    /*! voxel terrain component

    Holds voxel terrain configuration, generator delegates, block hierarchy state,
    and observer entity reference. Driven by iVoxelTerrainSystem.
    */
    class IGOR_API iVoxelTerrainComponent : public iEntityComponent
    {
        friend class iVoxelTerrainSystem;

        /*! voxel block address hasher
        */
        class iVectorHasher
        {
        public:
            size_t operator()(iaVector3I const &key) const
            {
                return (key._x << 1) ^ (key._y << 2) ^ (key._z << 3);
            }
        };

        /*! voxel block position comparison
        */
        class iVectorEqualFn
        {
        public:
            bool operator()(iaVector3I const &t1, iaVector3I const &t2) const
            {
                return t1 == t2;
            }
        };

    public:
        /*! block cubic size
        */
        static constexpr int32 VOXEL_BLOCK_SIZE = iVoxelBlock::VOXEL_BLOCK_SIZE;

        /*! block overlap
        */
        static constexpr int32 VOXEL_BLOCK_OVERLAP = iVoxelBlock::VOXEL_BLOCK_OVERLAP;

        /*! default ctor
        */
        iVoxelTerrainComponent();

        /*! initializes voxel terrain component

        \param generateVoxelsDelegate callback to generate voxel data
        \param placePropsDelegate optional callback to place props on LOD 0 blocks
        \param lodCount count of level of detail, allowed range is 2-11
        \param voxelBlockSetupDistance distance in blocks of the lowest LOD to be generated and visible when in range
        \param maxDiscoveryBoundaries optional boundaries to the discovery area in voxel block coordinates of the lowest LOD
        */
        iVoxelTerrainComponent(iVoxelTerrainGenerateDelegate generateVoxelsDelegate,
                               iVoxelTerrainPlacePropsDelegate placePropsDelegate = iVoxelTerrainPlacePropsDelegate(),
                               uint32 lodCount = 11,
                               uint32 voxelBlockSetupDistance = 4,
                               const iaVector3I &maxDiscoveryBoundaries = iaVector3I(100000, 100000, 100000));

        /*! dtor - aborts pending tasks and cleans up voxel blocks
        */
        ~iVoxelTerrainComponent() override;

        /*! creates instance of this component type
        */
        static iEntityComponentPtr createInstance();

        /*! \returns type name of component
        */
        static const iaString &getTypeName();

        /*! sets observer entity to track for LOD discovery and transitions

        \param observerID the observer entity id (e.g. camera or player)
        */
        void setObserver(const iEntityID &observerID);

        /*! \returns observer entity id
        */
        const iEntityID &getObserver() const;

        /*! sets terrain material

        \param material the material to render voxel meshes with
        */
        void setMaterial(iMaterialPtr material);

        /*! \returns terrain material
        */
        iMaterialPtr getMaterial() const;

        /*! sets physics material ID

        \param materialID the physics material ID to use
        */
        void setPhysicsMaterialID(uint64 materialID);

        /*! \returns physics material ID
        */
        uint64 getPhysicsMaterialID() const;

        /*! sets voxel generation delegate

        \param delegate the delegate called on worker threads to generate voxel densities
        */
        void setGenerateVoxelsDelegate(iVoxelTerrainGenerateDelegate delegate);

        /*! \returns voxel generation delegate
        */
        const iVoxelTerrainGenerateDelegate &getGenerateVoxelsDelegate() const;

        /*! sets props placement delegate

        \param delegate the delegate called on the main thread when a LOD 0 block is ready
        */
        void setPlacePropsDelegate(iVoxelTerrainPlacePropsDelegate delegate);

        /*! \returns props placement delegate
        */
        const iVoxelTerrainPlacePropsDelegate &getPlacePropsDelegate() const;

        /*! \returns number of LOD levels
        */
        uint32 getLODCount() const;

        /*! \returns voxel block setup distance in lowest-LOD blocks
        */
        uint32 getVoxelBlockSetupDistance() const;

        /*! \returns discovery boundaries in lowest-LOD block coordinates
        */
        const iaVector3I &getMaxDiscoveryBoundaries() const;

        /*! modifies voxel data by manipulating a box area

        \param box the defined box area in terrain-local voxel coordinates
        \param density the density to set within the box area
        */
        void modify(const iAABoxI &box, uint8 density);

        /*! modifies voxel data by manipulating a sphere area

        \param sphere the defined sphere area in terrain-local voxel coordinates
        \param density the density to set within the sphere area
        */
        void modify(const iaSphereI &sphere, uint8 density);

        /*! casts ray to voxels to detect intersection

        \param from ray start in terrain-local voxel coordinates
        \param to ray end in terrain-local voxel coordinates
        \param[out] outside last air voxel right before intersection
        \param[out] inside first solid voxel with density greater zero
        \returns true if there was an intersection
        */
        bool castRay(const iaVector3I &from, const iaVector3I &to, iaVector3I &outside, iaVector3I &inside) const;

        /*! \returns voxel density at given terrain-local voxel position
        \param pos the given position
        */
        uint8 getVoxelDensity(iaVector3I pos) const;

        /*! resets all generated blocks and child block entities so terrain regenerates cleanly
        */
        void reset();

        /*! \returns a set of info strings
        */
        std::vector<iaString> getInfo() const override;

    private:
        /*! the discovery boundaries
        */
        iaVector3I _maxDiscoveryBoundaries = iaVector3I(100000, 100000, 100000);

        /*! lowest allowed lod (lodCount - 1)
        */
        uint32 _lowestLOD = 10;

        /*! voxel block discovery distance in blocks
        */
        int64 _voxelBlockDiscoveryDistance = 6;

        /*! voxel block setup distance in blocks
        */
        int64 _voxelBlockSetupDistance = 4;

        /*! physics material ID
        */
        uint64 _physicsMaterialID = 0;

        /*! terrain material
        */
        iMaterialPtr _material;

        /*! observer entity id
        */
        iEntityID _observer = iEntityID::getInvalid();

        /*! voxel operations queue
        */
        std::vector<std::shared_ptr<iVoxelOperation>> _operationsQueue;

        /*! voxel operations queue mutex
        */
        iaMutex _operationsQueueMutex;

        /*! delegate registered by application to generate voxel data
        */
        iVoxelTerrainGenerateDelegate _generateVoxelsDelegate;

        /*! props placement delegate
        */
        iVoxelTerrainPlacePropsDelegate _placePropsDelegate;

        /*! voxel blocks indexed by LOD and block grid position
        */
        std::vector<std::unordered_map<iaVector3I, iVoxelBlock *, iVectorHasher, iVectorEqualFn>> _voxelBlocks;

        /*! owning map of voxel block IDs to voxel blocks
        */
        std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> _voxelBlocksMap;

        /*! next voxel block id
        */
        uint64 _nextVoxelBlockID = 1;

        /*! voxel blocks queued for deletion
        */
        std::vector<iVoxelBlock *> _voxelBlocksToDelete;

        /*! observer position at last discovery
        */
        iaVector3I _lastDiscoveryPosition;

        /*! dirty flag indicating rediscovery is needed
        */
        bool _dirtyDiscovery = true;

        /*! initializes internal block maps
        */
        void initBlocks();

        /*! aborts all pending tasks and releases all blocks
        */
        void clearBlocks(bool destroyEntities);

        /*! callback for loading component
        */
        bool onLoad(iEntityPtr entity, bool &asyncLoad) override;

        /*! callback for unloading component
        */
        void onUnLoad(iEntityPtr entity) override;

        /*! \returns a copy of this component
        */
        iEntityComponentPtr getCopy() override;
    };

    /*! voxel terrain component pointer definition
    */
    typedef iVoxelTerrainComponent *iVoxelTerrainComponentPtr;

} // namespace igor

#endif // IGOR_VOXEL_TERRAIN_COMPONENT_H
