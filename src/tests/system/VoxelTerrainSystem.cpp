// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/script/iScriptEngine.h>
#include <igor/system/iTimer.h>
#include <igor/threading/iTaskManager.h>

#include <atomic>
#include <chrono>
#include <limits>
#include <thread>

#include "../common/TestVoxelGenerator.h"
#include "SystemTestFixture.h"

using namespace igor;

IAUX_TEST(VoxelTerrainTests, HeadlessBlockLifecycle)
{
    SystemTestFixture fixture;
    fixture.start("vt_lifecycle_test", 10000.0);
    iEntityScenePtr scene = fixture._scene;

    // Create observer entity
    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(16.0, 16.0, 16.0)));

    // Create terrain entity
    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(&gen, &TestVoxelGenerator::onPlaceProps),
        2,
        2,
        iaVector3I(2, 2, 2)));
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    iVoxelTerrainSystem &terrainSystem = *fixture.createSystem<iVoxelTerrainSystem>();

    // Register entities with systems via scene->addSystem
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    iEntitySceneUpdateContext updCtx{iaTime::getNow(), iEntitySystemStage::Update, scene, nullptr};

    // Wait for background voxel + mesh generation tasks to finish and create block entities
    bool hasBlockWithMesh = false;
    for (int i = 0; i < 200; ++i)
    {
        fixture.frame();

        for (auto child : terrainEntity->getChildren())
        {
            auto meshRender = child->getComponent<iMeshRenderComponent>();
            if (meshRender != nullptr && !meshRender->getMeshReferences().empty())
            {
                hasBlockWithMesh = true;
                IAUX_EXPECT_TRUE(child->getComponent<iTransformComponent>() != nullptr);
                IAUX_EXPECT_TRUE(child->getComponent<iSphereComponent>() != nullptr);
                IAUX_EXPECT_TRUE(child->getComponent<iOctreeComponent>() != nullptr);
                break;
            }
        }

        if (hasBlockWithMesh && gen._propsCount.load() > 0)
        {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    IAUX_EXPECT_TRUE(gen._generateCount.load() > 0);
    IAUX_EXPECT_TRUE(hasBlockWithMesh);
    IAUX_EXPECT_TRUE(gen._propsCount.load() > 0);
    IAUX_EXPECT_TRUE(gen._lastPropsTerrainID == terrainEntity->getID());
    IAUX_EXPECT_TRUE(gen._lastPropsSceneID == scene->getID());

    // Check voxel density queries
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 4, 16)), 255);
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 20, 16)), 0);

    // Check raycast hits the flat plane around y=9
    iaVector3I outside, inside;
    const bool hit = terrainComp->castRay(iaVector3I(16, 25, 16), iaVector3I(16, 2, 16), outside, inside);
    IAUX_EXPECT_TRUE(hit);
    IAUX_EXPECT_TRUE(inside._y < 10);
    IAUX_EXPECT_TRUE(outside._y >= 10);

    // Check voxel modification (carve a sphere at (16, 5, 16) with radius 4 to density 0)
    terrainComp->modify(iaSphereI(iaVector3I(16, 5, 16), 4), 0);
    for (int i = 0; i < 20; ++i)
    {
        fixture.flush();
        terrainSystem.updateScene(updCtx);
        if (terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)) == 0)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)), 0);

    // Clean up
    fixture.stop();
}

// ---------------------------------------------------------------------------
// clipmap ring LOD tests
// ---------------------------------------------------------------------------

#include <igor/resources/mesh/iMesh.h>

#include <map>
#include <set>

namespace
{

    struct VoxelBlocksMapTag
    {
        typedef std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> iVoxelTerrainComponent::*type;
        friend type get(VoxelBlocksMapTag);
    };

    template struct SystemTestAccess<VoxelBlocksMapTag, &iVoxelTerrainComponent::_voxelBlocksMap>;

    /*! rolling heightfield generator similar to 05_Voxels (without caves)
    */
    struct RingHeightfieldGenerator
    {
        std::atomic<int32> _generateCount{0};

        static float64 height(float64 x, float64 z)
        {
            return 40.0 + 18.0 * std::sin(x * 0.021) * std::cos(z * 0.017) + 7.0 * std::sin(z * 0.05 + x * 0.013);
        }

        void generate(iVoxelBlockInfo *voxelBlockInfo)
        {
            _generateCount++;

            const uint32 lodFactor = 1u << voxelBlockInfo->_lod;
            iVoxelData *voxelData = voxelBlockInfo->_voxelData;
            const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * static_cast<int64>(lodFactor));
            const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;
            const uint64 size = voxelBlockInfo->_size;

            voxelData->setClearValue(0);
            voxelData->initData(size, size, size);

            bool hasSolid = false;
            bool hasAir = false;

            for (int64 x = 0; x < static_cast<int64>(size); ++x)
            {
                for (int64 z = 0; z < static_cast<int64>(size); ++z)
                {
                    const float64 worldX = x * static_cast<float64>(lodFactor) + offset._x + lodOffset._x;
                    const float64 worldZ = z * static_cast<float64>(lodFactor) + offset._z + lodOffset._z;
                    const float64 terrainHeight = height(worldX, worldZ);

                    for (int64 y = 0; y < static_cast<int64>(size); ++y)
                    {
                        const float64 worldY = y * static_cast<float64>(lodFactor) + offset._y + lodOffset._y;
                        const float64 diff = terrainHeight - worldY;
                        float64 density = 0.0;
                        if (diff > 2.0)
                        {
                            density = 1.0;
                        }
                        else if (diff > -2.0)
                        {
                            density = (diff + 2.0) * 0.25;
                        }

                        if (density > 0.0)
                        {
                            voxelData->setVoxelDensity(iaVector3I(x, y, z), static_cast<uint8>(std::min(density, 1.0) * 254.0) + 1);
                            hasSolid = true;
                        }
                        else
                        {
                            hasAir = true;
                        }
                    }
                }
            }

