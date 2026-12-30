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
#include <thread>

using namespace igor;

namespace
{
    struct TestVoxelGenerator
    {
        std::atomic<int32> _generateCount{0};
        std::atomic<int32> _propsCount{0};
        iEntityID _lastPropsTerrainID;
        iEntitySceneID _lastPropsSceneID;

        void generateFlatPlane(iVoxelBlockInfo *voxelBlockInfo)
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

        void onPlaceProps(iVoxelBlockPropsInfo info)
        {
            _propsCount++;
            _lastPropsTerrainID = info._terrainEntityID;
            _lastPropsSceneID = info._sceneID;
        }
    };
} // namespace

IAUX_TEST(VoxelTerrainTests, ComponentDefaultsAndSettings)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_EQUAL(iVoxelTerrainComponent::getTypeName(), "igor_voxel_terrain_component");
    IAUX_EXPECT_TRUE(terrain.getState() == iEntityComponentState::Unloaded);
    IAUX_EXPECT_EQUAL(terrain.getLODCount(), 11u);
    IAUX_EXPECT_EQUAL(terrain.getLODRingRadius(), 1u);
    IAUX_EXPECT_FALSE(terrain.getObserver().isValid());
    IAUX_EXPECT_TRUE(terrain.getMaterial() == nullptr);
    IAUX_EXPECT_EQUAL(terrain.getPhysicsMaterialID(), 0u);
    IAUX_EXPECT_FALSE(terrain.getInfo().empty());

    iEntityComponentPtr instance = iVoxelTerrainComponent::createInstance();
    IAUX_EXPECT_TRUE(instance != nullptr);
    delete instance;

    iEntityID observerID;
    terrain.setObserver(observerID);
    IAUX_EXPECT_TRUE(terrain.getObserver() == observerID);

    terrain.setPhysicsMaterialID(42);
    IAUX_EXPECT_EQUAL(terrain.getPhysicsMaterialID(), 42u);

    TestVoxelGenerator gen;
    iVoxelTerrainComponent configured(
        iVoxelTerrainGenerateDelegate(&gen, &TestVoxelGenerator::generateFlatPlane),
        iVoxelTerrainPlacePropsDelegate(&gen, &TestVoxelGenerator::onPlaceProps),
        3,
        2,
        iaVector3I(4, 4, 4));

    IAUX_EXPECT_EQUAL(configured.getLODCount(), 3u);
    IAUX_EXPECT_EQUAL(configured.getLODRingRadius(), 2u);
    IAUX_EXPECT_EQUAL(configured.getMaxDiscoveryBoundaries()._x, 4);
    IAUX_EXPECT_EQUAL(configured.getMaxDiscoveryBoundaries()._y, 4);
    IAUX_EXPECT_EQUAL(configured.getMaxDiscoveryBoundaries()._z, 4);
}

