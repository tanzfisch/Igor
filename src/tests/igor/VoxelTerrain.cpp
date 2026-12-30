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
    IAUX_EXPECT_EQUAL(terrain.getVoxelBlockSetupDistance(), 4u);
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
    IAUX_EXPECT_EQUAL(configured.getVoxelBlockSetupDistance(), 2u);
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