            voxelBlockInfo->_transition = hasSolid && hasAir;
        }
    };

    /*! headless terrain fixture for ring LOD tests
    */
    struct RingTerrainFixture : SystemTestFixture
    {
        iEntityPtr _observer = nullptr;
        iEntityPtr _terrainEntity = nullptr;
        iVoxelTerrainComponentPtr _terrain = nullptr;
        RingHeightfieldGenerator _generator;
        iTransformSystem *_transformSystem = nullptr;
        iVoxelTerrainSystem *_terrainSystem = nullptr;
        iaVector3I _bounds;

        void start(uint32 lodCount, uint32 ringOrSetup, const iaVector3I &bounds, const iaVector3d &observerPosition)
        {
            _bounds = bounds;
            SystemTestFixture::start("vt_ring_test", 100000.0);
            _transformSystem = createSystem<iTransformSystem>();
            _terrainSystem = createSystem<iVoxelTerrainSystem>();

            _observer = _scene->createEntity("observer");
            _observer->addComponent(new iTransformComponent(observerPosition));

            _terrainEntity = _scene->createEntity("terrain");
            _terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
            _terrain = _terrainEntity->addComponent(new iVoxelTerrainComponent(
                iVoxelTerrainGenerateDelegate(&_generator, &RingHeightfieldGenerator::generate),
                iVoxelTerrainPlacePropsDelegate(),
                lodCount,
                ringOrSetup,
                bounds));
            const int64 previousDefaultDiscovery = static_cast<int64>(ringOrSetup) + 5;
            _terrain->setDiscoveryDistance(iaVector3I(previousDefaultDiscovery, previousDefaultDiscovery, previousDefaultDiscovery));
            _terrain->setObserver(_observer->getID());

            _scene->addSystem(iTransformSystem::getTypeName());
            _scene->addSystem(iVoxelTerrainSystem::getTypeName());
        }

        void moveObserver(const iaVector3d &position)
        {
            _observer->getComponent<iTransformComponent>()->setPosition(position);
        }

        void stop()
        {
            SystemTestFixture::stop();
            _terrainSystem = nullptr;
            _transformSystem = nullptr;
        }

        const std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> &blocks() const
        {
            return _terrain->*get(VoxelBlocksMapTag());
        }

        /*! a leaf of the currently displayed LOD selection
        */
        struct Leaf
        {
            const iVoxelBlock *_block = nullptr;
            iaVector3d _min;
            iaVector3d _max;
            iMeshPtr _mesh;
        };

        static bool isDrawn(iEntityScenePtr scene, const iVoxelBlock *block)
        {
            if (!block->_entityID.isValid())
            {
                return false;
            }
            iEntityPtr entity = scene->getEntity(block->_entityID);
            return entity != nullptr && entity->isLocallyActive();
        }

        static iMeshPtr meshOf(iEntityScenePtr scene, const iVoxelBlock *block)
        {
            if (!block->_entityID.isValid())
            {
                return nullptr;
            }
            iEntityPtr entity = scene->getEntity(block->_entityID);
            if (entity == nullptr)
            {
                return nullptr;
            }
            auto meshRender = entity->getComponent<iMeshRenderComponent>();
            if (meshRender == nullptr || meshRender->getMeshReferences().empty())
            {
                return nullptr;
            }
            return meshRender->getMeshReferences()[0]._mesh;
        }

        bool subtreeHasDrawn(const iVoxelBlock *block) const
        {
            if (isDrawn(_scene, block))
            {
                return true;
            }
            const auto &map = blocks();
            for (int i = 0; i < 8; ++i)
            {
                auto child = map.find(block->_children[i]);
                if (child != map.end() && subtreeHasDrawn(child->second.get()))
                {
                    return true;
                }
            }
            return false;
        }

        void collectLeaves(const iVoxelBlock *block, std::vector<Leaf> &leaves) const
        {
            const auto &map = blocks();
            bool childDrawn = false;
            for (int i = 0; i < 8; ++i)
            {
                auto child = map.find(block->_children[i]);
                if (child != map.end() && subtreeHasDrawn(child->second.get()))
                {
                    childDrawn = true;
                }
            }

            if (block->_childrenShown || childDrawn)
            {
                for (int i = 0; i < 8; ++i)
                {
                    auto child = map.find(block->_children[i]);
                    if (child != map.end())
                    {
                        collectLeaves(child->second.get(), leaves);
                    }
                }
                return;
            }

            const bool isTopLevel = block->_parent == iVoxelBlock::INVALID_VOXELBLOCKID;
            if (isDrawn(_scene, block) || block->_state == iVoxelBlockState::Empty ||
                (!isTopLevel && block->_state == iVoxelBlockState::Ready && !block->_entityID.isValid()))
            {
                Leaf leaf;
                leaf._block = block;
                const float64 size = static_cast<float64>(block->_size);
                leaf._min.set(block->_positionInLOD._x * size, block->_positionInLOD._y * size, block->_positionInLOD._z * size);
                leaf._max = leaf._min + iaVector3d(size, size, size);
                leaf._mesh = meshOf(_scene, block);
                leaves.push_back(leaf);
                return;
            }

            // nothing drawn here: descend into existing children so partially loaded subtrees are still inspected
            bool hasChildren = false;
            for (int i = 0; i < 8; ++i)
            {
                auto child = map.find(block->_children[i]);
                if (child != map.end())
                {
                    hasChildren = true;
                    collectLeaves(child->second.get(), leaves);
                }
            }
            (void)hasChildren;
        }

        std::vector<Leaf> leaves() const
        {
            std::vector<Leaf> result;
            const auto &map = blocks();
            for (const auto &pair : map)
            {
                if (pair.second->_parent == iVoxelBlock::INVALID_VOXELBLOCKID)
                {
                    collectLeaves(pair.second.get(), result);
                }
            }
            return result;
        }

        /*! runs updates until the leaf selection and generation count stay unchanged for a while
        */
        void settle()
        {
            std::string last;
            int stable = 0;
            for (int i = 0; i < 3000 && stable < 40; ++i)
            {
                frame(true);
                std::string signature = std::to_string(_generator._generateCount.load()) + ":" + std::to_string(blocks().size());
                for (const auto &leaf : leaves())
                {
                    signature += "|" + std::to_string(leaf._block->_id) + (leaf._mesh ? "m" : "-");
                }
                for (const auto &pair : blocks())
                {
                    signature += "," + std::to_string(static_cast<int>(pair.second->_state)) + std::to_string(pair.second->_neighboursLOD);
                }
                if (signature == last)
                {
                    stable++;
                }
                else
                {
                    stable = 0;
                    last = signature;
                }
            }
        }
    };

    bool boxesTouch(const RingTerrainFixture::Leaf &a, const RingTerrainFixture::Leaf &b)
    {
        const float64 eps = 1e-6;
        return a._min._x <= b._max._x + eps && b._min._x <= a._max._x + eps &&
               a._min._y <= b._max._y + eps && b._min._y <= a._max._y + eps &&
               a._min._z <= b._max._z + eps && b._min._z <= a._max._z + eps;
    }

    int lodDifference(const RingTerrainFixture::Leaf &a, const RingTerrainFixture::Leaf &b)
    {
        return std::abs(static_cast<int>(a._block->_lod) - static_cast<int>(b._block->_lod));
    }

    /*! counts touching leaf pairs more than one LOD apart
    */
    int countTwoLevelAdjacencies(const std::vector<RingTerrainFixture::Leaf> &leaves)
    {
        int count = 0;
        for (size_t i = 0; i < leaves.size(); ++i)
        {
            for (size_t j = i + 1; j < leaves.size(); ++j)
            {
                if (leaves[i]._block->_state == iVoxelBlockState::Empty ||
                    leaves[j]._block->_state == iVoxelBlockState::Empty)
                {
                    continue;
                }
                if (lodDifference(leaves[i], leaves[j]) > 1 && boxesTouch(leaves[i], leaves[j]))
                {
                    count++;
                }
            }
        }
        return count;
    }

    struct CoverageResult
    {
        int _holes = 0;
        int _overlaps = 0;
        int _cells = 0;
    };

    /*! checks that the leaves tile the bounded region by enumerating LOD 0 block cells
    */
    CoverageResult checkCoverage(const std::vector<RingTerrainFixture::Leaf> &leaves, uint32 lowestLOD, const iaVector3I &bounds)
    {
        CoverageResult result;
        const int64 lowestSize = static_cast<int64>(iVoxelBlock::VOXEL_BLOCK_SIZE) << lowestLOD;
        const int64 cell = iVoxelBlock::VOXEL_BLOCK_SIZE;
        for (int64 x = 0; x < bounds._x * lowestSize; x += cell)
        {
            for (int64 y = 0; y < bounds._y * lowestSize; y += cell)
            {
                for (int64 z = 0; z < bounds._z * lowestSize; z += cell)
                {
                    const iaVector3d center(x + cell * 0.5, y + cell * 0.5, z + cell * 0.5);
                    int hits = 0;
                    for (const auto &leaf : leaves)
                    {
                        if (center._x > leaf._min._x && center._x < leaf._max._x &&
                            center._y > leaf._min._y && center._y < leaf._max._y &&
                            center._z > leaf._min._z && center._z < leaf._max._z)
                        {
                            hits++;
                        }
                    }
                    result._cells++;
                    if (hits == 0)
                    {
                        result._holes++;
                    }
                    else if (hits > 1)
                    {
                        result._overlaps++;
                    }
                }
            }
        }
        return result;
    }

    struct Tri
    {
        iaVector3d _a, _b, _c;
    };

    std::vector<Tri> worldTriangles(const RingTerrainFixture::Leaf &leaf)
    {
        std::vector<Tri> result;
        if (leaf._mesh == nullptr || !leaf._mesh->hasRawData())
        {
            return result;
        }
        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexSize = 0;
        uint32 vertexSize = 0;
        leaf._mesh->getRawData(indexData, indexSize, vertexData, vertexSize);
        const uint32 stride = leaf._mesh->getLayout().getStride() / sizeof(float32);
        const float32 *vertices = static_cast<const float32 *>(vertexData);
        const uint32 *indices = static_cast<const uint32 *>(indexData);
        const uint32 indexCount = leaf._mesh->getIndexCount();
        auto vertex = [&](uint32 i) {
            return iaVector3d(vertices[i * stride] + leaf._min._x, vertices[i * stride + 1] + leaf._min._y, vertices[i * stride + 2] + leaf._min._z);
        };
        for (uint32 i = 0; i + 2 < indexCount; i += 3)
        {
            result.push_back({vertex(indices[i]), vertex(indices[i + 1]), vertex(indices[i + 2])});
        }
        return result;
    }

    std::vector<iaVector3d> worldVertices(const RingTerrainFixture::Leaf &leaf)
    {
        std::vector<iaVector3d> result;
        if (leaf._mesh == nullptr || !leaf._mesh->hasRawData())
        {
            return result;
        }
        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexSize = 0;
        uint32 vertexSize = 0;
        leaf._mesh->getRawData(indexData, indexSize, vertexData, vertexSize);
        const uint32 stride = leaf._mesh->getLayout().getStride() / sizeof(float32);
        const float32 *vertices = static_cast<const float32 *>(vertexData);
        for (uint32 i = 0; i < leaf._mesh->getVertexCount(); ++i)
        {
            result.push_back(iaVector3d(vertices[i * stride] + leaf._min._x, vertices[i * stride + 1] + leaf._min._y, vertices[i * stride + 2] + leaf._min._z));
        }
        return result;
    }

    float64 pointTriangleDistance(const iaVector3d &p, const Tri &t)
    {
        // Christer Ericson, Real-Time Collision Detection, closest point on triangle
        const iaVector3d ab = t._b - t._a;
        const iaVector3d ac = t._c - t._a;
        const iaVector3d ap = p - t._a;
        const float64 d1 = ab.dot(ap);
        const float64 d2 = ac.dot(ap);
        if (d1 <= 0.0 && d2 <= 0.0)
        {
            return p.distance(t._a);
        }
        const iaVector3d bp = p - t._b;
        const float64 d3 = ab.dot(bp);
        const float64 d4 = ac.dot(bp);
        if (d3 >= 0.0 && d4 <= d3)
        {
            return p.distance(t._b);
        }
        const float64 vc = d1 * d4 - d3 * d2;
        if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0)
        {
            const float64 v = d1 / (d1 - d3);
            return p.distance(t._a + ab * v);
        }
        const iaVector3d cp = p - t._c;
        const float64 d5 = ab.dot(cp);
        const float64 d6 = ac.dot(cp);
        if (d6 >= 0.0 && d5 <= d6)
        {
            return p.distance(t._c);
        }
        const float64 vb = d5 * d2 - d1 * d6;
        if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0)
        {
            const float64 w = d2 / (d2 - d6);
            return p.distance(t._a + ac * w);
        }
        const float64 va = d3 * d6 - d5 * d4;
        if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0)
        {
            const float64 w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
            return p.distance(t._b + (t._c - t._b) * w);
        }
        const float64 denom = 1.0 / (va + vb + vc);
        const float64 v = vb * denom;
        const float64 w = vc * denom;
        return p.distance(t._a + ab * v + ac * w);
    }

    float64 distanceToMesh(const iaVector3d &p, const std::vector<Tri> &tris)
    {
        float64 best = 1e30;
        for (const auto &tri : tris)
        {
            best = std::min(best, pointTriangleDistance(p, tri));
        }
        return best;
    }

    struct SeamResult
    {
        int _pairs = 0;
        int _missingMaskPairs = 0;
        int _checkedVertices = 0;
        int _failingVertices = 0;
        int _posChecked = 0;
        int _posFail = 0;
        int _negChecked = 0;
        int _negFail = 0;
        float64 _posMax = 0.0;
        float64 _negMax = 0.0;
        float64 _maxDistance = 0.0;
    };

    /*! returns world-space vertices that lie on open boundary edges (edges used by only one triangle) of a leaf's mesh
    */
    std::vector<iaVector3d> worldBoundaryVertices(const RingTerrainFixture::Leaf &leaf)
    {
        std::vector<iaVector3d> result;
        if (leaf._mesh == nullptr || !leaf._mesh->hasRawData())
        {
            return result;
        }
        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexSize = 0;
        uint32 vertexSize = 0;
        leaf._mesh->getRawData(indexData, indexSize, vertexData, vertexSize);
        const uint32 stride = leaf._mesh->getLayout().getStride() / sizeof(float32);
        const float32 *vertices = static_cast<const float32 *>(vertexData);
        const uint32 *indices = static_cast<const uint32 *>(indexData);
        const uint32 indexCount = leaf._mesh->getIndexCount();

        std::map<std::pair<uint32, uint32>, int> edgeCount;
        auto addEdge = [&](uint32 i0, uint32 i1) {
            if (i0 > i1)
            {
                std::swap(i0, i1);
            }
            edgeCount[{i0, i1}]++;
        };
        for (uint32 i = 0; i + 2 < indexCount; i += 3)
        {
            addEdge(indices[i], indices[i + 1]);
            addEdge(indices[i + 1], indices[i + 2]);
            addEdge(indices[i + 2], indices[i]);
        }

        std::set<uint32> boundaryVerts;
        for (const auto &pair : edgeCount)
        {
            if (pair.second == 1)
            {
                boundaryVerts.insert(pair.first.first);
                boundaryVerts.insert(pair.first.second);
            }
        }

        result.reserve(boundaryVerts.size());
        for (uint32 i : boundaryVerts)
        {
            result.push_back(iaVector3d(vertices[i * stride] + leaf._min._x,
                                        vertices[i * stride + 1] + leaf._min._y,
                                        vertices[i * stride + 2] + leaf._min._z));
        }
        return result;
    }

    /*! checks every pair of visible leaves of different LOD sharing a face:
    - verifies that the fine block has the matching HIGHER_NEIGHBOR_LOD_* transition bit set
    - verifies that coarse open-boundary vertices on the shared face lie on the fine mesh
    */
    SeamResult checkSeams(const std::vector<RingTerrainFixture::Leaf> &leaves)
    {
        SeamResult result;
        const float64 tolerance = 0.05;
        // bit masks matching iContouringCubes: X+ 0x20, X- 0x10, Y+ 0x08, Y- 0x04, Z+ 0x02, Z- 0x01
        static const uint8 posMask[3] = {0x20, 0x08, 0x02};
        static const uint8 negMask[3] = {0x10, 0x04, 0x01};

        for (size_t i = 0; i < leaves.size(); ++i)
        {
            for (size_t j = i + 1; j < leaves.size(); ++j)
            {
                const auto &a = leaves[i];
                const auto &b = leaves[j];
                if (a._block->_lod == b._block->_lod || a._mesh == nullptr || b._mesh == nullptr)
                {
                    continue;
                }

                const auto &fine = a._block->_lod < b._block->_lod ? a : b;
                const auto &coarse = a._block->_lod < b._block->_lod ? b : a;
                const float64 coarseScale = static_cast<float64>(1u << coarse._block->_lod);
                const float64 coarseOffset = coarse._block->_lod > 0 ? -(0.5 * coarseScale - 0.5) : 0.0;

                for (int axis = 0; axis < 3; ++axis)
                {
                    float64 plane = 0.0;
                    bool fineOnNeg = false;
                    bool shared = false;
                    if (std::abs(fine._max[axis] - coarse._min[axis]) < 1e-6)
                    {
                        plane = fine._max[axis];
                        fineOnNeg = true;
                        shared = true;
                    }
                    else if (std::abs(coarse._max[axis] - fine._min[axis]) < 1e-6)
                    {
                        plane = coarse._max[axis];
                        fineOnNeg = false;
                        shared = true;
                    }
                    if (!shared)
                    {
                        continue;
                    }

                    const int u = (axis + 1) % 3;
                    const int v = (axis + 2) % 3;
                    const float64 u0 = std::max(fine._min[u], coarse._min[u]);
                    const float64 u1 = std::min(fine._max[u], coarse._max[u]);
                    const float64 v0 = std::max(fine._min[v], coarse._min[v]);
                    const float64 v1 = std::min(fine._max[v], coarse._max[v]);
                    if (u1 - u0 <= 1e-6 || v1 - v0 <= 1e-6)
                    {
                        continue;
                    }

                    result._pairs++;
                    const uint8 requiredBit = fineOnNeg ? posMask[axis] : negMask[axis];
                    if ((fine._block->_neighboursLOD & requiredBit) == 0)
                    {
                        result._missingMaskPairs++;
                    }

                    const auto fineTris = worldTriangles(fine);
                    const float64 inset = coarseScale;

                    for (const auto &p : worldBoundaryVertices(coarse))
                    {
                        if (fineOnNeg)
                        {
                            if (p[axis] > plane + coarseOffset + coarseScale - 1e-4)
                            {
                                continue;
                            }
                        }
                        else
                        {
                            if (p[axis] < plane + coarseOffset + 1e-4)
                            {
                                continue;
                            }
                        }
                        if (p[u] < u0 + inset || p[u] > u1 - inset || p[v] < v0 + inset || p[v] > v1 - inset)
                        {
                            continue;
                        }
                        const float64 d = distanceToMesh(p, fineTris);
                        result._checkedVertices++;
                        result._maxDistance = std::max(result._maxDistance, d);
                        if (fineOnNeg)
                        {
                            result._posChecked++;
                            result._posMax = std::max(result._posMax, d);
                            if (d > tolerance)
                            {
                                result._posFail++;
                                result._failingVertices++;
                            }
                        }
                        else
                        {
                            result._negChecked++;
                            result._negMax = std::max(result._negMax, d);
                            if (d > tolerance)
                            {
                                result._negFail++;
                            }
                        }
                    }
                }
            }
        }
        return result;
    }

    std::map<uint32, int> countLeavesPerLOD(const std::vector<RingTerrainFixture::Leaf> &leaves)
    {
        std::map<uint32, int> result;
        for (const auto &leaf : leaves)
        {
            result[leaf._block->_lod]++;
        }
        return result;
    }

    std::string formatCounts(const std::map<uint32, int> &counts)
    {
        std::string result;
        for (const auto &pair : counts)
        {
            result += " lod" + std::to_string(pair.first) + "=" + std::to_string(pair.second);
        }
        return result;
    }

    /*! sorted "lod:x:y:z" keys of the currently displayed leaves
    */
    std::vector<std::string> voxelSizeLeafKeys(const RingTerrainFixture &fixture)
    {
        std::vector<std::string> keys;
        for (const auto &leaf : fixture.leaves())
        {
            keys.push_back(std::to_string(leaf._block->_lod) + ":" +
                           std::to_string(leaf._block->_positionInLOD._x) + ":" +
                           std::to_string(leaf._block->_positionInLOD._y) + ":" +
                           std::to_string(leaf._block->_positionInLOD._z));
        }
        std::sort(keys.begin(), keys.end());
        return keys;
    }

    struct VoxelSizeRun
    {
        std::vector<std::string> _leafKeys;
        int _drawnBlocks = 0;
        int _misplacedBlocks = 0;
        int _wrongScaleBlocks = 0;
        int _wrongSphereBlocks = 0;
        float64 _maxPositionError = 0.0;
    };

    /*! settles a terrain with the given voxel size and checks the world placement of its drawn block entities
    */
    VoxelSizeRun runVoxelSizeTerrain(int32 voxelSizeExponent, const iaVector3d &observerPosition)
    {
        VoxelSizeRun result;
        RingTerrainFixture fixture;
        fixture.start(4, 1, iaVector3I(6, 2, 6), observerPosition);
        fixture._terrain->setVoxelSizeExponent(voxelSizeExponent);
        const float64 voxelSize = std::ldexp(1.0, voxelSizeExponent);
        fixture.settle();

        result._leafKeys = voxelSizeLeafKeys(fixture);

        for (const auto &pair : fixture.blocks())
        {
            const iVoxelBlock *block = pair.second.get();
            if (!RingTerrainFixture::isDrawn(fixture._scene, block))
            {
                continue;
            }

            iEntityPtr entity = fixture._scene->getEntity(block->_entityID);
            auto transform = entity->getComponent<iTransformComponent>();
            auto sphere = entity->getComponent<iSphereComponent>();
            if (transform == nullptr || sphere == nullptr)
            {
                result._misplacedBlocks++;
                continue;
            }

            result._drawnBlocks++;

            const float64 blockSize = static_cast<float64>(block->_size);
            const iaVector3d expectedMin(block->_positionInLOD._x * blockSize * voxelSize,
                                         block->_positionInLOD._y * blockSize * voxelSize,
                                         block->_positionInLOD._z * blockSize * voxelSize);
            const iaVector3d worldMin = transform->getWorldPosition();
            const float64 positionError = std::max(std::fabs(worldMin._x - expectedMin._x),
                                                   std::max(std::fabs(worldMin._y - expectedMin._y),
                                                            std::fabs(worldMin._z - expectedMin._z)));
            result._maxPositionError = std::max(result._maxPositionError, positionError);
            if (positionError > 1e-9)
            {
                result._misplacedBlocks++;
            }

            const iaVector3d worldScale = transform->getWorldScale();
            if (std::fabs(worldScale._x - voxelSize) > 1e-9 ||
                std::fabs(worldScale._y - voxelSize) > 1e-9 ||
                std::fabs(worldScale._z - voxelSize) > 1e-9)
            {
                result._wrongScaleBlocks++;
            }

            // the octree stores the sphere in world units: offset and radius must be scaled like the block
            const iaVector3d offset = sphere->getOffset();
            const float64 expectedHalf = blockSize * voxelSize * 0.5;
            if (std::fabs(sphere->getRadius() - blockSize * voxelSize * 0.9) > 1e-9 ||
                std::fabs(offset._x - expectedHalf) > 1e-9 ||
                std::fabs(offset._y - expectedHalf) > 1e-9 ||
                std::fabs(offset._z - expectedHalf) > 1e-9)
            {
                result._wrongSphereBlocks++;
            }
        }

        fixture.stop();
        return result;
    }
} // namespace