IAUX_TEST(VoxelTerrainTests, SystemRegistration)
{
    const bool createdTimer = !iTimer::isInstantiated();
    if (createdTimer)
    {
        iTimer::createInstance();
    }

    const bool createdModule = !iEntitySystemModule::isInstantiated();
    if (createdModule)
    {
        iEntitySystemModule::createInstance();
    }

    IAUX_EXPECT_EQUAL(iVoxelTerrainSystem::getTypeName(), "igor_voxel_terrain_system");

    iEntitySystemPtr sys = iEntitySystemModule::getInstance().createSystem(iVoxelTerrainSystem::getTypeName());
    IAUX_EXPECT_TRUE(sys != nullptr);
    IAUX_EXPECT_TRUE(sys->getStage() == iEntitySystemStage::Update);
    delete sys;

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_reg_test", iEntitySceneID::getInvalid(), true);
    const auto systems = scene->getSystems();
    bool found = false;
    for (const auto &name : systems)
    {
        if (name == iVoxelTerrainSystem::getTypeName())
        {
            found = true;
            break;
        }
    }
    IAUX_EXPECT_TRUE(found);

    iEntitySystemModule::getInstance().destroyScene(scene->getID());

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, HeadlessBlockLifecycle)
{
    const bool createdTimer = !iTimer::isInstantiated();
    if (createdTimer)
    {
        iTimer::createInstance();
    }

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }
    iConfig::getInstance().setValue("igor.minThreads", "2");
    iConfig::getInstance().setValue("igor.maxThreads", "2");

    const bool createdScript = !iScriptEngine::isInstantiated();
    if (createdScript)
    {
        iScriptEngine::createInstance();
    }

    const bool createdTasks = !iTaskManager::isInstantiated();
    if (createdTasks)
    {
        iTaskManager::createInstance();
    }

    const bool createdModule = !iEntitySystemModule::isInstantiated();
    if (createdModule)
    {
        iEntitySystemModule::createInstance();
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_lifecycle_test", iEntitySceneID::getInvalid(), false);
    scene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), 10000.0));
    iEntitySystemModule::getInstance().activateScene(scene);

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

    iTransformSystem transformSystem;
    iVoxelTerrainSystem terrainSystem;

    // Register entities with systems via scene->addSystem
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    // Drive updates directly without needing a GL render engine
    iEntitySceneUpdateContext sysCtx{iaTime::getNow(), iEntitySystemStage::System, scene, nullptr};
    iEntitySceneUpdateContext updCtx{iaTime::getNow(), iEntitySystemStage::Update, scene, nullptr};

    // Wait for background voxel + mesh generation tasks to finish and create block entities
    bool hasBlockWithMesh = false;
    for (int i = 0; i < 200; ++i)
    {
        iEntitySystemModule::getInstance().onUpdate(true);
        // Trigger system manually with null renderEngine by updating terrainSystem on scene
        // Note: iEntityScene::onUpdate skips systems if _renderEngine == nullptr, so we also test updateTerrain directly
        transformSystem.onUpdate(sysCtx);
        terrainSystem.updateScene(updCtx);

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
        terrainSystem.updateScene(updCtx);
        if (terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)) == 0)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    IAUX_EXPECT_EQUAL(terrainComp->getVoxelDensity(iaVector3I(16, 5, 16)), 0);

    // Clean up
    iEntitySystemModule::getInstance().destroyScene(scene->getID());

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTasks)
    {
        iTaskManager::destroyInstance();
    }

    if (createdScript)
    {
        iScriptEngine::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

// ---------------------------------------------------------------------------
// contouring cubes and iso level tests
// ---------------------------------------------------------------------------

#include <igor/generation/iContouringCubes.h>
#include <igor/terrain/tasks/iTaskGenerateVoxelMesh.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <cmath>
#include <map>
#include <array>
#include <utility>

namespace
{
    /*! extracted CPU side copy of a generated mesh
    */
    struct MeshSnapshot
    {
        std::vector<iaVector3f> _positions;
        std::vector<iaVector3f> _normals;
        std::vector<uint32> _indices;

        uint32 getTriangleCount() const
        {
            return static_cast<uint32>(_indices.size() / 3);
        }
    };

    MeshSnapshot snapshotMesh(iMeshPtr mesh)
    {
        MeshSnapshot snapshot;
        if (mesh == nullptr || !mesh->hasRawData())
        {
            return snapshot;
        }

        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexDataSize = 0;
        uint32 vertexDataSize = 0;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);

        const uint32 *indices = static_cast<const uint32 *>(indexData);
        snapshot._indices.assign(indices, indices + indexDataSize / sizeof(uint32));

        const uint32 stride = mesh->getLayout().getStride();
        const uint8 *vertices = static_cast<const uint8 *>(vertexData);
        const uint32 vertexCount = stride != 0 ? vertexDataSize / stride : 0;
        for (uint32 i = 0; i < vertexCount; ++i)
        {
            const float32 *v = reinterpret_cast<const float32 *>(vertices + i * stride);
            snapshot._positions.push_back(iaVector3f(v[0], v[1], v[2]));
            if (mesh->hasNormals())
            {
                snapshot._normals.push_back(iaVector3f(v[3], v[4], v[5]));
            }
        }

        return snapshot;
    }

    /*! counts how many triangles use each undirected edge

    \returns number of edges that are not shared by exactly two triangles
    */
    uint32 countNonManifoldEdges(const MeshSnapshot &snapshot)
    {
        std::map<std::pair<uint32, uint32>, uint32> edgeUse;
        for (size_t i = 0; i + 2 < snapshot._indices.size(); i += 3)
        {
            for (int e = 0; e < 3; ++e)
            {
                uint32 a = snapshot._indices[i + e];
                uint32 b = snapshot._indices[i + (e + 1) % 3];
                if (a > b)
                {
                    std::swap(a, b);
                }
                edgeUse[std::make_pair(a, b)]++;
            }
        }

        uint32 bad = 0;
        for (const auto &pair : edgeUse)
        {
            if (pair.second != 2)
            {
                bad++;
            }
        }
        return bad;
    }

    /*! \returns number of triangles whose geometric normal points against the vertex normals
    */
    uint32 countWindingMismatches(const MeshSnapshot &snapshot)
    {
        uint32 bad = 0;
        for (size_t i = 0; i + 2 < snapshot._indices.size(); i += 3)
        {
            const uint32 a = snapshot._indices[i];
            const uint32 b = snapshot._indices[i + 1];
            const uint32 c = snapshot._indices[i + 2];

            const iaVector3f ab = snapshot._positions[b] - snapshot._positions[a];
            const iaVector3f ac = snapshot._positions[c] - snapshot._positions[a];
            const iaVector3f geometric = ab % ac;
            const iaVector3f vertexNormal = snapshot._normals[a] + snapshot._normals[b] + snapshot._normals[c];

            if (geometric.dot(vertexNormal) <= 0.0f)
            {
                bad++;
            }
        }
        return bad;
    }

    /*! creates voxel data of given cubic size filled with a density
    */
    void initFilledVoxelData(iVoxelData &voxelData, int64 size, uint8 density)
    {
        voxelData.setClearValue(density);
        voxelData.initData(size, size, size);
    }

    const int64 TEST_VOXEL_SIZE = 34;
    const iaVector3d TEST_SPHERE_CENTER(16.5, 16.0, 17.25);
    const float64 TEST_SPHERE_RADIUS = 9.0;

    /*! fills voxel data with a sphere of density 255 inside and 0 outside
    */
    void fillSphere(iVoxelData &voxelData)
    {
        initFilledVoxelData(voxelData, TEST_VOXEL_SIZE, 0);

        for (int64 x = 0; x < voxelData.getWidth(); ++x)
        {
            for (int64 z = 0; z < voxelData.getDepth(); ++z)
            {
                for (int64 y = 0; y < voxelData.getHeight(); ++y)
                {
                    const iaVector3d p(static_cast<float64>(x), static_cast<float64>(y), static_cast<float64>(z));
                    const float64 distance = std::sqrt((p - TEST_SPHERE_CENTER).length2());
                    if (distance <= TEST_SPHERE_RADIUS)
                    {
                        voxelData.setVoxelDensity(iaVector3I(x, y, z), 255);
                    }
                }
            }
        }
    }

    /*! checks a sphere mesh and prints statistics

    \returns nothing, prints vertex, triangle, radius and topology statistics
    */
    void analyzeSphereMesh(const char *name, const MeshSnapshot &snapshot)
    {
        float64 minRadius = 1e9;
        float64 maxRadius = -1e9;
        uint32 inwardNormals = 0;
        for (size_t i = 0; i < snapshot._positions.size(); ++i)
        {
            const iaVector3d p(snapshot._positions[i]._x, snapshot._positions[i]._y, snapshot._positions[i]._z);
            const iaVector3d radial = p - TEST_SPHERE_CENTER;
            const float64 radius = std::sqrt(radial.length2());
            minRadius = std::min(minRadius, radius);
            maxRadius = std::max(maxRadius, radius);

            if (i < snapshot._normals.size())
            {
                const iaVector3d n(snapshot._normals[i]._x, snapshot._normals[i]._y, snapshot._normals[i]._z);
                if (n.dot(radial) <= 0.0)
                {
                    inwardNormals++;
                }
            }
        }

        const uint32 nonManifold = countNonManifoldEdges(snapshot);
        const uint32 winding = snapshot._normals.empty() ? 0 : countWindingMismatches(snapshot);
        std::cerr << "[          ] " << name << ": vertices " << snapshot._positions.size()
                  << ", triangles " << snapshot.getTriangleCount()
                  << ", radius range [" << minRadius << ", " << maxRadius << "]"
                  << ", non-manifold edges " << nonManifold
                  << ", inward normals " << inwardNormals
                  << ", winding mismatches " << winding << std::endl;

    }
}

