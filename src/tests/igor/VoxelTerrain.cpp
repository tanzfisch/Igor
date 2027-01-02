// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/traversal/iEntityBoundsTraverser.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/system/iTimer.h>

#include "../common/TestVoxelGenerator.h"

using namespace igor;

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
    IAUX_EXPECT_TRUE(sys->getStage() == iEntitySystemStage::System);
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

#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <json.hpp>
#include <functional>
#include <memory>
#include <igor/resources/project/iProject.h>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <string>

IAUX_TEST(VoxelTerrainTests, SetLODCountAndMaxDiscoveryBoundaries)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_EQUAL(terrain.getLODCount(), iVoxelTerrainComponent::MAX_LOD_COUNT);
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._x, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._y, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._z, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);

    terrain.setLODCount(5);
    IAUX_EXPECT_EQUAL(terrain.getLODCount(), 5u);

    terrain.setLODCount(iVoxelTerrainComponent::MIN_LOD_COUNT);
    IAUX_EXPECT_EQUAL(terrain.getLODCount(), iVoxelTerrainComponent::MIN_LOD_COUNT);

    terrain.setMaxDiscoveryBoundaries(iaVector3I(6, 3, 8));
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._x, 6);
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._y, 3);
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._z, 8);

    terrain.setMaxDiscoveryBoundaries(iaVector3I(
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
        iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._x, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
}

IAUX_TEST(VoxelTerrainTests, DefaultPerlinGenerator)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_TRUE(terrain.getGenerateVoxelsDelegate().isValid());

    auto runBlock = [&terrain](const iaVector3I &posInLOD, uint32 lod, iVoxelData &data) -> bool
    {
        iVoxelBlockInfo info;
        info._positionInLOD = posInLOD;
        info._lod = lod;
        info._lodOffset = iContouringCubes::calcLODOffset(lod);
        info._size = iVoxelBlock::VOXEL_BLOCK_SIZE + iVoxelBlock::VOXEL_BLOCK_OVERLAP;
        info._voxelData = &data;
        terrain.getGenerateVoxelsDelegate()(&info);
        return info._transition;
    };

    // high block well above the hills should be pure air with no transition
    iVoxelData airData;
    const bool airTransition = runBlock(iaVector3I(0, 4, 0), 0, airData);
    IAUX_EXPECT_FALSE(airTransition);
    IAUX_EXPECT_EQUAL(airData.getVoxelDensity(iaVector3I(16, 16, 16)), 0u);

    // ground-level blocks (y = 0 or y = 1) should contain solid voxels and a surface transition
    iVoxelData groundData0;
    iVoxelData groundData1;
    const bool trans0 = runBlock(iaVector3I(0, 0, 0), 0, groundData0);
    const bool trans1 = runBlock(iaVector3I(0, 1, 0), 0, groundData1);
    IAUX_EXPECT_TRUE(groundData0.getVoxelDensity(iaVector3I(0, 0, 0)) > 0u);
    IAUX_EXPECT_TRUE(trans0 || trans1);

    // deterministic: second call yields identical density
    iVoxelData groundData0Repeat;
    runBlock(iaVector3I(0, 0, 0), 0, groundData0Repeat);
    IAUX_EXPECT_EQUAL(
        groundData0.getVoxelDensity(iaVector3I(10, 12, 14)),
        groundData0Repeat.getVoxelDensity(iaVector3I(10, 12, 14)));

    // coarser LOD also generates cleanly
    iVoxelData coarseData;
    const bool coarseTrans = runBlock(iaVector3I(0, 0, 0), 2, coarseData);
    IAUX_EXPECT_TRUE(coarseTrans);
}

IAUX_TEST(VoxelTerrainTests, PrefabSerializationRoundTrip)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr observer = srcScene->createEntity("observer");
    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->setLODCount(5);
    srcTerrain->setLODRingRadius(3);
    srcTerrain->setMaxDiscoveryBoundaries(iaVector3I(8, 3, 12));
    srcTerrain->setIsoLevel(0.35);
    srcTerrain->setVoxelSizeExponent(-2);
    srcTerrain->setPhysicsMaterialID(99);
    srcTerrain->setObserver(observer->getID());

    const iEntityID observerID = observer->getID();
    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_roundtrip.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));

    // destroy source scene before reading back so entity IDs don't collide in the same scene
    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity->getComponent<iVoxelTerrainComponent>();
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODCount(), 5u);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODRingRadius(), 3u);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._x, 8);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._y, 3);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._z, 12);
    IAUX_EXPECT_NEAR(dstTerrain->getIsoLevel(), 0.35, 1e-6);
    IAUX_EXPECT_EQUAL(dstTerrain->getVoxelSizeExponent(), -2);
    IAUX_EXPECT_EQUAL(dstTerrain->getPhysicsMaterialID(), 99u);
    IAUX_EXPECT_TRUE(dstTerrain->getObserver() == observerID);
    IAUX_EXPECT_TRUE(dstTerrain->getGenerateVoxelsDelegate().isValid());

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, GetSystemTemplate)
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

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_get_system_test", iEntitySceneID::getInvalid(), true);
    iVoxelTerrainSystem *system = scene->getSystem<iVoxelTerrainSystem>();
    IAUX_EXPECT_TRUE(system != nullptr);
    if (system != nullptr)
    {
        IAUX_EXPECT_TRUE(system == dynamic_cast<iVoxelTerrainSystem *>(scene->getSystem(iVoxelTerrainSystem::getTypeName())));
    }

    scene->removeSystem(iVoxelTerrainSystem::getTypeName());
    IAUX_EXPECT_TRUE(scene->getSystem<iVoxelTerrainSystem>() == nullptr);

    iEntityScenePtr emptyScene = iEntitySystemModule::getInstance().createScene("vt_get_system_empty_test", iEntitySceneID::getInvalid(), false);
    IAUX_EXPECT_TRUE(emptyScene->getSystem<iVoxelTerrainSystem>() == nullptr);

    iEntitySystemModule::getInstance().destroyScene(scene->getID());
    iEntitySystemModule::getInstance().destroyScene(emptyScene->getID());

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