IAUX_TEST(VoxelTerrainTests, VoxelSizeScalesBlocksAndLODSelection)
{
    const iaVector3d observer(300.0, 60.0, 300.0);
    const VoxelSizeRun unit = runVoxelSizeTerrain(0, observer);

    IAUX_EXPECT_TRUE(unit._leafKeys.size() > 0);
    IAUX_EXPECT_TRUE(unit._drawnBlocks > 0);
    IAUX_EXPECT_EQUAL(unit._misplacedBlocks, 0);
    IAUX_EXPECT_EQUAL(unit._wrongScaleBlocks, 0);
    IAUX_EXPECT_EQUAL(unit._wrongSphereBlocks, 0);

    // exponents 1 (size 2), -1 (size 1/2) and -5 (size 1/32)
    for (const int32 exponent : {1, -1, -5})
    {
        const float64 voxelSize = std::ldexp(1.0, exponent);
        const VoxelSizeRun scaled = runVoxelSizeTerrain(exponent, observer * voxelSize);
        const VoxelSizeRun unscaledObserver = runVoxelSizeTerrain(exponent, observer);

        con_info("[voxel size] exponent " << exponent << " (size " << voxelSize << ") unit leaves=" << unit._leafKeys.size()
                                          << " drawn=" << unit._drawnBlocks
                                          << " | scaled leaves=" << scaled._leafKeys.size() << " drawn=" << scaled._drawnBlocks
                                          << " misplaced=" << scaled._misplacedBlocks << " wrongScale=" << scaled._wrongScaleBlocks
                                          << " wrongSphere=" << scaled._wrongSphereBlocks << " maxPosError=" << scaled._maxPositionError
                                          << " | same observer leaves=" << unscaledObserver._leafKeys.size());

        // an observer at P * size selects the same blocks as an observer at P with voxel size 1
        IAUX_EXPECT_TRUE(scaled._leafKeys == unit._leafKeys);
        // ... while an observer at P with another voxel size sees the terrain from a different distance in voxels
        IAUX_EXPECT_TRUE(unscaledObserver._leafKeys != unit._leafKeys);

        IAUX_EXPECT_TRUE(scaled._drawnBlocks > 0);
        IAUX_EXPECT_EQUAL(scaled._misplacedBlocks, 0);
        IAUX_EXPECT_EQUAL(scaled._wrongScaleBlocks, 0);
        IAUX_EXPECT_EQUAL(scaled._wrongSphereBlocks, 0);
    }
}