IAUX_TEST(VoxelTerrainIsoTests, ContouringCubesSphere)
{
    iVoxelData voxelData;
    fillSphere(voxelData);

    iContouringCubes contouringCubes;
    contouringCubes.setVoxelData(&voxelData);
    iMeshPtr mesh = contouringCubes.compile(iaVector3I(), iaVector3I(TEST_VOXEL_SIZE, TEST_VOXEL_SIZE, TEST_VOXEL_SIZE));
    if (mesh != nullptr)
    {
        mesh->setKeepRawData(true);
    }

    const MeshSnapshot snapshot = snapshotMesh(mesh);
    analyzeSphereMesh("contouring cubes sphere (info only)", snapshot);
    IAUX_EXPECT_TRUE(true);
}

namespace
{
    /*! rescales an encoded density to 0.0-1.0 like contouring cubes
    */
    float64 testRescaleDensity(uint8 density)
    {
        return density > 0 ? (static_cast<float64>(density) - 1.0) / 254.0 : 0.0;
    }

    /*! fills voxel data with one density up to y=9 and another density above
    */
    void fillTwoLayers(iVoxelData &voxelData, uint8 lower, uint8 upper)
    {
        initFilledVoxelData(voxelData, TEST_VOXEL_SIZE, upper);
        for (int64 x = 0; x < TEST_VOXEL_SIZE; ++x)
        {
            for (int64 z = 0; z < TEST_VOXEL_SIZE; ++z)
            {
                for (int64 y = 0; y <= 9; ++y)
                {
                    voxelData.setVoxelDensity(iaVector3I(x, y, z), lower);
                }
            }
        }
    }