namespace
{
    struct TerrainEditTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getTerrainEditTimer(TerrainEditTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TerrainEditTimerAccess
    {
        friend typename Tag::type getTerrainEditTimer(Tag)
        {
            return Member;
        }
    };

    template struct TerrainEditTimerAccess<TerrainEditTimerTag, &igor::iTimer::_gameTime>;

    struct TerrainEditRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getTerrainEditRenderEngine(TerrainEditRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TerrainEditRenderEngineAccess
    {
        friend typename Tag::type getTerrainEditRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct TerrainEditRenderEngineAccess<TerrainEditRenderEngineTag, &igor::iEntityScene::_renderEngine>;
}

IAUX_TEST(VoxelTerrainTests, EditModeUpdateDiscoversBlocks)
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

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_edit_mode_test", iEntitySceneID::getInvalid(), false);
    scene->addSystem(iVoxelTerrainSystem::getTypeName());
    scene->addSystem(iTransformSystem::getTypeName());
    scene->*getTerrainEditRenderEngine(TerrainEditRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);

    iEntityPtr observer = scene->createEntity("observer");
    observer->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    // no generation delegate is needed to check that the terrain discovers blocks
    auto terrain = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(),
        iVoxelTerrainPlacePropsDelegate(),
        2,
        1,
        iaVector3I(2, 2, 2)));
    terrain->setObserver(observer->getID());

    IAUX_EXPECT_EQUAL(terrain->getInfo().back(), iaString("LODs: 2 Blocks: 0"));

    auto gameTime = getTerrainEditTimer(TerrainEditTimerTag());
    iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 60.0) + iaTime::fromSeconds(1.0 / 120.0);
    iEntitySystemModule::getInstance().onUpdate(false);

    IAUX_EXPECT_EQUAL(terrain->getInfo().back(), iaString("LODs: 2 Blocks: 8"));

    scene->*getTerrainEditRenderEngine(TerrainEditRenderEngineTag()) = nullptr;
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

IAUX_TEST(VoxelTerrainIsoTests, FlatSurfaceFacesUp)
{
    iVoxelData voxelData;
    initFilledVoxelData(voxelData, TEST_VOXEL_SIZE, 0);
    for (int64 x = 0; x < TEST_VOXEL_SIZE; ++x)
    {
        for (int64 z = 0; z < TEST_VOXEL_SIZE; ++z)
        {
            for (int64 y = 0; y <= 9; ++y)
            {
                voxelData.setVoxelDensity(iaVector3I(x, y, z), 255);
            }
        }
    }

    iContouringCubes contouringCubes;
    contouringCubes.setVoxelData(&voxelData);
    iMeshPtr mesh = contouringCubes.compile(iaVector3I(), iaVector3I(TEST_VOXEL_SIZE, TEST_VOXEL_SIZE, TEST_VOXEL_SIZE));
    if (mesh != nullptr)
    {
        mesh->setKeepRawData(true);
    }

    const MeshSnapshot snapshot = snapshotMesh(mesh);
    IAUX_EXPECT_TRUE(snapshot.getTriangleCount() > 0);
    IAUX_EXPECT_FALSE(snapshot._normals.empty());

    uint32 downwardNormals = 0;
    for (const iaVector3f &normal : snapshot._normals)
    {
        if (normal._y <= 0.0f)
        {
            downwardNormals++;
        }
    }
    IAUX_EXPECT_EQUAL(downwardNormals, 0u);

    uint32 downwardFaces = 0;
    for (size_t i = 0; i + 2 < snapshot._indices.size(); i += 3)
    {
        const iaVector3f &a = snapshot._positions[snapshot._indices[i]];
        const iaVector3f &b = snapshot._positions[snapshot._indices[i + 1]];
        const iaVector3f &c = snapshot._positions[snapshot._indices[i + 2]];
        const iaVector3f geometric = (b - a) % (c - a);
        if (geometric._y <= 0.0f)
        {
            downwardFaces++;
        }
    }
    IAUX_EXPECT_EQUAL(downwardFaces, 0u);
}

IAUX_TEST(VoxelTerrainTests, GeneratedMaterialIsNotSerialized)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    const char *tempPath = "/tmp/igor_test_voxel_terrain_missing_material.prefab";
    {
        std::ofstream stream(tempPath);
        stream << R"({
    "entityScene": {
        "entities": [
            {
                "active": true,
                "components": [
                    {
                        "componentType": "voxelTerrain",
                        "material": "1337-afc0-0c09-618e"
                    }
                ],
                "id": "97f2-2687-4584-3c81",
                "name": "terrain"
            }
        ],
        "id": "ad9c-306e-735d-21bf",
        "name": ""
    }
})";
        stream.close();
    }