/*! checks settled ring selection at several observer positions

\param ringRadius clipmap ring radius
\param label label for printed summary
*/
static int runRingSelectionTest(uint32 ringRadius, const char *label)
{
    int failures = 0;
    const iaVector3I bounds(6, 2, 6);
    const uint32 lodCount = 4;
    RingTerrainFixture fixture;
    fixture.start(lodCount, ringRadius, bounds, iaVector3d(300.0, 60.0, 300.0));

    const std::vector<iaVector3d> positions = {
        iaVector3d(300.0, 60.0, 300.0),
        iaVector3d(255.0, 60.0, 300.0),
        iaVector3d(256.5, 60.0, 257.0),
        iaVector3d(420.0, 60.0, 130.0),
        iaVector3d(97.0, 60.0, 640.0),
        iaVector3d(513.0, 60.0, 512.0),
        iaVector3d(760.0, 60.0, 760.0)};

    // With hysteresis (+1), at most (2 * (R + 1) + 1) blocks per axis are refined at any LOD k+1,
    // bounding the number of leaves at LOD k.
    const int maxRefinedPerAxis = 2 * static_cast<int>(ringRadius + 1) + 1;
    const int maxLeavesPerLOD = 8 * maxRefinedPerAxis * maxRefinedPerAxis * maxRefinedPerAxis;
    std::map<uint32, int> pos1Counts;

    for (size_t p = 0; p < positions.size(); ++p)
    {
        fixture.moveObserver(positions[p]);
        fixture.settle();

        const auto leaves = fixture.leaves();
        const int twoLevel = countTwoLevelAdjacencies(leaves);
        const CoverageResult coverage = checkCoverage(leaves, lodCount - 1, bounds);
        const SeamResult seams = checkSeams(leaves);
        const auto counts = countLeavesPerLOD(leaves);

        con_info("[ring " << label << "] pos " << p << " leaves=" << leaves.size()
                          << " twoLevel=" << twoLevel << " holes=" << coverage._holes
                          << " overlaps=" << coverage._overlaps << " seamPairs=" << seams._pairs
                          << " missMask=" << seams._missingMaskPairs
                          << " seamFail=" << seams._failingVertices << "/" << seams._posChecked
                          << " seamMax=" << seams._posMax << formatCounts(counts).c_str());

        if (twoLevel != 0)
        {
            failures++;
        }
        if (coverage._holes != 0)
        {
            failures++;
        }
        if (coverage._overlaps != 0)
        {
            failures++;
        }
        if (seams._pairs <= 0)
        {
            failures++;
        }
        if (seams._missingMaskPairs != 0)
        {
            failures++;
        }
        if (seams._posChecked <= 0 || seams._negChecked <= 0)
        {
            failures++;
        }
        if (seams._failingVertices != 0)
        {
            failures++;
        }

        // Verify all active LODs are present and bounded by the clipmap ring size
        auto countOf = [&](uint32 lod) {
            auto it = counts.find(lod);
            return it != counts.end() ? it->second : 0;
        };
        if (countOf(0) <= 0 || countOf(1) <= 0 || countOf(2) <= 0)
        {
            failures++;
        }
        if (countOf(0) > maxLeavesPerLOD || countOf(1) > maxLeavesPerLOD)
        {
            failures++;
        }

        // pos 1 -> pos 2 crosses the x=256 block border by 1.5 units; hysteresis must keep the selection stable
        if (p == 1)
        {
            pos1Counts = counts;
        }
        else if (p == 2)
        {
            if (!(counts == pos1Counts))
            {
                failures++;
            }
        }
    }

    fixture.stop();
    return failures;
}

    /*! a block is renderable if it is active and its octree component is active, i.e. it is in the octree
    the mesh render system queries. components of a newly created entity are only loaded on the next flush
    */
    bool isRenderable(iEntityScenePtr scene, const iVoxelBlock *block)
    {
        if (!RingTerrainFixture::isDrawn(scene, block))
        {
            return false;
        }
        iEntityPtr entity = scene->getEntity(block->_entityID);
        if (!entity->isActive())
        {
            return false;
        }
        auto octree = entity->getComponent<iOctreeComponent>();
        auto meshRender = entity->getComponent<iMeshRenderComponent>();
        return octree != nullptr && octree->getState() == iEntityComponentState::Active &&
               meshRender != nullptr && !meshRender->getMeshReferences().empty();
    }

    struct RenderCoverage
    {
        int _logicalHoles = 0;
        int _renderHoles = 0;
    };

    /*! for every LOD 0 cell covered by a leaf with a mesh, checks whether a renderable block covers it
    */
    RenderCoverage checkRenderCoverage(const RingTerrainFixture &fixture)
    {
        RenderCoverage result;
        std::vector<RingTerrainFixture::Leaf> renderable;
        for (const auto &pair : fixture.blocks())
        {
            const iVoxelBlock *block = pair.second.get();
            if (isRenderable(fixture._scene, block))
            {
                RingTerrainFixture::Leaf leaf;
                leaf._block = block;
                const float64 size = static_cast<float64>(block->_size);
                leaf._min.set(block->_positionInLOD._x * size, block->_positionInLOD._y * size, block->_positionInLOD._z * size);
                leaf._max = leaf._min + iaVector3d(size, size, size);
                renderable.push_back(leaf);
            }
        }

        auto covered = [](const std::vector<RingTerrainFixture::Leaf> &leaves, const iaVector3d &center) {
            for (const auto &leaf : leaves)
            {
                if (center._x > leaf._min._x && center._x < leaf._max._x &&
                    center._y > leaf._min._y && center._y < leaf._max._y &&
                    center._z > leaf._min._z && center._z < leaf._max._z)
                {
                    return true;
                }
            }
            return false;
        };

        const auto leaves = fixture.leaves();
        const int64 cell = iVoxelBlock::VOXEL_BLOCK_SIZE;
        const int64 lowestSize = cell << 3;
        const iaVector3I bounds = fixture._bounds;
        for (int64 x = 0; x < bounds._x * lowestSize; x += cell)
        {
            for (int64 y = 0; y < bounds._y * lowestSize; y += cell)
            {
                for (int64 z = 0; z < bounds._z * lowestSize; z += cell)
                {
                    const iaVector3d center(x + cell * 0.5, y + cell * 0.5, z + cell * 0.5);
                    bool surfaceLeaf = false;
                    for (const auto &leaf : leaves)
                    {
                        if (leaf._mesh != nullptr &&
                            center._x > leaf._min._x && center._x < leaf._max._x &&
                            center._y > leaf._min._y && center._y < leaf._max._y &&
                            center._z > leaf._min._z && center._z < leaf._max._z)
                        {
                            surfaceLeaf = true;
                            break;
                        }
                    }
                    if (!surfaceLeaf)
                    {
                        // no leaf with surface here according to the LOD logic (empty space or still loading)
                        if (!covered(leaves, center))
                        {
                            result._logicalHoles++;
                        }
                        continue;
                    }
                    if (!covered(renderable, center))
                    {
                        result._renderHoles++;
                    }
                }
            }
        }
        return result;
    }

    /*! moves the observer back and forth across LOD ring boundaries and checks after every update
    (at the point where the frame would be rendered, before the next component flush) that every
    region with surface is covered by a block that is actually renderable
    */
    IAUX_TEST(VoxelTerrainRingTests, LODSwapHasNoFrameGaps)
    {
        const iaVector3I bounds(6, 2, 6);
        RingTerrainFixture fixture;
        fixture.start(4, 2, bounds, iaVector3d(300.0, 60.0, 300.0));
        fixture.settle();

        int frames = 0;
        int framesWithRenderHoles = 0;
        int totalRenderHoles = 0;
        int worstRenderHoles = 0;
        int framesWithLogicalHoles = 0;

        auto frame = [&]() {
            // System stage of this frame: load components created during the previous update
            fixture.flush();
            fixture.frame(frames % 2 == 0);
            frames++;
            // render happens now, before the next flush
            const RenderCoverage coverage = checkRenderCoverage(fixture);
            if (coverage._renderHoles > 0)
            {
                framesWithRenderHoles++;
                totalRenderHoles += coverage._renderHoles;
                worstRenderHoles = std::max(worstRenderHoles, coverage._renderHoles);
            }
            if (coverage._logicalHoles > 0)
            {
                framesWithLogicalHoles++;
            }
        };

        // fly forward and back in small steps, so blocks refine and coarsen repeatedly
        for (int pass = 0; pass < 3; ++pass)
        {
            for (int i = 0; i < 60; ++i)
            {
                fixture.moveObserver(iaVector3d(300.0 + i * 6.0, 60.0, 300.0 + i * 4.0));
                for (int s = 0; s < 3; ++s)
                {
                    frame();
                }
            }
            for (int i = 60; i >= 0; --i)
            {
                fixture.moveObserver(iaVector3d(300.0 + i * 6.0, 60.0, 300.0 + i * 4.0));
                for (int s = 0; s < 3; ++s)
                {
                    frame();
                }
            }
        }

        con_info("[lod swap gaps] frames=" << frames << " framesWithRenderHoles=" << framesWithRenderHoles
                                          << " totalRenderHoles=" << totalRenderHoles << " worst=" << worstRenderHoles
                                          << " framesWithLogicalHoles=" << framesWithLogicalHoles);
        IAUX_EXPECT_EQUAL(framesWithRenderHoles, 0);
        IAUX_EXPECT_EQUAL(framesWithLogicalHoles, 0);

        fixture.stop();
    }


    struct StrictRenderCoverage
    {
        int _logicalHoles = 0;
        int _renderHoles = 0;
        int _staleTransformBlocks = 0;
        int _missingFromOctreeBlocks = 0;
        std::vector<bool> _cellCovered;
        std::vector<bool> _cellHasSurface;
    };

    /*! checks render coverage from the render/octree pipeline's point of view:
    every drawn block must have an up-to-date world transform/matrix and be queryable
    in the scene octree at its true world bounding sphere, and every surface cell must
    be covered by such a block
    */
    StrictRenderCoverage checkStrictRenderCoverage(const RingTerrainFixture &fixture)
    {
        StrictRenderCoverage result;
        const float64 voxelSize = fixture._terrain->getVoxelSize();
        auto &octree = fixture._scene->getOctree();

        std::vector<RingTerrainFixture::Leaf> renderable;
        for (const auto &pair : fixture.blocks())
        {
            const iVoxelBlock *block = pair.second.get();
            if (!RingTerrainFixture::isDrawn(fixture._scene, block))
            {
                continue;
            }

            iEntityPtr entity = fixture._scene->getEntity(block->_entityID);
            if (entity == nullptr || !entity->isActive())
            {
                continue;
            }

            auto octreeComp = entity->getComponent<iOctreeComponent>();
            auto meshRender = entity->getComponent<iMeshRenderComponent>();
            auto transform = entity->getComponent<iTransformComponent>();
            if (octreeComp == nullptr || octreeComp->getState() != iEntityComponentState::Active ||
                meshRender == nullptr || meshRender->getState() != iEntityComponentState::Active ||
                meshRender->getMeshReferences().empty() || transform == nullptr)
            {
                continue;
            }

            const float64 sizeVoxels = static_cast<float64>(block->_size);
            const float64 blockSizeWorld = sizeVoxels * voxelSize;
            const iaVector3d expectedWorldPos(
                static_cast<float64>(block->_positionInLOD._x) * blockSizeWorld,
                static_cast<float64>(block->_positionInLOD._y) * blockSizeWorld,
                static_cast<float64>(block->_positionInLOD._z) * blockSizeWorld);
            const iaVector3d expectedWorldScale(voxelSize, voxelSize, voxelSize);

            const iaVector3d &actualWorldPos = transform->getWorldPosition();
            const iaVector3d &actualWorldScale = transform->getWorldScale();
            const iaVector3d &actualMatrixPos = transform->getWorldMatrix()._pos;

            const bool transformOK =
                (actualWorldPos - expectedWorldPos).length() < 1e-4 &&
                (actualMatrixPos - expectedWorldPos).length() < 1e-4 &&
                (actualWorldScale - expectedWorldScale).length() < 1e-6;
            if (!transformOK)
            {
                result._staleTransformBlocks++;
            }

            const iaVector3d expectedCenter = expectedWorldPos + iaVector3d(blockSizeWorld * 0.5, blockSizeWorld * 0.5, blockSizeWorld * 0.5);
            iOctreed::Objects hits;
            octree.query(iaSphered(expectedCenter, 1.0), hits);
            bool inOctreeAtWorldPos = false;
            for (const auto &obj : hits)
            {
                if (std::any_cast<iEntityID>(obj->_userData) == entity->getID())
                {
                    inOctreeAtWorldPos = true;
                    break;
                }
            }
            if (!inOctreeAtWorldPos)
            {
                result._missingFromOctreeBlocks++;
            }

            if (transformOK && inOctreeAtWorldPos)
            {
                RingTerrainFixture::Leaf leaf;
                leaf._block = block;
                leaf._min.set(block->_positionInLOD._x * sizeVoxels, block->_positionInLOD._y * sizeVoxels, block->_positionInLOD._z * sizeVoxels);
                leaf._max = leaf._min + iaVector3d(sizeVoxels, sizeVoxels, sizeVoxels);
                renderable.push_back(leaf);
            }
        }

        const auto leaves = fixture.leaves();
        const int64 cell = iVoxelBlock::VOXEL_BLOCK_SIZE;
        const int64 lowestSize = cell << 3;
        const iaVector3I bounds = fixture._bounds;
        const int64 nx = (bounds._x * lowestSize) / cell;
        const int64 ny = (bounds._y * lowestSize) / cell;
        const int64 nz = (bounds._z * lowestSize) / cell;
        const size_t totalCells = static_cast<size_t>(nx * ny * nz);
        result._cellCovered.assign(totalCells, false);
        result._cellHasSurface.assign(totalCells, false);
        std::vector<bool> cellInAnyLeaf(totalCells, false);

        auto markLeaves = [&](const std::vector<RingTerrainFixture::Leaf> &list, std::vector<bool> &grid, bool meshOnly) {
            for (const auto &leaf : list)
            {
                if (meshOnly && leaf._mesh == nullptr)
                {
                    continue;
                }
                const int64 x0 = std::max<int64>(0, static_cast<int64>(std::floor(leaf._min._x / static_cast<float64>(cell))));
                const int64 y0 = std::max<int64>(0, static_cast<int64>(std::floor(leaf._min._y / static_cast<float64>(cell))));
                const int64 z0 = std::max<int64>(0, static_cast<int64>(std::floor(leaf._min._z / static_cast<float64>(cell))));
                const int64 x1 = std::min<int64>(nx, static_cast<int64>(std::ceil(leaf._max._x / static_cast<float64>(cell))));
                const int64 y1 = std::min<int64>(ny, static_cast<int64>(std::ceil(leaf._max._y / static_cast<float64>(cell))));
                const int64 z1 = std::min<int64>(nz, static_cast<int64>(std::ceil(leaf._max._z / static_cast<float64>(cell))));
                for (int64 x = x0; x < x1; ++x)
                {
                    for (int64 y = y0; y < y1; ++y)
                    {
                        for (int64 z = z0; z < z1; ++z)
                        {
                            grid[static_cast<size_t>((x * ny + y) * nz + z)] = true;
                        }
                    }
                }
            }
        };

        markLeaves(renderable, result._cellCovered, false);
        markLeaves(leaves, cellInAnyLeaf, false);
        markLeaves(leaves, result._cellHasSurface, true);

        for (size_t i = 0; i < totalCells; ++i)
        {
            if (!result._cellHasSurface[i])
            {
                if (!cellInAnyLeaf[i])
                {
                    result._logicalHoles++;
                }
                continue;
            }
            if (!result._cellCovered[i])
            {
                result._renderHoles++;
            }
        }
        return result;
    }

    /*! simulates a realistic curved flight across LOD boundaries (including non-zero voxel size
    exponent) and verifies on every frame at render time that every active block has a valid
    world transform and is queryable in the octree at its real world position, with no dropped
    terrain coverage during swaps
    */
    IAUX_TEST(VoxelTerrainRingTests, LODSwapFlightHasNoOctreeOrTransformHoles)
    {
        auto runFlight = [&](int32 voxelSizeExponent, const char *label) {
            const iaVector3I bounds(6, 2, 6);
            const float64 voxelSize = std::ldexp(1.0, voxelSizeExponent);
            RingTerrainFixture fixture;
            fixture.start(4, 2, bounds, iaVector3d(260.0 * voxelSize, 60.0 * voxelSize, 260.0 * voxelSize));
            if (voxelSizeExponent != 0)
            {
                fixture._terrain->setVoxelSizeExponent(voxelSizeExponent);
            }
            fixture.settle();

            int frames = 0;
            int framesWithRenderHoles = 0;
            int totalRenderHoles = 0;
            int worstRenderHoles = 0;
            int framesWithLogicalHoles = 0;
            int framesWithStaleTransform = 0;
            int framesWithMissingFromOctree = 0;
            int framesWithDroppedCoverage = 0;
            std::vector<bool> prevCovered;

            auto stepFrame = [&]() {
                fixture.frame(true);
                frames++;

                const StrictRenderCoverage coverage = checkStrictRenderCoverage(fixture);
                if (coverage._renderHoles > 0)
                {
                    framesWithRenderHoles++;
                    totalRenderHoles += coverage._renderHoles;
                    worstRenderHoles = std::max(worstRenderHoles, coverage._renderHoles);
                }
                if (coverage._logicalHoles > 0)
                {
                    framesWithLogicalHoles++;
                }
                if (coverage._staleTransformBlocks > 0)
                {
                    framesWithStaleTransform++;
                }
                if (coverage._missingFromOctreeBlocks > 0)
                {
                    framesWithMissingFromOctree++;
                }
                if (!prevCovered.empty())
                {
                    int dropped = 0;
                    for (size_t i = 0; i < prevCovered.size(); ++i)
                    {
                        if (prevCovered[i] && coverage._cellHasSurface[i] && !coverage._cellCovered[i])
                        {
                            dropped++;
                        }
                    }
                    if (dropped > 0)
                    {
                        framesWithDroppedCoverage++;
                    }
                }
                prevCovered = coverage._cellCovered;
            };

            // faster forward flight with turns across multiple LOD ring boundaries, then return
            const int steps = 40;
            for (int i = 0; i <= steps; ++i)
            {
                const float64 t = static_cast<float64>(i) / static_cast<float64>(steps);
                const float64 vx = 260.0 + t * 900.0;
                const float64 vz = 260.0 + t * 700.0 + std::sin(t * 3.14159265358979323846 * 2.0) * 180.0;
                fixture.moveObserver(iaVector3d(vx * voxelSize, 60.0 * voxelSize, vz * voxelSize));
                for (int s = 0; s < 2; ++s)
                {
                    stepFrame();
                }
            }
            for (int i = steps; i >= 0; --i)
            {
                const float64 t = static_cast<float64>(i) / static_cast<float64>(steps);
                const float64 vx = 260.0 + t * 900.0;
                const float64 vz = 260.0 + t * 700.0 - std::sin(t * 3.14159265358979323846 * 2.0) * 180.0;
                fixture.moveObserver(iaVector3d(vx * voxelSize, 60.0 * voxelSize, vz * voxelSize));
                for (int s = 0; s < 2; ++s)
                {
                    stepFrame();
                }
            }

            con_info("[lod swap flight " << label << "] frames=" << frames
                                         << " renderHoleFrames=" << framesWithRenderHoles
                                         << " totalRenderHoles=" << totalRenderHoles
                                         << " worst=" << worstRenderHoles
                                         << " staleTransformFrames=" << framesWithStaleTransform
                                         << " missingOctreeFrames=" << framesWithMissingFromOctree
                                         << " droppedCoverageFrames=" << framesWithDroppedCoverage
                                         << " logicalHoleFrames=" << framesWithLogicalHoles);

            IAUX_EXPECT_EQUAL(framesWithRenderHoles, 0);
            IAUX_EXPECT_EQUAL(framesWithStaleTransform, 0);
            IAUX_EXPECT_EQUAL(framesWithMissingFromOctree, 0);
            IAUX_EXPECT_EQUAL(framesWithDroppedCoverage, 0);
            IAUX_EXPECT_EQUAL(framesWithLogicalHoles, 0);

            fixture.stop();
        };

        runFlight(0, "exp0");
        runFlight(-1, "exp-1");
    }