    /*! mesh task that can be run synchronously by a test
    */
    class TestVoxelMeshTask : public iTaskGenerateVoxelMesh
    {
    public:
        TestVoxelMeshTask(std::shared_ptr<iVoxelMeshTaskData> data, uint32 priority)
            : iTaskGenerateVoxelMesh(std::move(data), priority)
        {
        }

        void execute()
        {
            run();
        }
    };

    /*! voxel generation task that can be run synchronously by a test
    */
    class TestVoxelGenerationTask : public iTaskGenerateVoxels
    {
    public:
        TestVoxelGenerationTask(std::shared_ptr<iVoxelBlockInfo> info,
                                std::shared_ptr<iVoxelData> data,
                                uint32 priority,
                                iVoxelTerrainGenerateDelegate delegate)
            : iTaskGenerateVoxels(std::move(info), std::move(data), priority, delegate)
        {
        }

        void execute()
        {
            run();
        }
    };

    /*! generator of a block that can cross the iso level although every density is greater than zero
    */
    struct TestIsoTransitionGenerator
    {
        uint8 _lower = 255;
        uint8 _upper = 50;

        void generate(iVoxelBlockInfo *info)
        {
            iVoxelData *data = info->_voxelData;
            data->setClearValue(_upper);
            const int64 size = static_cast<int64>(info->_size);
            data->initData(size, size, size);

            bool hasSolid = false;
            bool hasAir = false;
            for (int64 x = 0; x < size; ++x)
            {
                for (int64 z = 0; z < size; ++z)
                {
                    for (int64 y = 0; y < size; ++y)
                    {
                        const uint8 density = y <= 30 ? _lower : _upper;
                        data->setVoxelDensity(iaVector3I(x, y, z), density);
                        hasSolid = hasSolid || density > 0;
                        hasAir = hasAir || density == 0;
                    }
                }
            }
            info->_transition = hasSolid && hasAir;
        }
    };
}