iPrefabPtr prefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, prefab));
    std::remove(tempPath);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
    iEntitySystemModule::getInstance().activateScene(scene);
    iEntityPtr terrainEntity = scene->getEntity(iEntityID(iaUUID("97f2-2687-4584-3c81")));
    IAUX_EXPECT_TRUE(terrainEntity != nullptr);

    auto terrain = terrainEntity != nullptr ? terrainEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(terrain != nullptr);
    IAUX_EXPECT_TRUE(terrain != nullptr && terrain->getMaterial() != nullptr);

    const char *roundtripPath = "/tmp/igor_test_voxel_terrain_generated_material.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(roundtripPath, prefab));
    std::ifstream input(roundtripPath);
    std::string written((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    input.close();
    std::remove(roundtripPath);
    IAUX_EXPECT_FALSE(written.empty());
    IAUX_EXPECT_TRUE(written.find("material") == std::string::npos);

    iEntitySystemModule::getInstance().destroyScene(scene->getID());
    prefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}


IAUX_TEST(VoxelTerrainTests, ProjectSceneWithoutOctreeGetsOne)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const bool createdProject = !iProject::isInstantiated();
    if (createdProject)
    {
        iProject::createInstance();
    }

    const char *folder = "/tmp/igor_test_voxel_project";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    {
        std::ofstream stream("/tmp/igor_test_voxel_project/project_config.project");
        stream << R"({
    "projectName": "Voxel Project",
    "projectScene": {
        "systems": [
            "igor_transform_system",
            "igor_mesh_render_system",
            "igor_voxel_terrain_system"
        ]
    }
})";
        stream.close();
    }

    iProject::getInstance().load(folder, iProject::iMode::Edit);
    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(scene != nullptr);
    if (scene != nullptr)
    {
        IAUX_EXPECT_TRUE(scene->hasOctree());
    }
    iProject::getInstance().unload();
    std::filesystem::remove_all(folder);

    if (createdProject)
    {
        iProject::destroyInstance();
    }

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, WorldBoundsFiniteAndInfinite)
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

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_bounds_test");

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(10.0, 20.0, 30.0)));
    auto terrain = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(),
        iVoxelTerrainPlacePropsDelegate(),
        5,
        1,
        iaVector3I(4, 2, 4)));
    terrain->setVoxelSizeExponent(0);

    // lod count 5 => lowest LOD 4, lowest-LOD block is 32 * 16 = 512 voxels
    iaSphered sphere;
    IAUX_EXPECT_TRUE(terrain->getWorldBounds(sphere));
    const iaVector3d expectedSize(4.0 * 512.0, 2.0 * 512.0, 4.0 * 512.0);
    const iaVector3d expectedCenter = iaVector3d(10.0, 20.0, 30.0) + expectedSize * 0.5;
    IAUX_EXPECT_NEAR(sphere._center._x, expectedCenter._x, 1e-6);
    IAUX_EXPECT_NEAR(sphere._center._y, expectedCenter._y, 1e-6);
    IAUX_EXPECT_NEAR(sphere._center._z, expectedCenter._z, 1e-6);
    IAUX_EXPECT_NEAR(sphere._radius, expectedSize.length() * 0.5, 1e-6);

    terrain->setVoxelSizeExponent(-1);
    IAUX_EXPECT_TRUE(terrain->getWorldBounds(sphere));
    const iaVector3d halfSize = expectedSize * 0.5;
    const iaVector3d halfCenter = iaVector3d(10.0, 20.0, 30.0) + halfSize * 0.5;
    IAUX_EXPECT_NEAR(sphere._center._x, halfCenter._x, 1e-6);
    IAUX_EXPECT_NEAR(sphere._radius, halfSize.length() * 0.5, 1e-6);

    terrain->setMaxDiscoveryBoundaries(iaVector3I(iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
                                                 iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
                                                 iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    IAUX_EXPECT_FALSE(terrain->getWorldBounds(sphere));

    iEntityBoundsTraverser traverser;
    traverser.traverse(terrainEntity);
    IAUX_EXPECT_NEAR(traverser.getSphere()._radius, 1.0, 1e-9);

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

IAUX_TEST(VoxelTerrainTests, TexturingModeAndLayerTextures)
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

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_texturing_test", iEntitySceneID::getInvalid(), false);
    iEntityPtr entity = scene->createEntity("terrain");
    auto *terrain = entity->addComponent(new iVoxelTerrainComponent());

    IAUX_EXPECT_TRUE(terrain->getTexturingMode() == iVoxelTerrainTexturingMode::Triplanar);
    for (uint32 i = 0; i < iVoxelTerrainComponent::LAYER_TEXTURE_COUNT; ++i)
    {
        IAUX_EXPECT_FALSE(terrain->getLayerTexture(i).isValid());
    }

    const iResourceID tex0("1e37-e69b-0966-2bc5");
    const iResourceID tex1("01df-458f-7547-8c07");
    const iResourceID tex2("b6ab-30d9-af19-2b74");

    terrain->setTexturingMode(iVoxelTerrainTexturingMode::Triplanar);
    terrain->setLayerTexture(0, tex0);
    terrain->setLayerTexture(1, tex1);
    terrain->setLayerTexture(2, tex2);

    IAUX_EXPECT_TRUE(terrain->getLayerTexture(0) == tex0);
    IAUX_EXPECT_TRUE(terrain->getLayerTexture(1) == tex1);
    IAUX_EXPECT_TRUE(terrain->getLayerTexture(2) == tex2);

    terrain->setLayerTexture(1, iResourceID::getInvalid());
    IAUX_EXPECT_FALSE(terrain->getLayerTexture(1).isValid());

    iEntityPtr copyEntity = scene->createEntity(entity);
    auto *copy = copyEntity != nullptr ? copyEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(copy != nullptr);
    if (copy != nullptr)
    {
        IAUX_EXPECT_TRUE(copy->getTexturingMode() == iVoxelTerrainTexturingMode::Triplanar);
        IAUX_EXPECT_TRUE(copy->getLayerTexture(0) == tex0);
        IAUX_EXPECT_FALSE(copy->getLayerTexture(1).isValid());
        IAUX_EXPECT_TRUE(copy->getLayerTexture(2) == tex2);
    }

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

IAUX_TEST(VoxelTerrainTests, PrefabSerializationGeneratorAndTexturing)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const iResourceID tex0("1e37-e69b-0966-2bc5");
    const iResourceID tex2("b6ab-30d9-af19-2b74");

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->setTexturingMode(iVoxelTerrainTexturingMode::Triplanar);
    srcTerrain->setLayerTexture(0, tex0);
    srcTerrain->setLayerTexture(2, tex2);
    srcTerrain->getTerrainGenerator()->setSeed(4242);
    srcTerrain->getTerrainGenerator()->setOctaves(6);
    srcTerrain->getTerrainGenerator()->setFrequency(0.015);
    srcTerrain->getTerrainGenerator()->setPersistence(0.65);
    srcTerrain->getTerrainGenerator()->setHeightRange(12.0, 96.0);

    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_gen_tex.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity != nullptr ? loadedEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    if (dstTerrain != nullptr)
    {
        IAUX_EXPECT_TRUE(dstTerrain->getTexturingMode() == iVoxelTerrainTexturingMode::Triplanar);
        IAUX_EXPECT_TRUE(dstTerrain->getLayerTexture(0) == tex0);
        IAUX_EXPECT_FALSE(dstTerrain->getLayerTexture(1).isValid());
        IAUX_EXPECT_TRUE(dstTerrain->getLayerTexture(2) == tex2);

        const iVoxelTerrainGeneratorPtr gen = dstTerrain->getTerrainGenerator();
        IAUX_EXPECT_EQUAL(gen->getSeed(), 4242u);
        IAUX_EXPECT_EQUAL(gen->getOctaves(), static_cast<int64>(6));
        IAUX_EXPECT_NEAR(gen->getFrequency(), 0.015, 1e-9);
        IAUX_EXPECT_NEAR(gen->getPersistence(), 0.65, 1e-9);
        IAUX_EXPECT_NEAR(gen->getMinHeight(), 12.0, 1e-9);
        IAUX_EXPECT_NEAR(gen->getMaxHeight(), 96.0, 1e-9);

        iVoxelData data;
        iVoxelBlockInfo info;
        info._positionInLOD = iaVector3I(0, 0, 0);
        info._lod = 0;
        info._lodOffset = iContouringCubes::calcLODOffset(0);
        info._size = iVoxelBlock::VOXEL_BLOCK_SIZE + iVoxelBlock::VOXEL_BLOCK_OVERLAP;
        info._voxelData = &data;
        dstTerrain->getGenerateVoxelsDelegate()(&info);

        iVoxelData expectedData;
        iVoxelBlockInfo expectedInfo = info;
        expectedInfo._voxelData = &expectedData;
        dstTerrain->getTerrainGenerator()->generate(&expectedInfo);
        IAUX_EXPECT_EQUAL(
            data.getVoxelDensity(iaVector3I(8, 16, 8)),
            expectedData.getVoxelDensity(iaVector3I(8, 16, 8)));
    }

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    const char *legacyPath = "/tmp/igor_test_voxel_terrain_legacy.prefab";
    {
        std::ofstream stream(legacyPath);
        stream << R"({
    "entityScene": {
        "entities": [
            {
                "active": true,
                "components": [
                    {
                        "componentType": "voxelTerrain",
                        "lodCount": 4
                    }
                ],
                "id": "97f2-2687-4584-3c82",
                "name": "legacy_terrain"
            }
        ],
        "id": "ad9c-306e-735d-21c0",
        "name": ""
    }
})";
        stream.close();
    }

    iPrefabPtr legacyPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(legacyPath, legacyPrefab));
    std::remove(legacyPath);

    iEntityScenePtr legacyScene = iEntitySystemModule::getInstance().getScene(legacyPrefab->getSceneID());
    iEntityPtr legacyEntity = legacyScene->getEntity(iEntityID(iaUUID("97f2-2687-4584-3c82")));
    IAUX_EXPECT_TRUE(legacyEntity != nullptr);
    auto legacyTerrain = legacyEntity != nullptr ? legacyEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(legacyTerrain != nullptr);
    if (legacyTerrain != nullptr)
    {
        IAUX_EXPECT_EQUAL(legacyTerrain->getLODCount(), 4u);
        IAUX_EXPECT_TRUE(legacyTerrain->getTexturingMode() == iVoxelTerrainTexturingMode::Triplanar);
        IAUX_EXPECT_FALSE(legacyTerrain->getLayerTexture(0).isValid());
        IAUX_EXPECT_FALSE(legacyTerrain->getLayerTexture(1).isValid());
        IAUX_EXPECT_FALSE(legacyTerrain->getLayerTexture(2).isValid());
        IAUX_EXPECT_EQUAL(legacyTerrain->getTerrainGenerator()->getSeed(), 1337u);
        IAUX_EXPECT_EQUAL(legacyTerrain->getTerrainGenerator()->getOctaves(), static_cast<int64>(4));
        IAUX_EXPECT_NEAR(legacyTerrain->getTerrainGenerator()->getFrequency(), 0.008, 1e-9);
        IAUX_EXPECT_NEAR(legacyTerrain->getTerrainGenerator()->getPersistence(), 0.5, 1e-9);
        IAUX_EXPECT_NEAR(legacyTerrain->getTerrainGenerator()->getMinHeight(), 8.0, 1e-9);
        IAUX_EXPECT_NEAR(legacyTerrain->getTerrainGenerator()->getMaxHeight(), 48.0, 1e-9);
    }

    iEntitySystemModule::getInstance().destroyScene(legacyScene->getID());
    legacyPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, PrefabSerializationExtendedGeneratorRoundTrip)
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
    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }
    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr terrainEntity = srcScene->createEntity("karst_terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->getTerrainGenerator()->applyPreset(iVoxelTerrainPreset::KarstIslands);
    srcTerrain->getTerrainGenerator()->setSeed(9876);

    auto custom = srcTerrain->getTerrainGenerator()->getSettings();
    custom._warpScale = 0.8;
    custom._warpOctaves = 3;
    custom._warpPersistence = 0.6;
    custom._warpType = iVoxelTerrainWarpType::Ridged;
    custom._warp2Amplitude = 12.0;
    custom._warp2Scale = 1.7;
    custom._verticalWarp = 9.0;
    custom._verticalWarpScale = 0.02;
    custom._caveStyle = iVoxelTerrainCaveStyle::Both;
    custom._caveOctaves = 4;
    custom._caveThreshold = 0.2;
    custom._caveWidth = 0.3;
    custom._caveVerticalStretch = 1.4;
    custom._caveMinDepth = 3.0;
    custom._caveMaxDepth = 55.0;
    custom._caveDepthFade = 5.0;
    custom._caveMinHeightOffset = -30.0;
    custom._caveMaxHeightOffset = 80.0;
    custom._caveEntranceStrength = 0.25;
    custom._caveSeedOffset = 77;
    srcTerrain->getTerrainGenerator()->setSettings(custom);

    const iVoxelTerrainGeneratorSettings expected = srcTerrain->getTerrainGenerator()->getSettings();
    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_extended_gen.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity != nullptr ? loadedEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    if (dstTerrain != nullptr)
    {
        const iVoxelTerrainGeneratorSettings &loaded = dstTerrain->getTerrainGenerator()->getSettings();
        IAUX_EXPECT_EQUAL(loaded._seed, expected._seed);
        IAUX_EXPECT_TRUE(loaded._noiseMode == expected._noiseMode);
        IAUX_EXPECT_NEAR(loaded._seaLevel, expected._seaLevel, 1e-9);
        IAUX_EXPECT_NEAR(loaded._domainWarp, expected._domainWarp, 1e-9);
        IAUX_EXPECT_NEAR(loaded._ridgeWeight, expected._ridgeWeight, 1e-9);
        IAUX_EXPECT_NEAR(loaded._maskStrength, expected._maskStrength, 1e-9);
        IAUX_EXPECT_NEAR(loaded._basinDepth, expected._basinDepth, 1e-9);
        IAUX_EXPECT_TRUE(loaded._cellProfile == expected._cellProfile);
        IAUX_EXPECT_NEAR(loaded._cellSize, expected._cellSize, 1e-9);
        IAUX_EXPECT_NEAR(loaded._cellHeight, expected._cellHeight, 1e-9);
        IAUX_EXPECT_NEAR(loaded._overhangStrength, expected._overhangStrength, 1e-9);
        IAUX_EXPECT_NEAR(loaded._notchDepth, expected._notchDepth, 1e-9);
        IAUX_EXPECT_NEAR(loaded._notchHeight, expected._notchHeight, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveStrength, expected._caveStrength, 1e-9);
        IAUX_EXPECT_EQUAL(loaded._sculptOnlyCells, expected._sculptOnlyCells);

        IAUX_EXPECT_NEAR(loaded._warpScale, expected._warpScale, 1e-9);
        IAUX_EXPECT_EQUAL(loaded._warpOctaves, expected._warpOctaves);
        IAUX_EXPECT_NEAR(loaded._warpPersistence, expected._warpPersistence, 1e-9);
        IAUX_EXPECT_TRUE(loaded._warpType == expected._warpType);
        IAUX_EXPECT_NEAR(loaded._warp2Amplitude, expected._warp2Amplitude, 1e-9);
        IAUX_EXPECT_NEAR(loaded._warp2Scale, expected._warp2Scale, 1e-9);
        IAUX_EXPECT_NEAR(loaded._verticalWarp, expected._verticalWarp, 1e-9);
        IAUX_EXPECT_NEAR(loaded._verticalWarpScale, expected._verticalWarpScale, 1e-9);
        IAUX_EXPECT_TRUE(loaded._caveStyle == expected._caveStyle);
        IAUX_EXPECT_EQUAL(loaded._caveOctaves, expected._caveOctaves);
        IAUX_EXPECT_NEAR(loaded._caveThreshold, expected._caveThreshold, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveWidth, expected._caveWidth, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveVerticalStretch, expected._caveVerticalStretch, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveMinDepth, expected._caveMinDepth, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveMaxDepth, expected._caveMaxDepth, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveDepthFade, expected._caveDepthFade, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveMinHeightOffset, expected._caveMinHeightOffset, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveMaxHeightOffset, expected._caveMaxHeightOffset, 1e-9);
        IAUX_EXPECT_NEAR(loaded._caveEntranceStrength, expected._caveEntranceStrength, 1e-9);
        IAUX_EXPECT_EQUAL(loaded._caveSeedOffset, expected._caveSeedOffset);
    }

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }
    if (createdConfig)
    {
        iConfig::destroyInstance();
    }
    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }
    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, PrefabSerializationKeepsSettingsTweakedAfterPreset)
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
    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }
    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr terrainEntity = srcScene->createEntity("tweaked_terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->getTerrainGenerator()->applyPreset(iVoxelTerrainPreset::CavernousCliffs);

    auto tweaked = srcTerrain->getTerrainGenerator()->getSettings();
    tweaked._reliefAmplitude += 17.0;
    tweaked._domainWarp += 9.0;
    tweaked._caveStrength = 0.42;
    tweaked._seed = 4242;
    srcTerrain->getTerrainGenerator()->setSettings(tweaked);

    const iVoxelTerrainGeneratorSettings expected = srcTerrain->getTerrainGenerator()->getSettings();
    IAUX_EXPECT_FALSE(iVoxelTerrainGenerator::settingsEqual(expected, iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::CavernousCliffs)));

    iVoxelTerrainPreset matched = iVoxelTerrainPreset::RollingHills;
    IAUX_EXPECT_FALSE(iVoxelTerrainGenerator::findMatchingPreset(expected, matched));

    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_tweaked_preset.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));

    {
        std::ifstream file(tempPath);
        const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        IAUX_EXPECT_TRUE(content.find("\"generator\"") != std::string::npos);
        IAUX_EXPECT_TRUE(content.find("preset") == std::string::npos);
        IAUX_EXPECT_TRUE(content.find("Preset") == std::string::npos);
    }

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity != nullptr ? loadedEntity->getComponent<iVoxelTerrainComponent>() : nullptr;
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    if (dstTerrain != nullptr)
    {
        IAUX_EXPECT_TRUE(iVoxelTerrainGenerator::settingsEqual(dstTerrain->getTerrainGenerator()->getSettings(), expected));
    }

    for (const iVoxelTerrainPreset preset : iVoxelTerrainGenerator::getPresets())
    {
        iVoxelTerrainPreset found = iVoxelTerrainPreset::RollingHills;
        IAUX_EXPECT_TRUE(iVoxelTerrainGenerator::findMatchingPreset(iVoxelTerrainGenerator::getPresetSettings(preset), found));
        IAUX_EXPECT_TRUE(found == preset);
    }
}