IAUX_TEST(VoxelTerrainRingTests, RingSelectionRadius1)
{
    const int failures = runRingSelectionTest(1, "R1");
    IAUX_EXPECT_EQUAL(failures, 0);
}

IAUX_TEST(VoxelTerrainRingTests, RingSelectionRadius2)
{
    const int failures = runRingSelectionTest(2, "R2");
    IAUX_EXPECT_EQUAL(failures, 0);
}

/*! blocks that survive the deletion of a neighbour must recompute their neighbour LOD mask.
compares the stored mask of every drawn block with the mask calcLODTransition would compute now
*/
IAUX_TEST(VoxelTerrainRingTests, DeletedBlocksLeaveNeighboursWithUpdatedLODMask)
{
    const iaVector3I bounds(24, 2, 24);
    RingTerrainFixture fixture;
    fixture.start(4, 1, bounds, iaVector3d(300.0, 60.0, 300.0));

    static const uint8 masks[6] = {0x20, 0x10, 0x08, 0x04, 0x02, 0x01};
    int totalStale = 0;
    int totalDeleted = 0;

    const std::vector<iaVector3d> positions = {
        iaVector3d(300.0, 60.0, 300.0),
        iaVector3d(4800.0, 60.0, 4800.0),
        iaVector3d(97.0, 60.0, 640.0),
        iaVector3d(420.0, 60.0, 130.0),
        iaVector3d(300.0, 60.0, 300.0)};

    std::set<uint64> previousIDs;
    for (size_t p = 0; p < positions.size(); ++p)
    {
        fixture.moveObserver(positions[p]);
        fixture.settle();

        const auto &blocks = fixture.blocks();
        std::set<uint64> ids;
        for (const auto &pair : blocks)
        {
            ids.insert(pair.first);
        }
        for (uint64 id : previousIDs)
        {
            if (ids.find(id) == ids.end())
            {
                totalDeleted++;
            }
        }
        previousIDs = ids;

        int stale = 0;
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (!RingTerrainFixture::isDrawn(fixture._scene, block))
            {
                continue;
            }
            static const iaVector3I offsets[6] = {
                iaVector3I(1, 0, 0),
                iaVector3I(-1, 0, 0),
                iaVector3I(0, 1, 0),
                iaVector3I(0, -1, 0),
                iaVector3I(0, 0, 1),
                iaVector3I(0, 0, -1)};

            uint8 expected = 0;
            if (block->_lod < 3)
            {
                const int64 extentScale = static_cast<int64>(1LL << (3 - block->_lod));
                const int64 maxX = bounds._x * extentScale;
                const int64 maxY = bounds._y * extentScale;
                const int64 maxZ = bounds._z * extentScale;

                for (int i = 0; i < 6; ++i)
                {
                    const iaVector3I neighbourPos = block->_positionInLOD + offsets[i];
                    if (neighbourPos._x < 0 || neighbourPos._y < 0 || neighbourPos._z < 0 ||
                        neighbourPos._x >= maxX || neighbourPos._y >= maxY || neighbourPos._z >= maxZ)
                    {
                        continue;
                    }

                    auto neighbour = blocks.find(block->_neighbours[i]);
                    if (neighbour == blocks.end() || !neighbour->second->_inRange)
                    {
                        expected |= masks[i];
                    }
                }
            }
            if (expected != block->_neighboursLOD)
            {
                stale++;
            }
        }
        con_info("[deleted neighbours] pos " << p << " blocks=" << blocks.size() << " deletedSinceLast=" << totalDeleted << " staleMasks=" << stale);
        totalStale += stale;
    }

    IAUX_EXPECT_GREATER_THEN(totalDeleted, 0);
    IAUX_EXPECT_EQUAL(totalStale, 0);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainRingTests, NoTwoLevelStepWhileLoadingAndMoving)
{
    const iaVector3I bounds(6, 2, 6);
    RingTerrainFixture fixture;
    fixture.start(4, 1, bounds, iaVector3d(300.0, 60.0, 300.0));

    int worstTwoLevel = 0;
    int stepsWithTwoLevel = 0;
    auto run = [&](int steps) {
        for (int i = 0; i < steps; ++i)
        {
            fixture.frame(i % 3 == 0);
            const int twoLevel = countTwoLevelAdjacencies(fixture.leaves());
            if (twoLevel > 0)
            {
                stepsWithTwoLevel++;
                worstTwoLevel = std::max(worstTwoLevel, twoLevel);
            }
        }
    };

    run(400);
    // move across block borders in small steps and in big jumps
    for (int i = 0; i < 30; ++i)
    {
        fixture.moveObserver(iaVector3d(300.0 + i * 7.0, 60.0, 300.0 + i * 3.0));
        run(6);
    }
    fixture.moveObserver(iaVector3d(700.0, 60.0, 120.0));
    run(300);
    fixture.moveObserver(iaVector3d(120.0, 60.0, 700.0));
    run(300);
    fixture.moveObserver(iaVector3d(330.0, 60.0, 330.0));
    run(300);

    con_info("[ring loading] stepsWithTwoLevel=" << stepsWithTwoLevel << " worst=" << worstTwoLevel);
    IAUX_EXPECT_EQUAL(stepsWithTwoLevel, 0);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainTests, VoxelSizeWorldToVoxelRaycastAndEdit)
{
    SystemTestFixture fixture;
    fixture.start("vt_voxel_size_edit_test", 10000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(0.5, 0.5, 0.5)));

    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(),
        2,
        2,
        iaVector3I(2, 2, 2)));
    // exponent -5: one voxel is 1/32 of a world unit, so a 32^3 block is one unit wide
    const int32 voxelSizeExponent = -5;
    terrainComp->setVoxelSizeExponent(voxelSizeExponent);
    const float64 voxelSize = terrainComp->getVoxelSize();
    IAUX_EXPECT_EQUAL(voxelSize, 1.0 / 32.0);
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    iVoxelTerrainSystem &terrainSystem = *fixture.createSystem<iVoxelTerrainSystem>();

    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    iEntitySceneUpdateContext updCtx{iaTime::getNow(), iEntitySystemStage::Update, scene, nullptr};

    // the flat plane is solid below voxel y=10
    for (int i = 0; i < 200; ++i)
    {
        fixture.frame();
        if (terrainComp->getVoxelDensity(iaVector3I(16, 4, 16)) == 255)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 4, 16)), 255);

    // world positions converted to voxel coordinates by dividing by the voxel size
    const iaVector3d worldFrom(0.5, 50.0 / 32.0, 0.5);
    const iaVector3d worldTo(0.5, 4.0 / 32.0, 0.5);
    iaVector3I outside, inside;
    const bool hit = terrainComp->castRay((worldFrom / voxelSize).convert<int64>(), (worldTo / voxelSize).convert<int64>(), outside, inside);
    IAUX_EXPECT_TRUE(hit);
    IAUX_EXPECT_EQUAL(inside._x, 16);
    IAUX_EXPECT_EQUAL(inside._z, 16);
    IAUX_EXPECT_TRUE(inside._y < 10);
    IAUX_EXPECT_TRUE(outside._y >= 10);

    // edit at a world position: world (0.5, 5/32, 0.5) is voxel (16, 5, 16)
    const iaVector3d worldEdit(0.5, 5.0 / 32.0, 0.5);
    const iaVector3I editVoxel = (worldEdit / voxelSize).convert<int64>();
    IAUX_EXPECT_EQUAL(editVoxel._y, 5);
    terrainComp->modify(iaSphereI(editVoxel, 4), 0);
    for (int i = 0; i < 40; ++i)
    {
        terrainSystem.updateScene(updCtx);
        if (terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)) == 0)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)), 0);
    // the carved sphere has a radius of 4 voxels = 1/8 world unit, voxels outside it stay solid
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 0, 16)), 255);
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(24, 5, 16)), 255);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainNegativeTests, ObserverInNegativeSpaceStreamsNegativeBlocks)
{
    SystemTestFixture fixture;
    fixture.start("vt_negative_stream_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(-300.0, 20.0, -300.0)));

    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(),
        3,
        1));
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
    bool negativeLowest = false;
    for (int i = 0; i < 3000; ++i)
    {
        fixture.frame();
        negativeLowest = false;
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (block->_lod + 1 == terrainComp->getLODCount() && block->_positionInLOD._x < 0 && block->_positionInLOD._z < 0)
            {
                negativeLowest = true;
            }
        }
        if (negativeLowest && i > 2500)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    IAUX_EXPECT_TRUE(negativeLowest);

    bool negativeNamed = false;
    bool negativeEntityPlaced = true;
    size_t namedBlocks = 0;
    for (const auto &pair : blocks)
    {
        const iVoxelBlock *block = pair.second.get();
        if (!block->_entityID.isValid())
        {
            continue;
        }
        iEntityPtr entity = scene->getEntity(block->_entityID);
        if (entity == nullptr)
        {
            continue;
        }
        namedBlocks++;
        std::vector<iaString> parts;
        entity->getName().split("_", parts);
        if (parts.size() != 6 || parts[0] != "voxel" || parts[1] != "block" || parts[5] != iaString("lod") + iaString::toString(block->_lod))
        {
            negativeEntityPlaced = false;
            continue;
        }
        if (parts[2] != iaString::toString(block->_positionInLOD._x) ||
            parts[3] != iaString::toString(block->_positionInLOD._y) ||
            parts[4] != iaString::toString(block->_positionInLOD._z))
        {
            negativeEntityPlaced = false;
        }
        if (block->_positionInLOD._x < 0 || block->_positionInLOD._z < 0)
        {
            negativeNamed = true;
            const auto transform = entity->getComponent<iTransformComponent>();
            const float64 blockSize = static_cast<float64>(block->_size);
            if (transform == nullptr ||
                std::abs(transform->getPosition()._x - static_cast<float64>(block->_positionInLOD._x) * blockSize) > 1e-6 ||
                std::abs(transform->getPosition()._z - static_cast<float64>(block->_positionInLOD._z) * blockSize) > 1e-6)
            {
                negativeEntityPlaced = false;
            }
        }
    }
    IAUX_EXPECT_TRUE(namedBlocks > 0);
    IAUX_EXPECT_TRUE(negativeNamed);
    IAUX_EXPECT_TRUE(negativeEntityPlaced);

    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(-300, 4, -300)), 255);
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(-300, 20, -300)), 0);
    bool lod0NegativeOne = false;
    for (const auto &pair : blocks)
    {
        const iVoxelBlock *b = pair.second.get();
        if (b->_lod == 0 && b->_positionInLOD == iaVector3I(-1, 0, -1) && b->_voxelData != nullptr)
        {
            lod0NegativeOne = true;
        }
    }
    if (lod0NegativeOne)
    {
        IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(-1, 4, -1)), 255);
    }

    fixture.stop();
}