IAUX_TEST(VoxelTerrainIsoTests, TerrainIsoLevelIsUsedByMeshTask)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_NEAR(terrain.getIsoLevel(), 0.5, 1e-12);
    terrain.setIsoLevel(0.7);
    IAUX_EXPECT_NEAR(terrain.getIsoLevel(), 0.7, 1e-12);

    auto data = std::make_shared<iVoxelMeshTaskData>();
    IAUX_EXPECT_NEAR(data->_isoLevel, 0.5, 1e-12);

    data->_voxelData = new iVoxelData();
    fillTwoLayers(*data->_voxelData, 201, 51);
    data->_isoLevel = terrain.getIsoLevel();

    TestVoxelMeshTask task(data, iTask::TASK_PRIORITY_DEFAULT);
    task.execute();

    const MeshSnapshot snapshot = snapshotMesh(data->_mesh);
    IAUX_EXPECT_GREATER_THEN(snapshot.getTriangleCount(), 0u);
    const float64 a = testRescaleDensity(201);
    const float64 b = testRescaleDensity(51);
    const float64 expected = 9.0 + (0.7 - a) / (b - a);
    for (const auto &p : snapshot._positions)
    {
        IAUX_EXPECT_NEAR(p._y, expected, 1e-4);
    }
}

IAUX_TEST(VoxelTerrainIsoTests, VoxelGenerationDetectsIsoTransition)
{
    // returns whether the generated block was marked as containing a transition
    auto generate = [](TestIsoTransitionGenerator &generator, bool rescanIsoLevel, float64 iso)
    {
        auto data = std::make_shared<iVoxelData>();
        data->initData(34, 34, 34);
        auto info = std::make_shared<iVoxelBlockInfo>();
        info->_size = 34;
        info->_voxelData = data.get();

        TestVoxelGenerationTask task(info, data, iTask::TASK_PRIORITY_DEFAULT,
                                     iVoxelTerrainGenerateDelegate(&generator, &TestIsoTransitionGenerator::generate));
        if (rescanIsoLevel)
        {
            task.setIsoLevel(iso);
        }
        task.execute();
        return info->_transition;
    };

    TestIsoTransitionGenerator generator;
    IAUX_EXPECT_TRUE(generate(generator, true, 0.5));
    IAUX_EXPECT_FALSE(generate(generator, false, 0.5));
    IAUX_EXPECT_FALSE(generate(generator, true, 0.1));

    generator._upper = 255;
    IAUX_EXPECT_FALSE(generate(generator, true, 0.5));

    generator._lower = 0;
    generator._upper = 0;
    IAUX_EXPECT_FALSE(generate(generator, true, 0.5));

    generator._lower = 255;
    generator._upper = 0;
    IAUX_EXPECT_TRUE(generate(generator, true, 0.5));
}

// ---------------------------------------------------------------------------
// clipmap ring LOD tests
// ---------------------------------------------------------------------------

#include <igor/resources/mesh/iMesh.h>

#include <map>
#include <set>

namespace
{
    /*! private access to the terrain block map for tests
    */
    template <typename Tag, typename Tag::type M>
    struct VoxelTerrainRob
    {
        friend typename Tag::type get(Tag)
        {
            return M;
        }
    };

    struct VoxelBlocksMapTag
    {
        typedef std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> iVoxelTerrainComponent::*type;
        friend type get(VoxelBlocksMapTag);
    };

    template struct VoxelTerrainRob<VoxelBlocksMapTag, &iVoxelTerrainComponent::_voxelBlocksMap>;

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
    struct RingTerrainFixture
    {
        bool _createdTimer = false;
        bool _createdConfig = false;
        bool _createdScript = false;
        bool _createdTasks = false;
        bool _createdModule = false;

        iEntityScenePtr _scene = nullptr;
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
            _createdTimer = !iTimer::isInstantiated();
            if (_createdTimer)
            {
                iTimer::createInstance();
            }
            _createdConfig = !iConfig::isInstantiated();
            if (_createdConfig)
            {
                iConfig::createInstance();
            }
            iConfig::getInstance().setValue("igor.minThreads", "2");
            iConfig::getInstance().setValue("igor.maxThreads", "2");
            _createdScript = !iScriptEngine::isInstantiated();
            if (_createdScript)
            {
                iScriptEngine::createInstance();
            }
            _createdTasks = !iTaskManager::isInstantiated();
            if (_createdTasks)
            {
                iTaskManager::createInstance();
            }
            _createdModule = !iEntitySystemModule::isInstantiated();
            if (_createdModule)
            {
                iEntitySystemModule::createInstance();
            }

            _transformSystem = new iTransformSystem();
            _terrainSystem = new iVoxelTerrainSystem();