IAUX_TEST(VoxelTerrainTests, DiscoveryDistanceDefaultsAndValidation)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._x, 4);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._y, 4);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._z, 4);

    terrain.setLODRingRadius(3);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._x, 6);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._y, 6);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._z, 6);

    terrain.setDiscoveryDistance(iaVector3I(6, 1, 2));
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._x, 6);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._y, 1);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._z, 2);

    terrain.setLODRingRadius(2);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._x, 6);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._y, 1);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._z, 2);

    terrain.setDiscoveryDistance(iaVector3I(0, -4, 1000000));
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._x, 1);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._y, 1);
    IAUX_EXPECT_EQUAL(terrain.getDiscoveryDistance()._z, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
}

IAUX_TEST(VoxelTerrainTests, PrefabSerializationDiscoveryDistanceRoundTrip)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr observer = srcScene->createEntity("observer");
    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->setLODCount(5);
    srcTerrain->setLODRingRadius(3);
    srcTerrain->setMaxDiscoveryBoundaries(iaVector3I(8, 3, 12));
    srcTerrain->setDiscoveryDistance(iaVector3I(5, 1, 3));
    iEntityPtr copiedEntity = srcScene->createEntity(terrainEntity, false);
    IAUX_EXPECT_TRUE(copiedEntity != nullptr);
    if (copiedEntity != nullptr)
    {
        auto copiedTerrain = copiedEntity->getComponent<iVoxelTerrainComponent>();
        IAUX_EXPECT_TRUE(copiedTerrain != nullptr);
        if (copiedTerrain != nullptr)
        {
            IAUX_EXPECT_EQUAL(copiedTerrain->getDiscoveryDistance()._x, 5);
            IAUX_EXPECT_EQUAL(copiedTerrain->getDiscoveryDistance()._y, 1);
            IAUX_EXPECT_EQUAL(copiedTerrain->getDiscoveryDistance()._z, 3);
        }
    }
    srcTerrain->setIsoLevel(0.35);
    srcTerrain->setVoxelSizeExponent(-2);
    srcTerrain->setPhysicsMaterialID(99);
    srcTerrain->setObserver(observer->getID());

    const iEntityID observerID = observer->getID();
    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_discovery_roundtrip.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));
    {
        std::ifstream input(tempPath);
        const nlohmann::json data = nlohmann::json::parse(input);
        IAUX_EXPECT_TRUE(data.dump().find("\"discoveryDistance\":[5,1,3]") != std::string::npos);
    }

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity->getComponent<iVoxelTerrainComponent>();
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODCount(), 5u);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODRingRadius(), 3u);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._x, 8);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._y, 3);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._z, 12);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._x, 5);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._y, 1);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._z, 3);
    IAUX_EXPECT_NEAR(dstTerrain->getIsoLevel(), 0.35, 1e-6);
    IAUX_EXPECT_EQUAL(dstTerrain->getVoxelSizeExponent(), -2);
    IAUX_EXPECT_EQUAL(dstTerrain->getPhysicsMaterialID(), 99u);
    IAUX_EXPECT_TRUE(dstTerrain->getObserver() == observerID);
    IAUX_EXPECT_TRUE(dstTerrain->getGenerateVoxelsDelegate().isValid());

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, PrefabSerializationMissingDiscoveryDistanceUsesDefault)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr observer = srcScene->createEntity("observer");
    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->setLODCount(5);
    srcTerrain->setLODRingRadius(1);
    srcTerrain->setMaxDiscoveryBoundaries(iaVector3I(8, 3, 12));
    srcTerrain->setDiscoveryDistance(iaVector3I(5, 1, 3));
    srcTerrain->setIsoLevel(0.35);
    srcTerrain->setVoxelSizeExponent(-2);
    srcTerrain->setPhysicsMaterialID(99);
    srcTerrain->setObserver(observer->getID());

    const iEntityID observerID = observer->getID();
    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_discovery_legacy.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));
    {
        std::ifstream input(tempPath);
        nlohmann::json data = nlohmann::json::parse(input);
        input.close();
        int32 removed = 0;
        std::function<void(nlohmann::json &)> removeDiscovery = [&](nlohmann::json &node)
        {
            if (node.is_object())
            {
                removed += static_cast<int32>(node.erase("discoveryDistance"));
            }
            if (node.is_object() || node.is_array())
            {
                for (auto &child : node)
                {
                    removeDiscovery(child);
                }
            }
        };
        removeDiscovery(data);
        IAUX_EXPECT_EQUAL(removed, 1);
        std::ofstream output(tempPath);
        output << data.dump();
    }

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);

    auto dstTerrain = loadedEntity->getComponent<iVoxelTerrainComponent>();
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODCount(), 5u);
    IAUX_EXPECT_EQUAL(dstTerrain->getLODRingRadius(), 1u);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._x, 8);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._y, 3);
    IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._z, 12);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._x, 4);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._y, 4);
    IAUX_EXPECT_EQUAL(dstTerrain->getDiscoveryDistance()._z, 4);
    IAUX_EXPECT_NEAR(dstTerrain->getIsoLevel(), 0.35, 1e-6);
    IAUX_EXPECT_EQUAL(dstTerrain->getVoxelSizeExponent(), -2);
    IAUX_EXPECT_EQUAL(dstTerrain->getPhysicsMaterialID(), 99u);
    IAUX_EXPECT_TRUE(dstTerrain->getObserver() == observerID);
    IAUX_EXPECT_TRUE(dstTerrain->getGenerateVoxelsDelegate().isValid());

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, NewProjectSceneUsesDefaultOctreeSize)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const bool createdProject = !iProject::isInstantiated();
    if (createdProject)
    {
        iProject::createInstance();
    }

    const char *folder = "/tmp/igor_test_voxel_project_default_octree";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    {
        std::ofstream stream("/tmp/igor_test_voxel_project_default_octree/project_config.project");
        stream << R"({
    "projectName": "Voxel Project",
    "projectScene": {
        "systems": [
            "igor_transform_system",
            "igor_mesh_render_system",
            "igor_voxel_terrain_system"
        ]
    }
})";
        stream.close();
    }

    iProject::getInstance().load(folder, iProject::iMode::Edit);
    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(scene != nullptr);
    if (scene != nullptr)
    {
        IAUX_EXPECT_TRUE(scene->hasOctree());
        if (scene->hasOctree())
        {
            IAUX_EXPECT_EQUAL(iEntityScene::DEFAULT_OCTREE_HALF_EDGE, 1000000.0);
            IAUX_EXPECT_EQUAL(scene->getOctree().getVolume()._halfEdgeLength, iEntityScene::DEFAULT_OCTREE_HALF_EDGE);
            IAUX_EXPECT_EQUAL(scene->getOctree().getMaxDepth(), iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
        }
    }
    iProject::getInstance().unload();
    std::filesystem::remove_all(folder);

    if (createdProject)
    {
        iProject::destroyInstance();
    }

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, ProjectSceneKeepsExplicitOctreeSize)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const bool createdProject = !iProject::isInstantiated();
    if (createdProject)
    {
        iProject::createInstance();
    }

    const char *folder = "/tmp/igor_test_voxel_project_explicit_octree";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    {
        std::ofstream stream("/tmp/igor_test_voxel_project_explicit_octree/project_config.project");
        stream << R"({
    "projectName": "Voxel Project",
    "projectScene": {
        "octree": {
            "volume": {
                "center": {"x": 0.0, "y": 0.0, "z": 0.0},
                "halfEdgeLength": 100000.0
            },
            "splitThreshold": 8,
            "maxDepth": 16
        },
        "systems": [
            "igor_transform_system",
            "igor_mesh_render_system",
            "igor_voxel_terrain_system"
        ]
    }
})";
        stream.close();
    }

    iProject::getInstance().load(folder, iProject::iMode::Edit);
    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(scene != nullptr);
    if (scene != nullptr)
    {
        IAUX_EXPECT_TRUE(scene->hasOctree());
        if (scene->hasOctree())
        {
            IAUX_EXPECT_EQUAL(scene->getOctree().getVolume()._halfEdgeLength, 100000.0);
            IAUX_EXPECT_EQUAL(scene->getOctree().getMaxDepth(), 16u);
        }
    }
    iProject::getInstance().unload();
    std::filesystem::remove_all(folder);

    if (createdProject)
    {
        iProject::destroyInstance();
    }

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, CreatedProjectUsesDefaultOctreeSize)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const bool createdProject = !iProject::isInstantiated();
    if (createdProject)
    {
        iProject::createInstance();
    }

    const char *folder = "/tmp/igor_test_voxel_project_created_octree";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);

    const std::filesystem::path templateRoot = std::filesystem::temp_directory_path() / "igor_test_voxel_project_template";
    std::filesystem::remove_all(templateRoot);
    std::filesystem::create_directories(templateRoot / "projects" / "default");
    {
        std::ofstream stream(templateRoot / "projects" / "default" / "project_config.project");
        stream << R"({
    "projectName": "Project Template",
    "projectScene": {
        "systems": [
            "igor_transform_system",
            "igor_mesh_render_system"
        ]
    }
})";
    }
    {
        std::ofstream stream(templateRoot / "projects" / "default" / "resource_dictionary.json");
        stream << "[]";
    }
    const iaString templateSearchPath(templateRoot.string().c_str());
    iResourceManager::getInstance().addSearchPath(templateSearchPath);

    iProject::getInstance().create(folder);
    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(scene != nullptr);
    if (scene != nullptr)
    {
        IAUX_EXPECT_TRUE(scene->hasOctree());
        if (scene->hasOctree())
        {
            IAUX_EXPECT_EQUAL(iEntityScene::DEFAULT_OCTREE_HALF_EDGE, 1000000.0);
            IAUX_EXPECT_EQUAL(scene->getOctree().getVolume()._halfEdgeLength, iEntityScene::DEFAULT_OCTREE_HALF_EDGE);
            IAUX_EXPECT_EQUAL(scene->getOctree().getMaxDepth(), iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
        }
    }
    iProject::getInstance().unload();
    std::filesystem::remove_all(folder);
    iResourceManager::getInstance().removeSearchPath(templateSearchPath);
    std::filesystem::remove_all(templateRoot);

    if (createdProject)
    {
        iProject::destroyInstance();
    }

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}

