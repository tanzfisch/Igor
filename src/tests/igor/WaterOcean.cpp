// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/simulation/iOceanSimulation.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iWaterComponent.h>
#include <igor/entities/systems/iWaterSystem.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/system/iTimer.h>

#include <cmath>
#include <complex>
#include <vector>

using namespace igor;

namespace
{
    struct iWaterTestGuard
    {
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        iWaterTestGuard()
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
                _createdResourceManager = true;
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }
        }

        ~iWaterTestGuard()
        {
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdResourceManager)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }
    };
}

IAUX_TEST(WaterOceanTests, FFT2DRoundTripAndParseval)
{
    const uint32 N = 16;
    std::vector<std::complex<float64>> data(N * N);
    float64 timeEnergy = 0.0;

    for (uint32 y = 0; y < N; ++y)
    {
        for (uint32 x = 0; x < N; ++x)
        {
            const float64 v = std::sin(2.0 * M_PI * x / N) + 0.5 * std::cos(4.0 * M_PI * y / N);
            data[y * N + x] = std::complex<float64>(v, 0.25 * v);
            timeEnergy += std::norm(data[y * N + x]);
        }
    }

    std::vector<std::complex<float64>> freq = data;
    iOceanSimulation::fft2D(freq, N, false);

    float64 freqEnergy = 0.0;
    for (const auto &c : freq)
    {
        freqEnergy += std::norm(c);
    }
    IAUX_EXPECT_NEAR(freqEnergy / static_cast<float64>(N * N), timeEnergy, 1e-9);

    iOceanSimulation::fft2D(freq, N, true);
    for (uint32 i = 0; i < N * N; ++i)
    {
        IAUX_EXPECT_NEAR(freq[i].real(), data[i].real(), 1e-9);
        IAUX_EXPECT_NEAR(freq[i].imag(), data[i].imag(), 1e-9);
    }
}

IAUX_TEST(WaterOceanTests, JONSWAPTMASpectrumAndSimulation)
{
    const float64 shallowFactor = iOceanSimulation::tmaDepthFactor(1.0, 2.0);
    const float64 deepFactor = iOceanSimulation::tmaDepthFactor(1.0, 500.0);
    IAUX_EXPECT_TRUE(shallowFactor > 0.0 && shallowFactor < deepFactor);
    IAUX_EXPECT_NEAR(deepFactor, 1.0, 1e-6);

    iOceanParameters calmParams;
    calmParams._resolution = 32;
    calmParams._windSpeed = 4.0;
    calmParams._depth = 50.0;
    calmParams._fetch = 50000.0;
    calmParams._patchSize = 100.0;

    iOceanParameters stormParams = calmParams;
    stormParams._windSpeed = 18.0;

    iOceanSimulation calmSim(calmParams);
    iOceanSimulation stormSim(stormParams);

    calmSim.update(1.5);
    stormSim.update(1.5);

    float64 calmRms = 0.0;
    float64 stormRms = 0.0;
    const uint32 count = calmParams._resolution * calmParams._resolution;
    for (uint32 i = 0; i < count; ++i)
    {
        const auto &dc = calmSim.getDisplacements()[i];
        const auto &ds = stormSim.getDisplacements()[i];
        const auto &nc = calmSim.getNormals()[i];
        IAUX_EXPECT_TRUE(std::isfinite(dc._y));
        IAUX_EXPECT_NEAR(nc.length(), 1.0, 1e-5);
        IAUX_EXPECT_TRUE(nc._y > 0.0);
        calmRms += dc._y * dc._y;
        stormRms += ds._y * ds._y;
    }
    calmRms = std::sqrt(calmRms / count);
    stormRms = std::sqrt(stormRms / count);

    IAUX_EXPECT_TRUE(calmRms > 0.0);
    IAUX_EXPECT_TRUE(stormRms > calmRms);

    const float64 h0 = stormSim.sampleHeight(12.3, 45.6);
    IAUX_EXPECT_TRUE(std::isfinite(h0));
}

IAUX_TEST(WaterOceanTests, RadialLODDiscMesh)
{
    iMeshPtr mesh = iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32);
    IAUX_EXPECT_TRUE(mesh != nullptr);
    IAUX_EXPECT_TRUE(mesh->getVertexCount() > 0u);
    IAUX_EXPECT_TRUE(mesh->getTrianglesCount() > 0u);
}

IAUX_TEST(WaterOceanTests, WaterComponentAndPrefabRoundTrip)
{
    iWaterTestGuard guard;

    iWaterComponent comp;
    IAUX_EXPECT_EQUAL(iWaterComponent::getTypeName(), "igor_water_component");
    IAUX_EXPECT_EQUAL(iWaterComponent::getDisplayName(), "Water");

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_test");
    iEntityPtr entity = scene->createEntity("ocean");
    entity->addComponent(new iTransformComponent(iaVector3d(0.0, 2.0, 0.0)));
    auto waterComp = entity->addComponent(new iWaterComponent());
    waterComp->setWindSpeed(15.0);
    waterComp->setWindDirection(0.75);
    waterComp->setFetch(80000.0);
    waterComp->setDepth(35.0);
    waterComp->setChoppiness(1.4);
    waterComp->setPatchSize(180.0);
    waterComp->setResolution(64);
    waterComp->setDiscRadius(1500.0);

    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));

    iEntitySystemModule::getInstance().destroyScene(scene);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));

    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);

    auto loadedWater = loadedScene->getEntity(entityID)->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(loadedWater != nullptr);
    IAUX_EXPECT_NEAR(loadedWater->getWindSpeed(), 15.0, 1e-6);
    IAUX_EXPECT_NEAR(loadedWater->getWindDirection(), 0.75, 1e-6);
    IAUX_EXPECT_NEAR(loadedWater->getFetch(), 80000.0, 1e-6);
    IAUX_EXPECT_NEAR(loadedWater->getDepth(), 35.0, 1e-6);
    IAUX_EXPECT_NEAR(loadedWater->getChoppiness(), 1.4, 1e-6);
    IAUX_EXPECT_NEAR(loadedWater->getPatchSize(), 180.0, 1e-6);
    IAUX_EXPECT_EQUAL(loadedWater->getResolution(), 64u);
    IAUX_EXPECT_NEAR(loadedWater->getDiscRadius(), 1500.0, 1e-6);

    iEntitySystemModule::getInstance().destroyScene(loadedScene);
}