IAUX_TEST(VoxelTerrainNegativeTests, NegativeParentAndChildBlockKeysMatch)
{
    SystemTestFixture fixture;
    fixture.start("vt_negative_keys_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(-300.0, 20.0, -300.0)));

    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(),
        3,
        1));
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
    for (int i = 0; i < 3000; ++i)
    {
        fixture.frame();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    size_t checked = 0;
    size_t mismatches = 0;
    for (const auto &pair : blocks)
    {
        const iVoxelBlock *block = pair.second.get();
        if (block->_lod + 1 >= terrainComp->getLODCount())
        {
            continue;
        }
        auto parentIter = blocks.find(block->_parent);
        if (parentIter == blocks.end())
        {
            continue;
        }
        const iVoxelBlock *parent = parentIter->second.get();
        if (parent->_positionInLOD._x >= 0 && parent->_positionInLOD._z >= 0)
        {
            continue;
        }
        const iaVector3I base = parent->_positionInLOD * 2;
        const iaVector3I delta = block->_positionInLOD - base;
        if (delta._x < 0 || delta._x > 1 || delta._y < 0 || delta._y > 1 || delta._z < 0 || delta._z > 1)
        {
            mismatches++;
        }
        if (block->_lod + 1 != parent->_lod)
        {
            mismatches++;
        }
        checked++;
    }
    IAUX_EXPECT_TRUE(checked > 0);
    IAUX_EXPECT_EQUAL(mismatches, size_t(0));

    fixture.stop();
}

namespace
{
    bool runInfiniteTerrainRenderTest(const iaVector3d &observerPosition, uint32 lodCount, const iaux::iaString &sceneName)
    {
        SystemTestFixture fixture;
        fixture.start(sceneName);
        iEntityScenePtr scene = fixture._scene;

        iEntityPtr observer = scene->createEntity("observer");
        observer->addComponent(new iTransformComponent(observerPosition));

        iEntityPtr terrainEntity = scene->createEntity("terrain");
        terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
        auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent());
        terrainComp->setLODCount(lodCount);
        terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));
        terrainComp->setObserver(observer->getID());

        fixture.createSystem<iTransformSystem>();
        fixture.createSystem<iVoxelTerrainSystem>();
        scene->addSystem(iTransformSystem::getTypeName());
        scene->addSystem(iVoxelTerrainSystem::getTypeName());

        for (int i = 0; i < 200; ++i)
        {
            fixture.frame();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));

        const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
        const auto start = std::chrono::steady_clock::now();
        int32 lod0MeshesNearObserver = 0;
        size_t maxBlocks = 0;
        uint32 maxQueued = 0;
        bool farNegative = false;
        bool farPositive = false;

        for (int i = 0; i < 20000; ++i)
        {
            fixture.frame();
            maxBlocks = std::max(maxBlocks, blocks.size());
            maxQueued = std::max(maxQueued, iTaskManager::getInstance().getQueuedRegularTaskCount());

            lod0MeshesNearObserver = 0;
            farNegative = false;
            farPositive = false;
            for (const auto &pair : blocks)
            {
                const iVoxelBlock *block = pair.second.get();
                if (lodCount == iVoxelTerrainComponent::MAX_LOD_COUNT && block->_entityID.isValid())
                {
                    iEntityPtr farEntity = scene->getEntity(block->_entityID);
                    if (farEntity != nullptr && farEntity->isLocallyActive())
                    {
                        auto farMesh = farEntity->getComponent<iMeshRenderComponent>();
                        auto farOctree = farEntity->getComponent<iOctreeComponent>();
                        if (farMesh != nullptr && !farMesh->getMeshReferences().empty() && farOctree != nullptr &&
                            farOctree->getState() == iEntityComponentState::Active)
                        {
                            const float64 size = static_cast<float64>(block->_size);
                            const float64 centerX = (static_cast<float64>(block->_positionInLOD._x) + 0.5) * size;
                            const float64 centerZ = (static_cast<float64>(block->_positionInLOD._z) + 0.5) * size;
                            if (centerX < -100000.0 && centerZ < -100000.0)
                            {
                                farNegative = true;
                            }
                            if (centerX > 100000.0 && centerZ > 100000.0)
                            {
                                farPositive = true;
                            }
                        }
                    }
                }
                if (block->_lod != 0 || !block->_entityID.isValid())
                {
                    continue;
                }

                iEntityPtr blockEntity = scene->getEntity(block->_entityID);
                if (blockEntity == nullptr || !blockEntity->isLocallyActive())
                {
                    continue;
                }

                auto meshRender = blockEntity->getComponent<iMeshRenderComponent>();
                if (meshRender == nullptr || meshRender->getMeshReferences().empty())
                {
                    continue;
                }

                const float64 blockSize = static_cast<float64>(block->_size);
                const iaVector3d blockCenter(
                    (static_cast<float64>(block->_positionInLOD._x) + 0.5) * blockSize,
                    (static_cast<float64>(block->_positionInLOD._y) + 0.5) * blockSize,
                    (static_cast<float64>(block->_positionInLOD._z) + 0.5) * blockSize);
                if ((blockCenter - observerPosition).length() < 512.0)
                {
                    lod0MeshesNearObserver++;
                }
            }

            const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            const bool farVisible = lodCount != iVoxelTerrainComponent::MAX_LOD_COUNT || (farNegative && farPositive);
            if ((lod0MeshesNearObserver > 0 && farVisible) || seconds > 90.0)
            {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        const bool defaultOctree = scene->getOctree().getVolume()._halfEdgeLength == iEntityScene::DEFAULT_OCTREE_HALF_EDGE;
        fixture.stop();
        const bool farVisible = lodCount != iVoxelTerrainComponent::MAX_LOD_COUNT || (farNegative && farPositive);
        return lod0MeshesNearObserver > 0 && farVisible && defaultOctree && maxBlocks < 30000 && maxQueued < 20000;
    }
}


IAUX_TEST(VoxelTerrainInfiniteTests, InfiniteTerrainRendersNearOrigin)
{
    IAUX_EXPECT_TRUE(runInfiniteTerrainRenderTest(iaVector3d(16.0, 20.0, 16.0), 5, "vt_infinite_origin_test"));
}

IAUX_TEST(VoxelTerrainInfiniteTests, InfiniteTerrainRendersInNegativeSpace)
{
    IAUX_EXPECT_TRUE(runInfiniteTerrainRenderTest(iaVector3d(-300.0, 20.0, -300.0), 5, "vt_infinite_negative_test"));
}

IAUX_TEST(VoxelTerrainInfiniteTests, InfiniteTerrainWithDefaultLODCountRenders)
{
    IAUX_EXPECT_TRUE(runInfiniteTerrainRenderTest(iaVector3d(16.0, 20.0, 16.0), 11, "vt_infinite_lod11_test"));
}

namespace
{
    struct DiscoveryExtent
    {
        size_t _roots = 0;
        size_t _violations = 0;
        int64 _minX = std::numeric_limits<int64>::max();
        int64 _maxX = std::numeric_limits<int64>::lowest();
        int64 _minY = std::numeric_limits<int64>::max();
        int64 _maxY = std::numeric_limits<int64>::lowest();
        int64 _minZ = std::numeric_limits<int64>::max();
        int64 _maxZ = std::numeric_limits<int64>::lowest();
    };