IAUX_TEST(VoxelTerrainTests, MinDiscoveryBoundariesDefaultsAndValidation)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._x, 0);
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._y, 0);
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._z, 0);

    terrain.setMaxDiscoveryBoundaries(iaVector3I(6, 3, 8));
    terrain.setMinDiscoveryBoundaries(iaVector3I(-2, -4, 1));
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._x, -2);
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._y, -4);
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._z, 1);

    terrain.setMinDiscoveryBoundaries(iaVector3I(-2, 3, 1));
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._y, -4);

    terrain.setMinDiscoveryBoundaries(iaVector3I(-2, -iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY - 1, 1));
    IAUX_EXPECT_EQUAL(terrain.getMinDiscoveryBoundaries()._y, -4);

    terrain.setMaxDiscoveryBoundaries(iaVector3I(6, -4, 8));
    IAUX_EXPECT_EQUAL(terrain.getMaxDiscoveryBoundaries()._y, 3);
}

IAUX_TEST(VoxelTerrainTests, WorldBoundsWithMinDiscoveryBoundaries)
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

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("vt_min_bounds_test");

    iEntityPtr terrainEntity = scene->createEntity("terrain");
    terrainEntity->addComponent(new iTransformComponent(iaVector3d(10.0, 20.0, 30.0)));
    auto terrain = terrainEntity->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(),
        iVoxelTerrainPlacePropsDelegate(),
        5,
        1,
        iaVector3I(4, 2, 4)));
    terrain->setVoxelSizeExponent(0);
    terrain->setMinDiscoveryBoundaries(iaVector3I(0, -2, 0));

    iaSphered sphere;
    IAUX_EXPECT_TRUE(terrain->getWorldBounds(sphere));
    const iaVector3d expectedSize(4.0 * 512.0, 4.0 * 512.0, 4.0 * 512.0);
    const iaVector3d expectedCenter = iaVector3d(10.0, 20.0 - 2.0 * 512.0, 30.0) + expectedSize * 0.5;
    IAUX_EXPECT_NEAR(sphere._center._x, expectedCenter._x, 1e-6);
    IAUX_EXPECT_NEAR(sphere._center._y, expectedCenter._y, 1e-6);
    IAUX_EXPECT_NEAR(sphere._center._z, expectedCenter._z, 1e-6);
    IAUX_EXPECT_NEAR(sphere._radius, expectedSize.length() * 0.5, 1e-6);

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

