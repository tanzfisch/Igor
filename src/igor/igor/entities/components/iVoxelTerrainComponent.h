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
#include <igor/terrain/iVoxelTerrainGenerator.h>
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
    /*! texturing mode for voxel terrain
    */
    enum class iVoxelTerrainTexturingMode
    {
        Triplanar //!< triplanar mapping with one texture per projection (top, sides, bottom on units 0-2)
    };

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
            /*! calculates the hash of a voxel block address

            \param key the voxel block address
            \returns hash value of the address
            */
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
            /*! compares two voxel block addresses

            \param t1 first voxel block address
            \param t2 second voxel block address
            \returns true if both addresses are equal
            */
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

        /*! minimum supported number of LOD levels
        */
        static constexpr uint32 MIN_LOD_COUNT = 2;

        /*! maximum supported number of LOD levels
        */
        static constexpr uint32 MAX_LOD_COUNT = 11;

        /*! number of texture layers used by the three-textures mode
        */
        static constexpr uint32 LAYER_TEXTURE_COUNT = 3;

        /*! largest per-axis discovery boundary (in lowest-LOD blocks) used for unbounded/infinite terrain

        In iVoxelTerrainSystem, finite terrains use block coordinates [minDiscoveryBoundaries, maxDiscoveryBoundaries) and infinite terrains use [-maxDiscoveryBoundaries, maxDiscoveryBoundaries); block coordinates are
        multiplied by 2^(lowestLOD - lod) <= 1024 during neighbour checks, so 100000 stays well below
        int64 overflow while covering ~3.28 billion voxels per axis at MAX_LOD_COUNT.
        */
        static constexpr int64 INFINITE_DISCOVERY_BOUNDARY = 100000;

        /*! default ctor (uses built-in Perlin noise terrain generator)
        */
        iVoxelTerrainComponent();

        /*! initializes voxel terrain component

        \param generateVoxelsDelegate callback to generate voxel data
        \param placePropsDelegate optional callback to place props on LOD 0 blocks
        \param lodCount count of level of detail, allowed range is 2-11
        \param lodRingRadius radius R of the clipmap rings in blocks of each LOD, minimum 1 (see setLODRingRadius)
        \param maxDiscoveryBoundaries optional boundaries to the discovery area in voxel block coordinates of the lowest LOD
        */
        iVoxelTerrainComponent(iVoxelTerrainGenerateDelegate generateVoxelsDelegate,
                               iVoxelTerrainPlacePropsDelegate placePropsDelegate = iVoxelTerrainPlacePropsDelegate(),
                               uint32 lodCount = 11,
                               uint32 lodRingRadius = 1,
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

        /*! \returns display name of component
        */
        static const iaString &getDisplayName();

        /*! \returns category of component for use in UI
         */
        static const iaString &getCategory();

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

        /*! sets the texturing mode

        Takes effect after reset() or component load.

        \param mode the texturing mode to use
        */
        void setTexturingMode(iVoxelTerrainTexturingMode mode);

        /*! \returns the current texturing mode
        */
        iVoxelTerrainTexturingMode getTexturingMode() const;

        /*! sets the texture resource ID for a terrain layer

        In Triplanar mode, layers 0, 1, and 2 map to texture units 0 (top), 1 (sides), and 2 (bottom).
        Pass an invalid iResourceID to clear the override and fall back to the material's own texture or white.
        Takes effect after reset() or component load.

        \param layer layer index in [0, LAYER_TEXTURE_COUNT)
        \param textureID resource ID of the texture, or invalid to clear
        */
        void setLayerTexture(uint32 layer, const iResourceID &textureID);

        /*! \returns the texture resource ID for a terrain layer, or invalid if unset or out of range

        \param layer layer index in [0, LAYER_TEXTURE_COUNT)
        */
        const iResourceID &getLayerTexture(uint32 layer) const;

        /*! enables or disables physics colliders for the terrain blocks

        \param enabled true to create colliders for the terrain blocks
        */
        void setCollisionEnabled(bool enabled);

        /*! \returns true if physics colliders are created for the terrain blocks
        */
        bool isCollisionEnabled() const;

        /*! sets the radius around the observer and the collision anchors in which terrain block colliders exist

        \param radius radius in LOD 0 blocks, minimum 1
        */
        void setCollisionRadius(uint32 radius);

        /*! \returns radius around the observer and the collision anchors in LOD 0 blocks
        */
        uint32 getCollisionRadius() const;

        /*! adds an entity that requests terrain block colliders around it in addition to the observer

        Collision anchors are useful for dynamic bodies or points of interest away from the observer.
        Anchors outside the terrain blocks streamed around the observer have no effect.

        \param entityID the anchor entity id
        */
        void addCollisionAnchor(const iEntityID &entityID);

        /*! removes a collision anchor

        \param entityID the anchor entity id
        */
        void removeCollisionAnchor(const iEntityID &entityID);

        /*! removes all collision anchors
        */
        void clearCollisionAnchors();

        /*! \returns the collision anchor entity ids
        */
        const std::vector<iEntityID> &getCollisionAnchors() const;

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

        /*! \returns the built-in terrain generator

        The default constructed component generates its terrain with this generator.
        After changing the generator's settings call reset() to regenerate the terrain.
        Until then worker threads keep using the previous settings.
        Use setGenerateVoxelsDelegate() to generate the terrain with a custom delegate instead.
        */
        const iVoxelTerrainGeneratorPtr &getTerrainGenerator() const;

        /*! sets props placement delegate

        \param delegate the delegate called on the main thread when a LOD 0 block is ready
        */
        void setPlacePropsDelegate(iVoxelTerrainPlacePropsDelegate delegate);

        /*! \returns props placement delegate
        */
        const iVoxelTerrainPlacePropsDelegate &getPlacePropsDelegate() const;

        /*! sets number of LOD levels and resets generated terrain blocks

        \param lodCount number of LOD levels, allowed range is MIN_LOD_COUNT to MAX_LOD_COUNT (2-11)
        */
        void setLODCount(uint32 lodCount);

        /*! \returns number of LOD levels
        */
        uint32 getLODCount() const;

        /*! sets the radius R of the clipmap rings

        A block at LOD k is refined (its children are shown instead of itself) if its Chebyshev distance,
        in blocks of LOD k, to the block containing the observer is at most R. Takes effect on the next update.

        \param lodRingRadius ring radius, minimum 1
        */
        void setLODRingRadius(uint32 lodRingRadius);

        /*! \returns radius R of the clipmap rings in blocks of each LOD
        */
        uint32 getLODRingRadius() const;

        /*! sets the per-axis distance around the observer in which terrain blocks are streamed

        The distance is measured in lowest-LOD blocks. A small Y value reduces the amount of streamed terrain
        for mostly flat worlds; the number of top-level blocks grows with the product of the three axes.
        Each axis is clamped to the range [1, INFINITE_DISCOVERY_BOUNDARY]. Finite terrains additionally clamp
        discovery to their boundaries. Takes effect on the next update.

        \param discoveryDistance minimum 1 per axis
        */
        void setDiscoveryDistance(const iaVector3I &discoveryDistance);

        /*! \returns the per-axis discovery distance around the observer in lowest-LOD blocks

        Defaults to (4, 4, 4). Until setDiscoveryDistance is called, all axes use the LOD ring radius plus 3.
        */
        const iaVector3I &getDiscoveryDistance() const;

        /*! sets discovery boundaries in lowest-LOD block coordinates and resets generated terrain blocks

        \param maxDiscoveryBoundaries positive per-axis discovery limit in lowest-LOD blocks
        */
        void setMaxDiscoveryBoundaries(const iaVector3I &maxDiscoveryBoundaries);

        /*! \returns discovery boundaries in lowest-LOD block coordinates
        */
        const iaVector3I &getMaxDiscoveryBoundaries() const;

        /*! sets the lower discovery boundaries in lowest-LOD block coordinates and resets generated terrain blocks

        Finite terrains discover lowest-LOD blocks in [minDiscoveryBoundaries, maxDiscoveryBoundaries) along each axis.
        Negative values let a finite terrain extend below the terrain origin, e.g. for a seafloor.
        Each axis must be at least -INFINITE_DISCOVERY_BOUNDARY and smaller than the matching max discovery boundary.
        Infinite axes ignore the lower discovery boundaries. Defaults to (0, 0, 0).

        \param minDiscoveryBoundaries per-axis lower discovery limit in lowest-LOD blocks
        */
        void setMinDiscoveryBoundaries(const iaVector3I &minDiscoveryBoundaries);

        /*! \returns lower discovery boundaries in lowest-LOD block coordinates
        */
        const iaVector3I &getMinDiscoveryBoundaries() const;

        /*! \returns true if the given entity ID is a runtime-generated voxel block entity owned by this terrain

        \param entityID the entity ID to check
        */
        bool isBlockEntity(const iEntityID &entityID) const;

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

        /*! sets the iso level used by contouring cubes

        takes effect for meshes generated afterwards, call reset() to regenerate the whole terrain

        \param isoLevel iso level in rescaled density space (0.0-1.0), default is 0.5
        */
        void setIsoLevel(float64 isoLevel);

        /*! \returns the iso level used by contouring cubes
        */
        float64 getIsoLevel() const;

        /*! sets the world size of one voxel as a power of two

        The voxel size is 2^exponent world units: 0 is one unit (the default), negative exponents give
        finer voxels (e.g. -5 is 1/32, so one 32^3 block fits into one unit), positive exponents coarser ones.

        The terrain is generated in voxel coordinates and scaled by the voxel size when placed in the world.
        Block positions, block meshes (via the block entity scale), bounding spheres and the observer position
        used for LOD selection are scaled accordingly. Voxel data access (modify, castRay, getVoxelDensity)
        stays in terrain-local voxel coordinates, so convert world positions by transforming them into
        terrain-local space and dividing by the voxel size.

        Changing the exponent resets the terrain, so all blocks regenerate at the new size.

        \param exponent power of two of the voxel size, allowed range is -30 to 30
        */
        void setVoxelSizeExponent(int32 exponent);

        /*! \returns power of two of the voxel size
        */
        int32 getVoxelSizeExponent() const;

        /*! \returns the world size of one voxel, 2^getVoxelSizeExponent()
        */
        float64 getVoxelSize() const;

        /*! calculates the world bounding sphere of the terrain

        If the discovery boundaries are finite, the bounds cover the whole discovery area:
        from minDiscoveryBoundaries to maxDiscoveryBoundaries lowest-LOD blocks along each axis.
        The lowest-LOD block size is VOXEL_BLOCK_SIZE * 2^lowestLOD voxels, scaled by the voxel size.
        The terrain origin is the entity position, or the nearest parent transform if the entity has none.

        If the discovery boundaries are infinite (every axis at least INFINITE_DISCOVERY_BOUNDARY),
        the bounds are the union of the currently existing blocks instead.

        \param[out] sphere the world bounding sphere
        \returns true if bounds were calculated, false if the terrain has no entity or an infinite terrain has no blocks yet
        */
        bool getWorldBounds(iaSphered &sphere) const;

        /*! \returns a set of info strings
        */
        std::vector<iaString> getInfo() const override;

    private:
        /*! the discovery boundaries
        */
        iaVector3I _maxDiscoveryBoundaries = iaVector3I(100000, 100000, 100000);

        /*! the lower discovery boundaries of finite terrains
        */
        iaVector3I _minDiscoveryBoundaries = iaVector3I(0, 0, 0);

        /*! lowest allowed lod (lodCount - 1)
        */
        uint32 _lowestLOD = 10;

        /*! voxel block discovery distance in lowest-LOD blocks per axis
        */
        iaVector3I _voxelBlockDiscoveryDistance = iaVector3I(4, 4, 4);

        /*! true if the discovery distance was set explicitly and no longer follows the LOD ring radius
        */
        bool _customDiscoveryDistance = false;

        /*! radius R of the clipmap rings in blocks of each LOD
        */
        int64 _lodRingRadius = 1;

        /*! if true physics colliders are created for the terrain blocks
        */
        bool _collisionEnabled = true;

        /*! radius around the observer and the collision anchors in LOD 0 blocks in which terrain block colliders exist
        */
        uint32 _collisionRadius = 4;

        /*! entities that request terrain block colliders around them in addition to the observer
        */
        std::vector<iEntityID> _collisionAnchors;

        /*! physics material ID
        */
        uint64 _physicsMaterialID = 0;

        /*! terrain material
        */
        iMaterialPtr _material;

        /*! texturing mode
        */
        iVoxelTerrainTexturingMode _texturingMode = iVoxelTerrainTexturingMode::Triplanar;

        /*! per-layer texture resource IDs for texturing modes that assign layer textures
        */
        iResourceID _layerTextures[LAYER_TEXTURE_COUNT] = {iResourceID::getInvalid(), iResourceID::getInvalid(), iResourceID::getInvalid()};

        /*! iso level used by contouring cubes in rescaled density space (0.0-1.0)
        */
        float64 _isoLevel = 0.5;

        /*! world size of one voxel
        */
        /*! power of two of the world size of one voxel
        */
        int32 _voxelSizeExponent = 0;

        /*! observer entity id
        */
        iEntityID _observer = iEntityID::getInvalid();

        /*! voxel operations queue
        */
        std::vector<std::shared_ptr<iVoxelOperation>> _operationsQueue;

        /*! voxel operations queue mutex
        */
        iaMutex _operationsQueueMutex;

        /*! built-in terrain generator
        */
        iVoxelTerrainGeneratorPtr _terrainGenerator;

        /*! snapshot of the built-in terrain generator used by worker threads

        This instance is not changed after it was created.
        */
        iVoxelTerrainGeneratorPtr _activeTerrainGenerator;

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

        /*! discovery centers (observer and collision anchors) at last discovery
        */
        std::vector<iaVector3I> _lastDiscoveryCenters;

        /*! dirty flag indicating rediscovery is needed
        */
        bool _dirtyDiscovery = true;

        /*! creates the built-in terrain generator and its snapshot
        */
        void initTerrainGenerator();

        /*! \returns true if the current voxel generation delegate uses the built-in terrain generator
        */
        bool usesBuiltInTerrainGenerator() const;

        /*! takes a new snapshot of the built-in terrain generator and binds it if the built-in generator is in use
        */
        void applyTerrainGeneratorChanges();

        /*! creates the fallback generated terrain material if the terrain shader is available
        */
        void createDefaultMaterial();

        /*! applies the current texturing mode and layer textures to the terrain material
        */
        void applyTexturing();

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