            _scene = iEntitySystemModule::getInstance().createScene("vt_ring_test", iEntitySceneID::getInvalid(), false);
            _scene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), 100000.0));
            iEntitySystemModule::getInstance().activateScene(_scene);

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
            _terrain->setObserver(_observer->getID());

            _scene->addSystem(iTransformSystem::getTypeName());
            _scene->addSystem(iVoxelTerrainSystem::getTypeName());
        }

        void step(bool sleep)
        {
            iEntitySceneUpdateContext sysCtx{iaTime::getNow(), iEntitySystemStage::System, _scene, nullptr};
            iEntitySceneUpdateContext updCtx{iaTime::getNow(), iEntitySystemStage::Update, _scene, nullptr};
            iEntitySystemModule::getInstance().onUpdate(true);
            _transformSystem->onUpdate(sysCtx);
            _terrainSystem->updateScene(updCtx);
            if (sleep)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(3));
            }
        }

        void moveObserver(const iaVector3d &position)
        {
            _observer->getComponent<iTransformComponent>()->setPosition(position);
        }

        void stop()
        {
            iEntitySystemModule::getInstance().destroyScene(_scene->getID());
            delete _terrainSystem;
            delete _transformSystem;
            _terrainSystem = nullptr;
            _transformSystem = nullptr;
            if (_createdModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdTasks)
            {
                iTaskManager::destroyInstance();
            }
            if (_createdScript)
            {
                iScriptEngine::destroyInstance();
            }
            if (_createdConfig)
            {
                iConfig::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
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
                step(true);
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

IAUX_TEST(VoxelTerrainTests, VoxelSizeDefaultsAndSettings)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_EQUAL(terrain.getVoxelSizeExponent(), 0);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSize(), 1.0);

    // voxel size = 2^exponent, finer sizes are negative exponents
    terrain.setVoxelSizeExponent(-5);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSizeExponent(), -5);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSize(), 1.0 / 32.0);

    terrain.setVoxelSizeExponent(-1);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSizeExponent(), -1);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSize(), 0.5);

    terrain.setVoxelSizeExponent(1);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSizeExponent(), 1);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSize(), 2.0);

    terrain.setVoxelSizeExponent(0);
    IAUX_EXPECT_EQUAL(terrain.getVoxelSize(), 1.0);
}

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
            fixture.step(i % 3 == 0);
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
    const bool createdTimer = !iTimer::isInstantiated();
    if (createdTimer)
    {
        iTimer::createInstance();
    }
    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }
    iConfig::getInstance().setValue("igor.minThreads", "2");
    iConfig::getInstance().setValue("igor.maxThreads", "2");
    const bool createdScript = !iScriptEngine::isInstantiated();
    if (createdScript)
    {
        iScriptEngine::createInstance();
    }
    const bool createdTasks = !iTaskManager::isInstantiated();
    if (createdTasks)
    {
        iTaskManager::createInstance();
    }
    const bool createdModule = !iEntitySystemModule::isInstantiated();
    if (createdModule)
    {
        iEntitySystemModule::createInstance();
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_voxel_size_edit_test", iEntitySceneID::getInvalid(), false);
    scene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), 10000.0));
    iEntitySystemModule::getInstance().activateScene(scene);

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

    iTransformSystem transformSystem;
    iVoxelTerrainSystem terrainSystem;
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iVoxelTerrainSystem::getTypeName());

    iEntitySceneUpdateContext sysCtx{iaTime::getNow(), iEntitySystemStage::System, scene, nullptr};
    iEntitySceneUpdateContext updCtx{iaTime::getNow(), iEntitySystemStage::Update, scene, nullptr};

    // the flat plane is solid below voxel y=10
    for (int i = 0; i < 200; ++i)
    {
        iEntitySystemModule::getInstance().onUpdate(true);
        transformSystem.onUpdate(sysCtx);
        terrainSystem.updateScene(updCtx);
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

    iEntitySystemModule::getInstance().destroyScene(scene->getID());
    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }
    if (createdTasks)
    {
        iTaskManager::destroyInstance();
    }
    if (createdScript)
    {
        iScriptEngine::destroyInstance();
    }
    if (createdConfig)
    {
        iConfig::destroyInstance();
    }
    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}