IAUX_TEST(VoxelTerrainTests, PrefabSerializationMinDiscoveryBoundariesRoundTrip)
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

    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }

    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());

    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    srcTerrain->setMaxDiscoveryBoundaries(iaVector3I(8, 3, 12));
    srcTerrain->setMinDiscoveryBoundaries(iaVector3I(-3, -5, -1));

    iEntityPtr copiedEntity = srcScene->createEntity(terrainEntity, false);
    IAUX_EXPECT_TRUE(copiedEntity != nullptr);
    if (copiedEntity != nullptr)
    {
        auto copiedTerrain = copiedEntity->getComponent<iVoxelTerrainComponent>();
        IAUX_EXPECT_TRUE(copiedTerrain != nullptr);
        if (copiedTerrain != nullptr)
        {
            IAUX_EXPECT_EQUAL(copiedTerrain->getMinDiscoveryBoundaries()._x, -3);
            IAUX_EXPECT_EQUAL(copiedTerrain->getMinDiscoveryBoundaries()._y, -5);
            IAUX_EXPECT_EQUAL(copiedTerrain->getMinDiscoveryBoundaries()._z, -1);
        }
    }

    const iEntityID terrainEntityID = terrainEntity->getID();
    const char *tempPath = "/tmp/igor_test_voxel_terrain_min_discovery_roundtrip.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(tempPath, srcPrefab));

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    IAUX_EXPECT_TRUE(iPrefabIO::read(tempPath, dstPrefab));
    std::remove(tempPath);

    iEntityScenePtr dstScene = iEntitySystemModule::getInstance().getScene(dstPrefab->getSceneID());
    iEntityPtr loadedEntity = dstScene->getEntity(terrainEntityID);
    IAUX_EXPECT_TRUE(loadedEntity != nullptr);
    if (loadedEntity != nullptr)
    {
        auto dstTerrain = loadedEntity->getComponent<iVoxelTerrainComponent>();
        IAUX_EXPECT_TRUE(dstTerrain != nullptr);
        if (dstTerrain != nullptr)
        {
            IAUX_EXPECT_EQUAL(dstTerrain->getMinDiscoveryBoundaries()._x, -3);
            IAUX_EXPECT_EQUAL(dstTerrain->getMinDiscoveryBoundaries()._y, -5);
            IAUX_EXPECT_EQUAL(dstTerrain->getMinDiscoveryBoundaries()._z, -1);
            IAUX_EXPECT_EQUAL(dstTerrain->getMaxDiscoveryBoundaries()._y, 3);
        }
    }

    iEntitySystemModule::getInstance().destroyScene(dstScene->getID());
    dstPrefab.reset();

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }

    if (createdConfig)
    {
        iConfig::destroyInstance();
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}