    DiscoveryExtent measureDiscoveryExtent(iVoxelTerrainComponentPtr terrain, const iaVector3I &start, const iaVector3I &stop)
    {
        DiscoveryExtent extent;
        const auto &blocks = terrain->*get(VoxelBlocksMapTag());
        const uint32 topLOD = terrain->getLODCount() - 1;
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (block->_lod != topLOD)
            {
                continue;
            }
            extent._roots++;
            const iaVector3I &pos = block->_positionInLOD;
            extent._minX = std::min(extent._minX, pos._x);
            extent._maxX = std::max(extent._maxX, pos._x);
            extent._minY = std::min(extent._minY, pos._y);
            extent._maxY = std::max(extent._maxY, pos._y);
            extent._minZ = std::min(extent._minZ, pos._z);
            extent._maxZ = std::max(extent._maxZ, pos._z);
            if (pos._x < start._x || pos._x >= stop._x ||
                pos._y < start._y || pos._y >= stop._y ||
                pos._z < start._z || pos._z >= stop._z)
            {
                extent._violations++;
            }
        }
        return extent;
    }

    void runDiscoveryFrames(SystemTestFixture &fixture, iVoxelTerrainComponentPtr terrain, size_t expectedRoots)
    {
        const auto &blocks = terrain->*get(VoxelBlocksMapTag());
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 2000; ++i)
        {
            fixture.frame();
            size_t roots = 0;
            for (const auto &pair : blocks)
            {
                if (pair.second->_lod + 1 == terrain->getLODCount())
                {
                    roots++;
                }
            }
            if (i > 2 && roots == expectedRoots)
            {
                break;
            }
            if (std::chrono::steady_clock::now() - start > std::chrono::seconds(10))
            {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    void checkSmallVerticalDiscovery(const iaVector3d &observerPosition, const iaVector3I &center, const char *name,
                                     DiscoveryExtent &initial, DiscoveryExtent &expanded, size_t &violatingBlocks)
    {
        SystemTestFixture fixture;
        fixture.start(name);
        iEntityScenePtr scene = fixture._scene;

        iEntityPtr observer = scene->createEntity("observer");
        observer->addComponent(new iTransformComponent(observerPosition));

        TestVoxelGenerator gen;
        iEntityPtr terrainEntity = scene->createEntity("terrain");
        terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
        auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
            iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
            iVoxelTerrainPlacePropsDelegate(),
            2,
            1));
        terrainComp->setObserver(observer->getID());
        terrainComp->setDiscoveryDistance(iaVector3I(6, 1, 3));

        fixture.createSystem<iTransformSystem>();
        fixture.createSystem<iVoxelTerrainSystem>();
        scene->addSystem(iTransformSystem::getTypeName());
        scene->addSystem(iVoxelTerrainSystem::getTypeName());

        const iaVector3I first(6, 1, 3);
        runDiscoveryFrames(fixture, terrainComp, 12 * 2 * 6);
        initial = measureDiscoveryExtent(terrainComp, center - first, center + first);

        terrainComp->setDiscoveryDistance(iaVector3I(2, 3, 2));
        const iaVector3I second(2, 3, 2);
        runDiscoveryFrames(fixture, terrainComp, 4 * 6 * 4);
        expanded = measureDiscoveryExtent(terrainComp, center - second, center + second);

        terrainComp->setDiscoveryDistance(first);
        runDiscoveryFrames(fixture, terrainComp, 12 * 2 * 6);

        const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
        violatingBlocks = 0;
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *root = pair.second.get();
            while (root != nullptr && root->_lod + 1 < terrainComp->getLODCount())
            {
                auto parent = blocks.find(root->_parent);
                root = parent != blocks.end() ? parent->second.get() : nullptr;
            }
            if (root == nullptr)
            {
                continue;
            }
            const int64 dy = root->_positionInLOD._y - center._y;
            if (dy < -1 || dy > 1)
            {
                violatingBlocks++;
            }
        }

        fixture.stop();
    }
}

IAUX_TEST(VoxelTerrainDiscoveryTests, SmallVerticalDistanceLimitsStreamingNearOrigin)
{
    DiscoveryExtent initial;
    DiscoveryExtent expanded;
    size_t violatingBlocks = 0;
    checkSmallVerticalDiscovery(iaVector3d(16.0, 20.0, 16.0), iaVector3I(0, 0, 0), "vt_discovery_origin_test",
                                initial, expanded, violatingBlocks);

    IAUX_EXPECT_EQUAL(initial._roots, size_t(12 * 2 * 6));
    IAUX_EXPECT_EQUAL(initial._violations, size_t(0));
    IAUX_EXPECT_EQUAL(initial._minX, -6);
    IAUX_EXPECT_EQUAL(initial._maxX, 5);
    IAUX_EXPECT_EQUAL(initial._minY, -1);
    IAUX_EXPECT_EQUAL(initial._maxY, 0);
    IAUX_EXPECT_EQUAL(initial._minZ, -3);
    IAUX_EXPECT_EQUAL(initial._maxZ, 2);

    IAUX_EXPECT_EQUAL(expanded._roots, size_t(4 * 6 * 4));
    IAUX_EXPECT_EQUAL(expanded._violations, size_t(0));
    IAUX_EXPECT_EQUAL(expanded._minY, -3);
    IAUX_EXPECT_EQUAL(expanded._maxY, 2);
    IAUX_EXPECT_EQUAL(violatingBlocks, size_t(0));
}

IAUX_TEST(VoxelTerrainDiscoveryTests, SmallVerticalDistanceLimitsStreamingInNegativeSpace)
{
    DiscoveryExtent initial;
    DiscoveryExtent expanded;
    size_t violatingBlocks = 0;
    checkSmallVerticalDiscovery(iaVector3d(-300.0, -300.0, -300.0), iaVector3I(-5, -5, -5), "vt_discovery_negative_test",
                                initial, expanded, violatingBlocks);

    IAUX_EXPECT_EQUAL(initial._roots, size_t(12 * 2 * 6));
    IAUX_EXPECT_EQUAL(initial._violations, size_t(0));
    IAUX_EXPECT_EQUAL(initial._minY, -6);
    IAUX_EXPECT_EQUAL(initial._maxY, -5);
    IAUX_EXPECT_EQUAL(expanded._roots, size_t(4 * 6 * 4));
    IAUX_EXPECT_EQUAL(expanded._violations, size_t(0));
    IAUX_EXPECT_EQUAL(violatingBlocks, size_t(0));
}

IAUX_TEST(VoxelTerrainDiscoveryTests, FiniteTerrainClampsDiscoveryDistanceToBounds)
{
    SystemTestFixture fixture;
    fixture.start("vt_discovery_finite_test");
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(16.0, 20.0, 16.0)));

    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(),
        2,
        1,
        iaVector3I(4, 3, 4)));
    terrainComp->setObserver(observer->getID());
    terrainComp->setDiscoveryDistance(iaVector3I(10, 10, 10));

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    runDiscoveryFrames(fixture, terrainComp, 4 * 3 * 4);
    const DiscoveryExtent clipped = measureDiscoveryExtent(terrainComp, iaVector3I(0, 0, 0), iaVector3I(4, 3, 4));
    IAUX_EXPECT_EQUAL(clipped._roots, size_t(4 * 3 * 4));
    IAUX_EXPECT_EQUAL(clipped._violations, size_t(0));

    terrainComp->setDiscoveryDistance(iaVector3I(2, 1, 10));
    runDiscoveryFrames(fixture, terrainComp, 2 * 1 * 4);
    const DiscoveryExtent smaller = measureDiscoveryExtent(terrainComp, iaVector3I(0, 0, 0), iaVector3I(2, 1, 4));
    IAUX_EXPECT_EQUAL(smaller._roots, size_t(2 * 1 * 4));
    IAUX_EXPECT_EQUAL(smaller._violations, size_t(0));

    fixture.stop();
}

namespace
{
    struct InfiniteEditorResult
    {
        int32 _nearBlockEntities = 0;
        int32 _activeNearBlockEntities = 0;
        size_t _blocks = 0;
        size_t _roots = 0;
        double _seconds = 0.0;
    };

    int32 _finiteFrames = 300;

    InfiniteEditorResult runInfiniteEditorTerrainTest(uint32 lodCount, const iaux::iaString &sceneName)
    {
        InfiniteEditorResult result;
        SystemTestFixture fixture;
        fixture.start(sceneName, 100000.0);
        iEntityScenePtr scene = fixture._scene;

        iEntityScenePtr overlayScene = iEntitySystemModule::getInstance().createScene(sceneName + "_overlay");
        iEntitySystemModule::getInstance().activateScene(overlayScene);
        iEntityPtr camera = overlayScene->createEntity("mica_camera_arc_camera");
        camera->addComponent(new iTransformComponent(iaVector3d(0.0, 30.0, 50.0)));

        iEntityPtr terrainEntity = scene->createEntity("terrain");
        auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent());
        terrainComp->setLODCount(lodCount);
        terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));

        fixture.createSystem<iTransformSystem>();
        iVoxelTerrainSystem *terrainSystem = fixture.createSystem<iVoxelTerrainSystem>();
        scene->addSystem(iTransformSystem::getTypeName());
        scene->addSystem(iVoxelTerrainSystem::getTypeName());
        terrainSystem->setOverrideObserver(overlayScene->getID(), camera->getID());

        for (int i = 0; i < _finiteFrames; ++i)
        {
            fixture.frame(true);
        }

        terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));

        const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
        const iaVector3d observerPosition(0.0, 30.0, 50.0);
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 20000; ++i)
        {
            fixture.frame(true);

            result._nearBlockEntities = 0;
            result._activeNearBlockEntities = 0;
            result._blocks = blocks.size();
            result._roots = 0;
            for (const auto &pair : blocks)
            {
                const iVoxelBlock *block = pair.second.get();
                if (block->_lod + 1 == terrainComp->getLODCount())
                {
                    result._roots++;
                }
                if (!block->_entityID.isValid())
                {
                    continue;
                }
                iEntityPtr blockEntity = scene->getEntity(block->_entityID);
                if (blockEntity == nullptr)
                {
                    continue;
                }
                const float64 blockSize = static_cast<float64>(block->_size);
                const iaVector3d blockCenter(
                    (static_cast<float64>(block->_positionInLOD._x) + 0.5) * blockSize,
                    (static_cast<float64>(block->_positionInLOD._y) + 0.5) * blockSize,
                    (static_cast<float64>(block->_positionInLOD._z) + 0.5) * blockSize);
                if ((blockCenter - observerPosition).length() < 4.0 * blockSize + 256.0)
                {
                    result._nearBlockEntities++;
                    if (blockEntity->isLocallyActive())
                    {
                        result._activeNearBlockEntities++;
                    }
                }
            }

            result._seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            if (result._activeNearBlockEntities > 0 || result._seconds > 30.0)
            {
                break;
            }
        }

        terrainSystem->clearOverrideObserver();
        iEntitySystemModule::getInstance().destroyScene(overlayScene->getID());
        fixture.stop();
        return result;
    }
}

IAUX_TEST(VoxelTerrainInfiniteTests, ProjectOctreeInfiniteTerrainCreatesBlockEntitiesNearEditorCamera)
{
    for (int run = 0; run < 8; ++run)
    {
        _finiteFrames = run < 4 ? 300 : run;
        const InfiniteEditorResult result = runInfiniteEditorTerrainTest(5, "vt_infinite_project_lod5_test");
        IAUX_EXPECT_TRUE(result._nearBlockEntities > 0);
        IAUX_EXPECT_TRUE(result._activeNearBlockEntities > 0);
    }
}

IAUX_TEST(VoxelTerrainInfiniteTests, ProjectOctreeInfiniteTerrainWithDefaultLODCountCreatesBlockEntitiesNearEditorCamera)
{
    for (int run = 0; run < 4; ++run)
    {
        const InfiniteEditorResult result = runInfiniteEditorTerrainTest(11, "vt_infinite_project_lod11_test");
        IAUX_EXPECT_TRUE(result._nearBlockEntities > 0);
        IAUX_EXPECT_TRUE(result._activeNearBlockEntities > 0);
    }
}

namespace
{
    struct NearEntityCount
    {
        int32 _entities = 0;
        int32 _active = 0;
        size_t _blocks = 0;
        size_t _roots = 0;
    };

    NearEntityCount countNearBlockEntities(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain, const iaVector3d &observerPosition)
    {
        NearEntityCount result;
        const auto &blocks = terrain->*get(VoxelBlocksMapTag());
        result._blocks = blocks.size();
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (block->_lod + 1 == terrain->getLODCount())
            {
                result._roots++;
            }
            if (!block->_entityID.isValid())
            {
                continue;
            }
            iEntityPtr blockEntity = scene->getEntity(block->_entityID);
            if (blockEntity == nullptr)
            {
                continue;
            }
            const float64 blockSize = static_cast<float64>(block->_size);
            const iaVector3d blockCenter(
                (static_cast<float64>(block->_positionInLOD._x) + 0.5) * blockSize,
                (static_cast<float64>(block->_positionInLOD._y) + 0.5) * blockSize,
                (static_cast<float64>(block->_positionInLOD._z) + 0.5) * blockSize);
            if ((blockCenter - observerPosition).length() < 4.0 * blockSize + 256.0)
            {
                result._entities++;
                if (blockEntity->isLocallyActive())
                {
                    result._active++;
                }
            }
        }
        return result;
    }

    NearEntityCount waitForNearBlockEntities(SystemTestFixture &fixture, iVoxelTerrainComponentPtr terrain, const iaVector3d &observerPosition, double timeoutSeconds)
    {
        const auto start = std::chrono::steady_clock::now();
        NearEntityCount result;
        for (int i = 0; i < 100000; ++i)
        {
            fixture.frame(true);
            result = countNearBlockEntities(fixture._scene, terrain, observerPosition);
            const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            if (result._active > 0 || seconds > timeoutSeconds)
            {
                break;
            }
        }
        return result;
    }

}

IAUX_TEST(VoxelTerrainSwitchTests, SwitchingFiniteInfiniteFiniteKeepsBlockEntitiesNearObserver)
{
    SystemTestFixture fixture;
    fixture.start("vt_switch_roundtrip_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityScenePtr overlayScene = iEntitySystemModule::getInstance().createScene("vt_switch_roundtrip_overlay");
    iEntitySystemModule::getInstance().activateScene(overlayScene);
    iEntityPtr camera = overlayScene->createEntity("mica_camera_arc_camera");
    const iaVector3d observerPosition(0.0, 30.0, 50.0);
    camera->addComponent(new iTransformComponent(observerPosition));

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent());
    terrainComp->setLODCount(5);
    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));

    fixture.createSystem<iTransformSystem>();
    iVoxelTerrainSystem *terrainSystem = fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());
    terrainSystem->setOverrideObserver(overlayScene->getID(), camera->getID());

    const NearEntityCount finiteBefore = waitForNearBlockEntities(fixture, terrainComp, observerPosition, 30.0);
    IAUX_EXPECT_TRUE(finiteBefore._entities > 0);
    IAUX_EXPECT_TRUE(finiteBefore._active > 0);

    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));

    const NearEntityCount infinite = waitForNearBlockEntities(fixture, terrainComp, observerPosition, 30.0);
    IAUX_EXPECT_TRUE(infinite._entities > 0);
    IAUX_EXPECT_TRUE(infinite._active > 0);

    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));

    const NearEntityCount finiteAfter = waitForNearBlockEntities(fixture, terrainComp, observerPosition, 30.0);
    IAUX_EXPECT_TRUE(finiteAfter._entities > 0);
    IAUX_EXPECT_TRUE(finiteAfter._active > 0);

    terrainSystem->clearOverrideObserver();
    iEntitySystemModule::getInstance().destroyScene(overlayScene->getID());
    fixture.stop();
}

namespace
{
    struct SlowCountingGenerator
    {
        std::atomic<int32> _generateCount{0};

        void generate(iVoxelBlockInfo *voxelBlockInfo)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
            _generateCount++;

            const uint32 lodFactor = 1u << voxelBlockInfo->_lod;
            iVoxelData *voxelData = voxelBlockInfo->_voxelData;
            const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * static_cast<int64>(lodFactor));
            const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;
            const uint64 size = voxelBlockInfo->_size;

            voxelData->setClearValue(0);
            voxelData->initData(size, size, size);

            bool hasSolid = false;
            bool hasAir = false;
            for (int64 x = 0; x < voxelData->getWidth(); ++x)
            {
                for (int64 z = 0; z < voxelData->getDepth(); ++z)
                {
                    for (int64 y = 0; y < voxelData->getHeight(); ++y)
                    {
                        const float64 worldY = y * static_cast<float64>(lodFactor) + offset._y + lodOffset._y;
                        if (worldY < 10.0)
                        {
                            voxelData->setVoxelDensity(iaVector3I(x, y, z), 255);
                            hasSolid = true;
                        }
                        else
                        {
                            hasAir = true;
                        }
                    }
                }
            }
            voxelBlockInfo->_transition = hasSolid && hasAir;
        }
    };

    int32 countBlockEntities(iEntityScenePtr scene, iVoxelTerrainComponentPtr terrain)
    {
        int32 count = 0;
        const auto &blocks = terrain->*get(VoxelBlocksMapTag());
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (block->_entityID.isValid() && scene->getEntity(block->_entityID) != nullptr)
            {
                count++;
            }
        }
        return count;
    }
}

IAUX_TEST(VoxelTerrainTaskTests, SizeSwitchDropsQueuedTasksOfRemovedBlocks)
{
    SystemTestFixture fixture;
    fixture.start("vt_switch_queue_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(16.0, 20.0, 16.0)));

    SlowCountingGenerator generator;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&generator, &SlowCountingGenerator::generate),
        iVoxelTerrainPlacePropsDelegate(),
        5,
        1,
        iaVector3I(4, 2, 4)));
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    uint32 maxQueuedFinite = 0;
    for (int i = 0; i < 60; ++i)
    {
        fixture.frame(true);
        maxQueuedFinite = std::max(maxQueuedFinite, iTaskManager::getInstance().getQueuedRegularTaskCount());
    }

    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    fixture.frame();
    const uint32 queuedAfterSwitch = iTaskManager::getInstance().getQueuedRegularTaskCount();

    uint32 maxQueuedInfinite = queuedAfterSwitch;
    for (int i = 0; i < 40; ++i)
    {
        fixture.frame(true);
        maxQueuedInfinite = std::max(maxQueuedInfinite, iTaskManager::getInstance().getQueuedRegularTaskCount());
    }

    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));
    fixture.frame();
    const uint32 queuedAfterSwitchBack = iTaskManager::getInstance().getQueuedRegularTaskCount();

    IAUX_EXPECT_TRUE(queuedAfterSwitch < 2500);
    IAUX_EXPECT_TRUE(queuedAfterSwitchBack < 200);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainTaskTests, InfiniteTerrainShowsNearBlocksBeforeFarCoarseBlocksAreGenerated)
{
    SystemTestFixture fixture;
    fixture.start("vt_first_entities_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(16.0, 20.0, 16.0)));

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent());
    terrainComp->setLODCount(5);
    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    terrainComp->setObserver(observer->getID());

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    const auto &blocks = terrainComp->*get(VoxelBlocksMapTag());
    const auto start = std::chrono::steady_clock::now();
    double secondsToFirstEntity = -1.0;
    size_t generatedRootsAtFirstEntity = 0;
    size_t roots = 0;
    for (int i = 0; i < 20000; ++i)
    {
        fixture.frame(true);
        roots = 0;
        size_t generatedRoots = 0;
        for (const auto &pair : blocks)
        {
            const iVoxelBlock *block = pair.second.get();
            if (block->_lod + 1 == terrainComp->getLODCount())
            {
                roots++;
                if (block->_voxelData != nullptr || block->_state == iVoxelBlockState::Ready)
                {
                    generatedRoots++;
                }
            }
        }
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        if (countBlockEntities(scene, terrainComp) > 0)
        {
            for (const auto &pair : blocks)
            {
                const iVoxelBlock *block = pair.second.get();
                if (block->_entityID.isValid() && scene->getEntity(block->_entityID) != nullptr)
                {
                    break;
                }
            }
            secondsToFirstEntity = seconds;
            generatedRootsAtFirstEntity = generatedRoots;
            break;
        }
        if (seconds > 60.0)
        {
            break;
        }
    }

    IAUX_EXPECT_TRUE(secondsToFirstEntity >= 0.0);
    IAUX_EXPECT_TRUE(generatedRootsAtFirstEntity < roots);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainSwitchTests, SizeSwitchFramesStayBoundedAtDiscoveryDistanceSix)
{
    SystemTestFixture fixture;
    fixture.start("vt_switch_frame_time_test", 100000.0);
    iEntityScenePtr scene = fixture._scene;

    iEntityScenePtr overlayScene = iEntitySystemModule::getInstance().createScene("vt_switch_frame_time_overlay");
    iEntitySystemModule::getInstance().activateScene(overlayScene);
    iEntityPtr camera = overlayScene->createEntity("mica_camera_arc_camera");
    const iaVector3d observerPosition(0.0, 30.0, 50.0);
    camera->addComponent(new iTransformComponent(observerPosition));

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent());
    terrainComp->setLODCount(5);
    terrainComp->setDiscoveryDistance(iaVector3I(6, 6, 6));
    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));

    fixture.createSystem<iTransformSystem>();
    iVoxelTerrainSystem *terrainSystem = fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());
    terrainSystem->setOverrideObserver(overlayScene->getID(), camera->getID());

    double worstFrameMs = 0.0;
    auto runFrames = [&](int frames)
    {
        for (int i = 0; i < frames; ++i)
        {
            const auto start = std::chrono::steady_clock::now();
            fixture.frame();
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            worstFrameMs = std::max(worstFrameMs, ms);
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    };

    runFrames(120);

    const auto infiniteStart = std::chrono::steady_clock::now();
    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    const double infiniteSwitchMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - infiniteStart).count();
    runFrames(150);
    const NearEntityCount infinite = waitForNearBlockEntities(fixture, terrainComp, observerPosition, 30.0);

    const auto finiteStart = std::chrono::steady_clock::now();
    terrainComp->setMaxDiscoveryBoundaries(iaVector3I(4, 2, 4));
    const double finiteSwitchMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - finiteStart).count();
    runFrames(150);
    const NearEntityCount finiteAfter = waitForNearBlockEntities(fixture, terrainComp, observerPosition, 30.0);

    IAUX_EXPECT_TRUE(infinite._entities > 0);
    IAUX_EXPECT_TRUE(finiteAfter._entities > 0);
    IAUX_EXPECT_TRUE(infiniteSwitchMs < 250.0);
    IAUX_EXPECT_TRUE(finiteSwitchMs < 250.0);
    IAUX_EXPECT_TRUE(worstFrameMs < 100.0);

    terrainSystem->clearOverrideObserver();
    iEntitySystemModule::getInstance().destroyScene(overlayScene->getID());
    fixture.stop();
}

IAUX_TEST(VoxelTerrainDiscoveryTests, FiniteTerrainWithNegativeMinBoundaryDiscoversBlocksBelowZero)
{
    SystemTestFixture fixture;
    fixture.start("vt_min_boundary_test");
    iEntityScenePtr scene = fixture._scene;

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(16.0, -16.0, 16.0)));

    TestVoxelGenerator gen;
    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto terrainComp = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(),
        2,
        1,
        iaVector3I(4, 3, 4)));
    terrainComp->setObserver(observer->getID());
    terrainComp->setDiscoveryDistance(iaVector3I(10, 10, 10));

    fixture.createSystem<iTransformSystem>();
    fixture.createSystem<iVoxelTerrainSystem>();
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    runDiscoveryFrames(fixture, terrainComp, 4 * 3 * 4);
    const DiscoveryExtent before = measureDiscoveryExtent(terrainComp, iaVector3I(0, 0, 0), iaVector3I(4, 3, 4));
    IAUX_EXPECT_EQUAL(before._roots, size_t(4 * 3 * 4));
    IAUX_EXPECT_EQUAL(before._violations, size_t(0));

    terrainComp->setMinDiscoveryBoundaries(iaVector3I(0, -3, 0));
    runDiscoveryFrames(fixture, terrainComp, 4 * 6 * 4);
    const DiscoveryExtent extended = measureDiscoveryExtent(terrainComp, iaVector3I(0, -3, 0), iaVector3I(4, 3, 4));
    IAUX_EXPECT_EQUAL(extended._roots, size_t(4 * 6 * 4));
    IAUX_EXPECT_EQUAL(extended._violations, size_t(0));
    IAUX_EXPECT_EQUAL(extended._minY, -3);
    IAUX_EXPECT_EQUAL(extended._maxY, 2);

    fixture.stop();
}
