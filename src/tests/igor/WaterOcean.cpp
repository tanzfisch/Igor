// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/simulation/iOceanSimulation.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iWaterComponent.h>
#include <igor/entities/systems/iWaterSystem.h>
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/resources/texture/iPixmap.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/system/iTimer.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/shader/loader/iShaderIO.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/utils/iJsonUtil.h>

#include <cmath>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <iaux/system/iaPath.h>
#include <fstream>
#include <limits>
#include <array>
#include <type_traits>
#include <complex>
#include <vector>
#include <array>
#include <type_traits>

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
                            {IGOR_RESOURCE_PARAM_SOURCE, tmpPath}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(loadPrefab != nullptr && loadPrefab->isValid());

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

namespace
{
    std::vector<float64> waterVertexRadii(iMeshPtr mesh)
    {
        std::vector<float64> result;
        if (mesh == nullptr || !mesh->hasRawData())
        {
            return result;
        }

        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexDataSize = 0;
        uint32 vertexDataSize = 0;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);
        const uint32 stride = mesh->getLayout().getStride();
        const uint8 *vertices = static_cast<const uint8 *>(vertexData);
        for (uint32 offset = 0; stride != 0 && offset + stride <= vertexDataSize; offset += stride)
        {
            float32 position[3];
            std::memcpy(position, vertices + offset, sizeof(position));
            result.push_back(std::hypot(static_cast<float64>(position[0]), static_cast<float64>(position[2])));
        }
        return result;
    }

    bool waterDiscHasRadii(iMeshPtr mesh, float64 radius, uint32 rings, uint32 segments, float64 exponent)
    {
        const std::vector<float64> radii = waterVertexRadii(mesh);
        if (radii.size() != static_cast<size_t>(1 + rings * segments) || radii[0] != 0.0)
        {
            return false;
        }

        for (uint32 r = 1; r <= rings; ++r)
        {
            const float64 expected = radius * std::pow(static_cast<float64>(r) / static_cast<float64>(rings), exponent);
            for (uint32 s = 0; s < segments; ++s)
            {
                if (!(std::abs(radii[1 + (r - 1) * segments + s] - expected) <= 1e-3))
                {
                    return false;
                }
            }
        }
        return true;
    }
}

IAUX_TEST(WaterOceanTests, RadialExponentDefault)
{
    iWaterComponent water;
    IAUX_EXPECT_EQUAL(water.getRadialExponent(), 2.5);

    IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32), 500.0, 16, 32, 2.5));
    IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32, 2.5), 500.0, 16, 32, 2.5));
}

IAUX_TEST(WaterOceanTests, RadialExponentValidation)
{
    iWaterComponent water;
    const uint16 initialVersion = water.getVersion();

    water.setRadialExponent(1.0);
    IAUX_EXPECT_EQUAL(water.getRadialExponent(), 1.0);
    IAUX_EXPECT_TRUE(water.getVersion() != initialVersion);

    water.setRadialExponent(4.25);
    IAUX_EXPECT_EQUAL(water.getRadialExponent(), 4.25);

    for (const float64 value : {0.5, 0.0, -3.0})
    {
        water.setRadialExponent(value);
        IAUX_EXPECT_EQUAL(water.getRadialExponent(), 1.0);
    }

    water.setRadialExponent(3.0);
    const uint16 version = water.getVersion();
    water.setRadialExponent(std::numeric_limits<float64>::quiet_NaN());
    water.setRadialExponent(std::numeric_limits<float64>::infinity());
    water.setRadialExponent(-std::numeric_limits<float64>::infinity());
    water.setRadialExponent(3.0);
    IAUX_EXPECT_EQUAL(water.getRadialExponent(), 3.0);
    IAUX_EXPECT_EQUAL(water.getVersion(), version);

    IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 8, 16, 0.0), 500.0, 8, 16, 1.0));
    IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 8, 16, std::numeric_limits<float64>::quiet_NaN()), 500.0, 8, 16, 2.5));
    IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 8, 16, std::numeric_limits<float64>::infinity()), 500.0, 8, 16, 2.5));
}

IAUX_TEST(WaterOceanTests, RingRadiiFollowRadialExponent)
{
    for (const float64 exponent : {1.0, 2.5, 3.75, 6.0})
    {
        IAUX_EXPECT_TRUE(waterDiscHasRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32, exponent), 500.0, 16, 32, exponent));
    }

    const auto linear = waterVertexRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32, 1.0));
    const auto dense = waterVertexRadii(iOceanSimulation::buildRadialDiscMesh(500.0, 16, 32, 4.0));
    IAUX_EXPECT_TRUE(linear.size() > 8 && dense.size() > 8);
    if (linear.size() > 8 && dense.size() > 8)
    {
        IAUX_EXPECT_TRUE(dense[1 + 7 * 32] < linear[1 + 7 * 32]);
        IAUX_EXPECT_NEAR(dense.back(), 500.0, 1e-3);
    }
}

IAUX_TEST(WaterOceanTests, RadialExponentCopy)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("copy_water_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setRadialExponent(4.5);

    iEntityPtr copied = scene->createEntity(entity, false);
    auto copiedWater = copied->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(copiedWater != nullptr && copiedWater != water);
    if (copiedWater != nullptr)
    {
        IAUX_EXPECT_EQUAL(copiedWater->getRadialExponent(), 4.5);
    }

    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(WaterOceanTests, RadialExponentPrefabRoundTrip)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_exponent_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setRadialExponent(4.125);
    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water_exponent.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));
    iEntitySystemModule::getInstance().destroyScene(scene);

    json data = iJsonUtil::parse(tmpPath);
    bool found = false;
    for (const auto &entityJson : data["entityScene"]["entities"])
    {
        for (const auto &componentJson : entityJson["components"])
        {
            if (componentJson.contains("radialExponent"))
            {
                found = true;
                IAUX_EXPECT_EQUAL(componentJson["radialExponent"].get<float64>(), 4.125);
            }
        }
    }
    IAUX_EXPECT_TRUE(found);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));
    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);
    if (loadedScene != nullptr)
    {
        auto loadedWater = loadedScene->getEntity(entityID)->getComponent<iWaterComponent>();
        IAUX_EXPECT_TRUE(loadedWater != nullptr);
        if (loadedWater != nullptr)
        {
            IAUX_EXPECT_EQUAL(loadedWater->getRadialExponent(), 4.125);
        }
        iEntitySystemModule::getInstance().destroyScene(loadedScene);
    }

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            componentJson.erase("radialExponent");
        }
    }
    {
        std::ofstream output("/tmp/igor_test_water_exponent.prefab");
        output << data.dump();
    }

    iPrefabPtr legacyPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, legacyPrefab));
    iEntityScenePtr legacyScene = iEntitySystemModule::getInstance().getScene(legacyPrefab->getSceneID());
    IAUX_EXPECT_TRUE(legacyScene != nullptr);
    if (legacyScene != nullptr)
    {
        auto legacyWater = legacyScene->getEntity(entityID)->getComponent<iWaterComponent>();
        IAUX_EXPECT_TRUE(legacyWater != nullptr);
        if (legacyWater != nullptr)
        {
            IAUX_EXPECT_EQUAL(legacyWater->getRadialExponent(), 2.5);
        }

        iEntitySystemModule::getInstance().destroyScene(legacyScene);
    }

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            if (componentJson["componentType"] == "water")
            {
                componentJson["radialExponent"] = -1.0;
            }
        }
    }
    {
        std::ofstream output("/tmp/igor_test_water_exponent.prefab");
        output << data.dump();
    }

    iPrefabPtr invalidPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, invalidPrefab));
    iEntityScenePtr invalidScene = iEntitySystemModule::getInstance().getScene(invalidPrefab->getSceneID());
    IAUX_EXPECT_TRUE(invalidScene != nullptr);
    if (invalidScene != nullptr)
    {
        auto invalidWater = invalidScene->getEntity(entityID) != nullptr ? invalidScene->getEntity(entityID)->getComponent<iWaterComponent>() : nullptr;
        IAUX_EXPECT_TRUE(invalidWater != nullptr);
        if (invalidWater != nullptr)
        {
            IAUX_EXPECT_EQUAL(invalidWater->getRadialExponent(), 1.0);
        }
        iEntitySystemModule::getInstance().destroyScene(invalidScene);
    }

    std::filesystem::remove("/tmp/igor_test_water_exponent.prefab");
}

#if defined(__linux__) && __has_include(<EGL/egl.h>)
#define WATER_TEST_EGL
#include <dlfcn.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "../../../vendor/Glad/include/glad/glad.h"
#endif

namespace
{
    template <typename Tag, typename Tag::type M>
    struct WaterTestAccess
    {
        friend typename Tag::type getWaterTestAccess(Tag)
        {
            return M;
        }
    };

    struct WaterTestMaterialTag
    {
        typedef iMaterialPtr igor::iWaterComponent::*type;
        friend type getWaterTestAccess(WaterTestMaterialTag);
    };

    template struct WaterTestAccess<WaterTestMaterialTag, &igor::iWaterComponent::_material>;

    struct WaterTestFlushQueuesTag
    {
        typedef void (igor::iEntityScene::*type)();
        friend type getWaterTestAccess(WaterTestFlushQueuesTag);
    };

    template struct WaterTestAccess<WaterTestFlushQueuesTag, &igor::iEntityScene::flushQueues>;

    struct WaterTestTextureIDTag
    {
        typedef uint32 igor::iTexture::*type;
        friend type getWaterTestAccess(WaterTestTextureIDTag);
    };

    template struct WaterTestAccess<WaterTestTextureIDTag, &igor::iTexture::_textureID>;


IAUX_TEST(WaterOceanTests, WaterDepthParametersValidationAndCopy)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("water_depth_params_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());

    IAUX_EXPECT_NEAR(water->getColorAbsorptionDistance(), 12.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getOpacityAbsorptionDistance(), 6.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getShoreFoamWidth(), 1.5, 1e-9);
    IAUX_EXPECT_NEAR(water->getRefractionStrength(), 0.03, 1e-9);

    water->setColorAbsorptionDistance(18.5);
    water->setOpacityAbsorptionDistance(9.25);
    water->setShoreFoamWidth(2.4);
    water->setRefractionStrength(0.055);
    IAUX_EXPECT_NEAR(water->getColorAbsorptionDistance(), 18.5, 1e-9);
    IAUX_EXPECT_NEAR(water->getOpacityAbsorptionDistance(), 9.25, 1e-9);
    IAUX_EXPECT_NEAR(water->getShoreFoamWidth(), 2.4, 1e-9);
    IAUX_EXPECT_NEAR(water->getRefractionStrength(), 0.055, 1e-9);

    const uint16 version = water->getVersion();
    const float64 nan = std::numeric_limits<float64>::quiet_NaN();
    const float64 inf = std::numeric_limits<float64>::infinity();
    water->setColorAbsorptionDistance(nan);
    water->setColorAbsorptionDistance(inf);
    water->setOpacityAbsorptionDistance(nan);
    water->setShoreFoamWidth(-inf);
    water->setRefractionStrength(nan);
    IAUX_EXPECT_EQUAL(water->getVersion(), version);

    water->setColorAbsorptionDistance(-5.0);
    water->setOpacityAbsorptionDistance(0.0);
    water->setShoreFoamWidth(-2.0);
    water->setRefractionStrength(-1.0);
    IAUX_EXPECT_NEAR(water->getColorAbsorptionDistance(), 0.01, 1e-9);
    IAUX_EXPECT_NEAR(water->getOpacityAbsorptionDistance(), 0.01, 1e-9);
    IAUX_EXPECT_NEAR(water->getShoreFoamWidth(), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getRefractionStrength(), 0.0, 1e-9);

    water->setColorAbsorptionDistance(15.0);
    water->setOpacityAbsorptionDistance(7.5);
    water->setShoreFoamWidth(1.8);
    water->setRefractionStrength(0.04);

    iEntityPtr copied = scene->createEntity(entity, false);
    auto copiedWater = copied->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(copiedWater != nullptr && copiedWater != water);
    if (copiedWater != nullptr)
    {
        IAUX_EXPECT_NEAR(copiedWater->getColorAbsorptionDistance(), 15.0, 1e-9);
        IAUX_EXPECT_NEAR(copiedWater->getOpacityAbsorptionDistance(), 7.5, 1e-9);
        IAUX_EXPECT_NEAR(copiedWater->getShoreFoamWidth(), 1.8, 1e-9);
        IAUX_EXPECT_NEAR(copiedWater->getRefractionStrength(), 0.04, 1e-9);
    }

    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(WaterOceanTests, WaterDepthParametersPrefabRoundTripAndDefaults)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_depth_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setColorAbsorptionDistance(18.5);
    water->setOpacityAbsorptionDistance(9.25);
    water->setShoreFoamWidth(2.4);
    water->setRefractionStrength(0.055);
    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water_depth.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));
    iEntitySystemModule::getInstance().destroyScene(scene);

    json data = iJsonUtil::parse(tmpPath);
    bool foundAll = false;
    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            if (componentJson.contains("colorAbsorptionDistance") &&
                componentJson.contains("opacityAbsorptionDistance") &&
                componentJson.contains("shoreFoamWidth") &&
                componentJson.contains("refractionStrength"))
            {
                foundAll = true;
            }
        }
    }
    IAUX_EXPECT_TRUE(foundAll);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));
    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);
    if (loadedScene != nullptr)
    {
        iEntityPtr loadedEntity = loadedScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(loadedEntity != nullptr);
        if (loadedEntity != nullptr)
        {
            auto loadedWater = loadedEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(loadedWater != nullptr);
            if (loadedWater != nullptr)
            {
                IAUX_EXPECT_NEAR(loadedWater->getColorAbsorptionDistance(), 18.5, 1e-9);
                IAUX_EXPECT_NEAR(loadedWater->getOpacityAbsorptionDistance(), 9.25, 1e-9);
                IAUX_EXPECT_NEAR(loadedWater->getShoreFoamWidth(), 2.4, 1e-9);
                IAUX_EXPECT_NEAR(loadedWater->getRefractionStrength(), 0.055, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(loadedScene);
    }

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            componentJson.erase("colorAbsorptionDistance");
            componentJson.erase("opacityAbsorptionDistance");
            componentJson.erase("shoreFoamWidth");
            componentJson.erase("refractionStrength");
        }
    }
    const iaString legacyPath("/tmp/igor_test_water_depth_legacy.prefab");
    {
        std::ofstream out("/tmp/igor_test_water_depth_legacy.prefab");
        out << data.dump(2);
    }

    iParameters legacyParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                              {IGOR_RESOURCE_PARAM_SOURCE, legacyPath}});
    iPrefabPtr legacyPrefab = iResourceManager::getInstance().loadResource<iPrefab>(legacyParams);
    IAUX_EXPECT_TRUE(legacyPrefab != nullptr && legacyPrefab->isValid());
    iEntityScenePtr legacyScene = iEntitySystemModule::getInstance().getScene(legacyPrefab->getSceneID());
    IAUX_EXPECT_TRUE(legacyScene != nullptr);
    if (legacyScene != nullptr)
    {
        iEntityPtr legacyEntity = legacyScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(legacyEntity != nullptr);
        if (legacyEntity != nullptr)
        {
            auto legacyWater = legacyEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(legacyWater != nullptr);
            if (legacyWater != nullptr)
            {
                IAUX_EXPECT_NEAR(legacyWater->getColorAbsorptionDistance(), 12.0, 1e-9);
                IAUX_EXPECT_NEAR(legacyWater->getOpacityAbsorptionDistance(), 6.0, 1e-9);
                IAUX_EXPECT_NEAR(legacyWater->getShoreFoamWidth(), 1.5, 1e-9);
                IAUX_EXPECT_NEAR(legacyWater->getRefractionStrength(), 0.03, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(legacyScene);
    }
}

IAUX_TEST(WaterOceanTests, WaterShadingParametersValidationAndCopy)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("water_shading_params_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    IAUX_EXPECT_NEAR(water->getDepthVerticalBlend(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getFresnelBias(), 0.02, 1e-9);
    IAUX_EXPECT_NEAR(water->getFresnelPower(), 5.0, 1e-9);

    const uint16 version = water->getVersion();
    const float64 nan = std::numeric_limits<float64>::quiet_NaN();
    const float64 inf = std::numeric_limits<float64>::infinity();
    water->setDepthVerticalBlend(nan);
    water->setFresnelBias(inf);
    water->setFresnelPower(-inf);
    IAUX_EXPECT_EQUAL(water->getVersion(), version);

    water->setDepthVerticalBlend(-1.0);
    water->setFresnelBias(-1.0);
    water->setFresnelPower(-1.0);
    IAUX_EXPECT_NEAR(water->getDepthVerticalBlend(), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getFresnelBias(), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getFresnelPower(), 0.01, 1e-9);

    water->setDepthVerticalBlend(2.0);
    water->setFresnelBias(2.0);
    IAUX_EXPECT_NEAR(water->getDepthVerticalBlend(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getFresnelBias(), 1.0, 1e-9);

    water->setDepthVerticalBlend(0.65);
    water->setFresnelBias(0.12);
    water->setFresnelPower(8.5);
    iEntityPtr copied = scene->createEntity(entity, false);
    auto copiedWater = copied->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(copiedWater != nullptr && copiedWater != water);
    if (copiedWater != nullptr)
    {
        IAUX_EXPECT_NEAR(copiedWater->getDepthVerticalBlend(), 0.65, 1e-9);
        IAUX_EXPECT_NEAR(copiedWater->getFresnelBias(), 0.12, 1e-9);
        IAUX_EXPECT_NEAR(copiedWater->getFresnelPower(), 8.5, 1e-9);
    }
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(WaterOceanTests, WaterShadingParametersPrefabRoundTripAndDefaults)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_shading_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setDepthVerticalBlend(0.65);
    water->setFresnelBias(0.12);
    water->setFresnelPower(8.5);
    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water_shading.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));
    iEntitySystemModule::getInstance().destroyScene(scene);

    json data = iJsonUtil::parse(tmpPath);
    bool foundAll = false;
    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            if (componentJson.contains("depthVerticalBlend") &&
                componentJson.contains("fresnelBias") &&
                componentJson.contains("fresnelPower"))
            {
                foundAll = true;
            }
        }
    }
    IAUX_EXPECT_TRUE(foundAll);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));
    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);
    if (loadedScene != nullptr)
    {
        iEntityPtr loadedEntity = loadedScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(loadedEntity != nullptr);
        if (loadedEntity != nullptr)
        {
            auto loadedWater = loadedEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(loadedWater != nullptr);
            if (loadedWater != nullptr)
            {
                IAUX_EXPECT_NEAR(loadedWater->getDepthVerticalBlend(), 0.65, 1e-9);
                IAUX_EXPECT_NEAR(loadedWater->getFresnelBias(), 0.12, 1e-9);
                IAUX_EXPECT_NEAR(loadedWater->getFresnelPower(), 8.5, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(loadedScene);
    }

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            componentJson.erase("depthVerticalBlend");
            componentJson.erase("fresnelBias");
            componentJson.erase("fresnelPower");
        }
    }
    const iaString legacyPath("/tmp/igor_test_water_shading_legacy.prefab");
    {
        std::ofstream out("/tmp/igor_test_water_shading_legacy.prefab");
        out << data.dump(2);
    }

    iPrefabPtr legacyPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(legacyPath, legacyPrefab));
    iEntityScenePtr legacyScene = iEntitySystemModule::getInstance().getScene(legacyPrefab->getSceneID());
    IAUX_EXPECT_TRUE(legacyScene != nullptr);
    if (legacyScene != nullptr)
    {
        iEntityPtr legacyEntity = legacyScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(legacyEntity != nullptr);
        if (legacyEntity != nullptr)
        {
            auto legacyWater = legacyEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(legacyWater != nullptr);
            if (legacyWater != nullptr)
            {
                IAUX_EXPECT_NEAR(legacyWater->getDepthVerticalBlend(), 1.0, 1e-9);
                IAUX_EXPECT_NEAR(legacyWater->getFresnelBias(), 0.02, 1e-9);
                IAUX_EXPECT_NEAR(legacyWater->getFresnelPower(), 5.0, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(legacyScene);
    }
    std::filesystem::remove("/tmp/igor_test_water_shading.prefab");
    std::filesystem::remove("/tmp/igor_test_water_shading_legacy.prefab");
}

#ifdef WATER_TEST_EGL
    __eglMustCastToProperFunctionPointerType (*waterTestGetProc)(const char *) = nullptr;

    void *waterTestLoadGL(const char *name)
    {
        return reinterpret_cast<void *>(waterTestGetProc(name));
    }

    struct WaterTestGPU
    {
        void *_library = nullptr;
        EGLDisplay _display = EGL_NO_DISPLAY;
        EGLContext _context = EGL_NO_CONTEXT;
        bool _available = false;

        EGLBoolean (*_terminate)(EGLDisplay) = nullptr;
        EGLBoolean (*_makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
        EGLBoolean (*_destroyContext)(EGLDisplay, EGLContext) = nullptr;

        template <typename T>
        T symbol(const char *name)
        {
            return reinterpret_cast<T>(dlsym(_library, name));
        }

        WaterTestGPU()
        {
            _library = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
            if (_library == nullptr)
            {
                return;
            }

            waterTestGetProc = symbol<decltype(waterTestGetProc)>("eglGetProcAddress");
            auto initialize = symbol<decltype(&eglInitialize)>("eglInitialize");
            auto bindAPI = symbol<decltype(&eglBindAPI)>("eglBindAPI");
            auto chooseConfig = symbol<decltype(&eglChooseConfig)>("eglChooseConfig");
            auto createContext = symbol<decltype(&eglCreateContext)>("eglCreateContext");
            _terminate = symbol<decltype(&eglTerminate)>("eglTerminate");
            _makeCurrent = symbol<decltype(&eglMakeCurrent)>("eglMakeCurrent");
            _destroyContext = symbol<decltype(&eglDestroyContext)>("eglDestroyContext");

            if (waterTestGetProc == nullptr || initialize == nullptr || bindAPI == nullptr ||
                chooseConfig == nullptr || createContext == nullptr || _terminate == nullptr ||
                _makeCurrent == nullptr || _destroyContext == nullptr)
            {
                return;
            }

            auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(waterTestGetProc("eglGetPlatformDisplayEXT"));
            if (getDisplay == nullptr)
            {
                return;
            }

            _display = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
            if (_display == EGL_NO_DISPLAY || !initialize(_display, nullptr, nullptr))
            {
                _display = EGL_NO_DISPLAY;
                return;
            }

            EGLConfig config = nullptr;
            EGLint count = 0;
            const EGLint attributes[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_NONE};
            const EGLint contextAttributes[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_NONE};
            if (!bindAPI(EGL_OPENGL_API) || !chooseConfig(_display, attributes, &config, 1, &count) || count == 0)
            {
                return;
            }

            _context = createContext(_display, config, EGL_NO_CONTEXT, contextAttributes);
            if (_context == EGL_NO_CONTEXT || !_makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, _context) || !gladLoadGLLoader(waterTestLoadGL))
            {
                return;
            }

            _available = true;
            iRenderer::setGPUResourcesEnabled(true);
        }

        ~WaterTestGPU()
        {
            if (_available)
            {
                if (iRenderer::isInstantiated())
                {
                    iRenderer::getInstance().releaseSceneCopy();
                }
                iRenderer::setGPUResourcesEnabled(false);
            }
            if (_display != EGL_NO_DISPLAY)
            {
                _makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
                if (_context != EGL_NO_CONTEXT)
                {
                    _destroyContext(_display, _context);
                }
                _terminate(_display);
            }
        }
    };
#endif
}

#ifdef WATER_TEST_EGL
IAUX_TEST(WaterOceanTests, SimulationTexturesPersistAndHoldCurrentFrame)
{
    WaterTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }

    iWaterTestGuard guard;
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    std::filesystem::path dataDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (!dataDir.empty() && !std::filesystem::exists(dataDir / "data" / "igor_resource_dictionary.json"))
    {
        if (dataDir == dataDir.parent_path())
        {
            dataDir.clear();
            break;
        }
        dataDir = dataDir.parent_path();
    }
    iResourceManager::getInstance().addSearchPath(iaString((dataDir / "data").string().c_str()));
    iResourceManager::getInstance().loadResourceDictionary("igor_resource_dictionary.json");

    iWaterComponent water;
    water.setResolution(32);

    std::vector<iTexturePtr> displacementTextures;
    std::vector<iTexturePtr> normalFoamTextures;
    std::vector<uint32> displacementIDs;
    for (int frame = 0; frame < 4; ++frame)
    {
        water.render(frame * 0.1, 0.0);
        iMaterialPtr material = water.*getWaterTestAccess(WaterTestMaterialTag());
        IAUX_EXPECT_TRUE(material != nullptr);
        if (material == nullptr)
        {
            return;
        }
        displacementTextures.push_back(material->getTexture(0));
        normalFoamTextures.push_back(material->getTexture(1));
        if (displacementTextures.back() != nullptr)
        {
            displacementIDs.push_back(displacementTextures.back().get()->*getWaterTestAccess(WaterTestTextureIDTag()));
        }
    }

    for (size_t i = 0; i < displacementTextures.size(); ++i)
    {
        IAUX_EXPECT_TRUE(displacementTextures[i] != nullptr);
        IAUX_EXPECT_TRUE(normalFoamTextures[i] != nullptr);
        IAUX_EXPECT_TRUE(displacementTextures[i] == displacementTextures[0]);
        IAUX_EXPECT_TRUE(normalFoamTextures[i] == normalFoamTextures[0]);
    }
    IAUX_EXPECT_TRUE(displacementTextures[0] != normalFoamTextures[0]);

    if (displacementTextures[0] == nullptr || normalFoamTextures[0] == nullptr)
    {
        return;
    }

    IAUX_EXPECT_TRUE(!displacementTextures[0]->useFallback());
    IAUX_EXPECT_TRUE(!normalFoamTextures[0]->useFallback());
    IAUX_EXPECT_EQUAL(displacementTextures[0]->getWidth(), 32);
    IAUX_EXPECT_EQUAL(normalFoamTextures[0]->getWidth(), 32);

    for (const uint32 id : displacementIDs)
    {
        IAUX_EXPECT_EQUAL(id, displacementIDs[0]);
        IAUX_EXPECT_TRUE(glIsTexture(id) == GL_TRUE);
    }

    iOceanParameters referenceParameters;
    referenceParameters._resolution = 32;
    iOceanSimulation reference(referenceParameters);
    reference.update(0.3);
    const iPixmapPtr expected = reference.createDisplacementPixmap();
    std::vector<uint8> pixels(32 * 32 * 4, 0);
    glGetTextureImage(displacementIDs.back(), 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size()), pixels.data());
    IAUX_EXPECT_TRUE(std::memcmp(pixels.data(), expected->getData(), pixels.size()) == 0);
}
#endif

namespace
{
    struct WaterTestSimulationTag
    {
        typedef std::unique_ptr<igor::iOceanSimulation> igor::iWaterComponent::*type;
        friend type getWaterTestAccess(WaterTestSimulationTag);
    };

    template struct WaterTestAccess<WaterTestSimulationTag, &igor::iWaterComponent::_simulation>;

    iaVector3d waterTestDisplacement(const iOceanSimulation &sim, float64 x, float64 z)
    {
        const auto &p = sim.getParameters();
        const uint32 n = p._resolution;
        const float64 L = std::max(p._patchSize, 1.0);

        float64 u = std::fmod(x / L, 1.0);
        if (u < 0.0)
        {
            u += 1.0;
        }
        float64 v = std::fmod(z / L, 1.0);
        if (v < 0.0)
        {
            v += 1.0;
        }

        const float64 fx = u * n;
        const float64 fz = v * n;
        const uint32 x0 = static_cast<uint32>(fx) % n;
        const uint32 z0 = static_cast<uint32>(fz) % n;
        const uint32 x1 = (x0 + 1) % n;
        const uint32 z1 = (z0 + 1) % n;
        const float64 tx = fx - std::floor(fx);
        const float64 tz = fz - std::floor(fz);
        const auto &d = sim.getDisplacements();

        const iaVector3d &d00 = d[z0 * n + x0];
        const iaVector3d &d10 = d[z0 * n + x1];
        const iaVector3d &d01 = d[z1 * n + x0];
        const iaVector3d &d11 = d[z1 * n + x1];

        iaVector3d result;
        const float64 x0Values[4] = {d00._x, d10._x, d01._x, d11._x};
        const float64 yValues[4] = {d00._y, d10._y, d01._y, d11._y};
        const float64 zValues[4] = {d00._z, d10._z, d01._z, d11._z};
        auto interpolate = [tx, tz](const float64 *h)
        {
            const float64 h0 = h[0] + (h[1] - h[0]) * tx;
            const float64 h1 = h[2] + (h[3] - h[2]) * tx;
            return h0 + (h1 - h0) * tz;
        };
        result.set(interpolate(x0Values), interpolate(yValues), interpolate(zValues));
        return result;
    }
}

IAUX_TEST(WaterOceanTests, WaterComponentSampleHeightAccountsForChop)
{
    iWaterTestGuard guard;
    for (float64 choppiness : {1.0, 1.2})
    {
        iWaterComponent water;
        water.setResolution(64);
        water.setPatchSize(200.0);
        water.setChoppiness(choppiness);
        water.sampleHeight(0.0, 0.0);
        auto &sim = *(water.*getWaterTestAccess(WaterTestSimulationTag()));
        sim.update(2.3);

        float64 maxError = 0.0;
        float64 maxUncorrectedError = 0.0;
        float64 maxDisplacementError = 0.0;
        const int count = 300;
        for (int i = 0; i < count; ++i)
        {
            float64 x = -310.0 + i * 7.137;
            float64 z = 420.0 - i * 3.713;
            if ((i % 3) == 0)
            {
                const uint32 index = (i * 13) % 4096;
                x = (index % 64) * 200.0 / 64.0;
                z = (index / 64) * 200.0 / 64.0;
            }

            const iaVector3d d = waterTestDisplacement(sim, x, z);
            const float64 surfaceX = x + d._x;
            const float64 surfaceZ = z + d._z;
            const float64 height = water.sampleHeight(surfaceX, surfaceZ);
            const iaVector3d displacement = water.sampleDisplacement(surfaceX, surfaceZ);

            maxError = std::max(maxError, std::abs(height - d._y));
            maxDisplacementError = std::max(maxDisplacementError, std::hypot(displacement._x - d._x, displacement._z - d._z));
            maxUncorrectedError = std::max(maxUncorrectedError, std::abs(sim.sampleHeight(surfaceX, surfaceZ) - d._y));
            IAUX_EXPECT_EQUAL(displacement._y, height);
        }

        IAUX_EXPECT_TRUE(maxUncorrectedError > 0.05);
        IAUX_EXPECT_TRUE(maxError < 0.001);
        IAUX_EXPECT_TRUE(maxDisplacementError < 0.005);
    }
}

IAUX_TEST(WaterOceanTests, WaterComponentSampleHeightWithoutChopIsUnchanged)
{
    iWaterTestGuard guard;
    iWaterComponent water;
    water.setResolution(32);
    water.setPatchSize(128.0);
    water.setChoppiness(0.0);
    IAUX_EXPECT_EQUAL(water.sampleHeight(3.0, -4.0), 0.0);
    auto &sim = *(water.*getWaterTestAccess(WaterTestSimulationTag()));
    sim.update(1.7);

    iOceanParameters params;
    params._resolution = 32;
    params._patchSize = 128.0;
    params._choppiness = 0.0;
    iOceanSimulation reference(params);
    reference.update(1.7);

    float64 maxHeight = 0.0;
    for (int i = 0; i < 100; ++i)
    {
        const float64 x = (i == 0) ? 0.0 : -450.25 + i * 9.371;
        const float64 z = (i == 0) ? 128.0 : 301.75 - i * 6.113;
        const float64 expected = waterTestDisplacement(reference, x, z)._y;
        IAUX_EXPECT_EQUAL(water.sampleHeight(x, z), expected);
        const iaVector3d displacement = water.sampleDisplacement(x, z);
        IAUX_EXPECT_EQUAL(displacement._x, 0.0);
        IAUX_EXPECT_EQUAL(displacement._y, expected);
        IAUX_EXPECT_EQUAL(displacement._z, 0.0);
        maxHeight = std::max(maxHeight, std::abs(expected));
    }
    IAUX_EXPECT_TRUE(maxHeight > 0.0);
}

IAUX_TEST(WaterOceanTests, WaterComponentSetChoppinessAfterInitUpdatesSimulation)
{
    iWaterTestGuard guard;
    iWaterComponent water;
    water.setResolution(32);
    water.setPatchSize(128.0);
    water.setChoppiness(0.0);
    water.sampleHeight(0.0, 0.0);

    auto &sim = *(water.*getWaterTestAccess(WaterTestSimulationTag()));
    IAUX_EXPECT_EQUAL(sim.getParameters()._choppiness, 0.0);

    water.setChoppiness(1.5);
    water.sampleDisplacement(0.0, 0.0);
    IAUX_EXPECT_EQUAL(sim.getParameters()._choppiness, 1.5);

    sim.update(2.1);
    float64 maxHorizontal = 0.0;
    for (int i = 0; i < 64; ++i)
    {
        const iaVector3d d = water.sampleDisplacement(i * 3.1, -i * 2.7);
        maxHorizontal = std::max(maxHorizontal, std::hypot(d._x, d._z));
    }
    IAUX_EXPECT_TRUE(maxHorizontal > 0.01);

    water.setChoppiness(0.0);
    water.sampleDisplacement(0.0, 0.0);
    IAUX_EXPECT_EQUAL(sim.getParameters()._choppiness, 0.0);

    sim.update(2.1);
    const iaVector3d flatChop = water.sampleDisplacement(12.3, -45.6);
    IAUX_EXPECT_EQUAL(flatChop._x, 0.0);
    IAUX_EXPECT_EQUAL(flatChop._z, 0.0);
}

#ifdef WATER_TEST_EGL
namespace
{
    struct WaterTestDiscMeshTag
    {
        typedef iMeshPtr igor::iWaterComponent::*type;
        friend type getWaterTestAccess(WaterTestDiscMeshTag);
    };

    template struct WaterTestAccess<WaterTestDiscMeshTag, &igor::iWaterComponent::_discMesh>;

    struct WaterTestMeshDirtyTag
    {
        typedef bool igor::iWaterComponent::*type;
        friend type getWaterTestAccess(WaterTestMeshDirtyTag);
    };

    template struct WaterTestAccess<WaterTestMeshDirtyTag, &igor::iWaterComponent::_meshDirty>;

    std::vector<iaVector3d> waterTestWorldVertices(iWaterComponent &water)
    {
        std::vector<iaVector3d> result;
        iMeshPtr mesh = water.*getWaterTestAccess(WaterTestDiscMeshTag());
        if (mesh == nullptr || !mesh->hasRawData())
        {
            return result;
        }

        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexDataSize = 0;
        uint32 vertexDataSize = 0;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);
        const uint32 stride = mesh->getLayout().getStride();
        const uint8 *vertices = static_cast<const uint8 *>(vertexData);
        const iaMatrixd &model = iRenderer::getInstance().getModelMatrix();
        for (uint32 offset = 0; stride != 0 && offset + stride <= vertexDataSize; offset += stride)
        {
            float32 position[3];
            std::memcpy(position, vertices + offset, sizeof(position));
            result.push_back(iaVector3d(model._pos._x + model._right._x * position[0] + model._top._x * position[1] + model._depth._x * position[2],
                                        model._pos._y + model._right._y * position[0] + model._top._y * position[1] + model._depth._y * position[2],
                                        model._pos._z + model._right._z * position[0] + model._top._z * position[1] + model._depth._z * position[2]));
        }
        return result;
    }

    iaMatrixd waterTestCamera(float64 x, float64 z, float64 yaw)
    {
        iaMatrixd camera;
        camera._pos.set(x, 5.0, z);
        camera._right.set(std::cos(yaw), 0.0, -std::sin(yaw));
        camera._depth.set(std::sin(yaw), 0.0, std::cos(yaw));
        return camera;
    }
}

IAUX_TEST(WaterOceanTests, WaterDiscOriginSnapsToHeightFieldTexels)
{
    WaterTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }

    iWaterTestGuard guard;
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    std::filesystem::path dataDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (!dataDir.empty() && !std::filesystem::exists(dataDir / "data" / "igor_resource_dictionary.json"))
    {
        if (dataDir == dataDir.parent_path())
        {
            dataDir.clear();
            break;
        }
        dataDir = dataDir.parent_path();
    }
    iResourceManager::getInstance().addSearchPath(iaString((dataDir / "data").string().c_str()));
    iResourceManager::getInstance().loadResourceDictionary("igor_resource_dictionary.json");

    iRenderer &renderer = iRenderer::getInstance();
    const iaMatrixd previousCamera = renderer.getCamMatrix();
    const iaMatrixd previousModel = renderer.getModelMatrix();

    iWaterComponent water;
    water.setRadialRings(8);
    water.setAngularSegments(16);

    iMeshPtr mesh = iOceanSimulation::buildRadialDiscMesh(water.getDiscRadius(), water.getRadialRings(), water.getAngularSegments(), water.getRadialExponent());
    mesh->setKeepRawData(true);
    water.*getWaterTestAccess(WaterTestDiscMeshTag()) = mesh;
    water.*getWaterTestAccess(WaterTestMeshDirtyTag()) = false;

    for (int configuration = 0; configuration < 2; ++configuration)
    {
        water.setResolution(configuration == 0 ? 32 : 16);
        water.setPatchSize(configuration == 0 ? 200.0 : 64.0);
        const float64 snap = water.getPatchSize() / water.getResolution();

        for (int cell = 0; cell < 3; ++cell)
        {
            const int cellX = cell == 0 ? 0 : (cell == 1 ? 7 : -11);
            const int cellZ = cell == 0 ? 0 : (cell == 1 ? -5 : 3);
            const float64 expectedX = cellX * snap;
            const float64 expectedZ = cellZ * snap;

            renderer.setViewMatrixFromCam(waterTestCamera(expectedX, expectedZ, 0.0));
            water.render(1.0, 2.0);
            const std::vector<iaVector3d> reference = waterTestWorldVertices(water);
            IAUX_EXPECT_EQUAL(reference.size(), static_cast<size_t>(1 + 8 * 16));

            const float64 offsets[][2] = {{-0.4, -0.3}, {0.1, 0.2}, {0.4, -0.45}, {-0.2, 0.45}, {0.0, 0.0}};
            int index = 0;
            for (const auto &offset : offsets)
            {
                const float64 cameraX = expectedX + offset[0] * snap;
                const float64 cameraZ = expectedZ + offset[1] * snap;
                renderer.setViewMatrixFromCam(waterTestCamera(cameraX, cameraZ, index * 0.7));
                ++index;
                water.render(1.0, 2.0);

                const iaMatrixd &model = renderer.getModelMatrix();
                IAUX_EXPECT_EQUAL(model._pos._x, expectedX);
                IAUX_EXPECT_EQUAL(model._pos._y, 2.0);
                IAUX_EXPECT_EQUAL(model._pos._z, expectedZ);
                IAUX_EXPECT_EQUAL(std::fmod(model._pos._x, snap), 0.0);
                IAUX_EXPECT_EQUAL(std::fmod(model._pos._z, snap), 0.0);

                IAUX_EXPECT_TRUE((water.*getWaterTestAccess(WaterTestDiscMeshTag())) == mesh);
                const std::vector<iaVector3d> current = waterTestWorldVertices(water);
                IAUX_EXPECT_EQUAL(current.size(), reference.size());
                bool identical = current.size() == reference.size();
                for (size_t i = 0; identical && i < current.size(); ++i)
                {
                    identical = current[i]._x == reference[i]._x && current[i]._y == reference[i]._y && current[i]._z == reference[i]._z;
                }
                IAUX_EXPECT_TRUE(identical);
            }
        }
    }

    renderer.setViewMatrixFromCam(previousCamera);
    renderer.setModelMatrix(previousModel);
}

IAUX_TEST(WaterOceanTests, SceneCopyCaptureBindingAndResize)
{
    WaterTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }

    iWaterTestGuard guard;
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    iRenderer &renderer = iRenderer::getInstance();
    const iRenderTargetID prevTarget = renderer.getRenderTarget();
    const iaRectanglei prevViewport = renderer.getViewport();
    const iaMatrixd prevCamera = renderer.getCamMatrix();
    const iaMatrixd prevModel = renderer.getModelMatrix();

    iMeshBuilder builder;
    builder.setJoinVertices(false);
    const uint32 v0 = builder.addVertex(iaVector3f(-10.0f, -10.0f, 0.0f));
    const uint32 v1 = builder.addVertex(iaVector3f(10.0f, -10.0f, 0.0f));
    const uint32 v2 = builder.addVertex(iaVector3f(10.0f, 10.0f, 0.0f));
    const uint32 v3 = builder.addVertex(iaVector3f(-10.0f, 10.0f, 0.0f));
    builder.addTriangle(v0, v1, v2);
    builder.addTriangle(v0, v2, v3);
    iMeshPtr quad = builder.createMesh();
    IAUX_EXPECT_TRUE(quad != nullptr);

    auto makeShader = [](const char *vs, const char *fs, int32 order, iRenderStateValue blend) -> iShaderPtr
    {
        iShaderProgramPtr prog = iShaderProgram::create();
        prog->addSource(vs, iShaderObjectType::Vertex);
        prog->addSource(fs, iShaderObjectType::Fragment);
        prog->compile();
        iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_SHADER},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
        iShaderPtr shader = iResourceManager::getInstance().loadResource<iShader>(params);
        shader->setShaderProgram(prog);
        shader->setOrder(order);
        shader->setRenderState(iRenderState::DepthTest, iRenderStateValue::On);
        shader->setRenderState(iRenderState::DepthMask, iRenderStateValue::On);
        shader->setRenderState(iRenderState::CullFace, iRenderStateValue::Off);
        shader->setRenderState(iRenderState::Blend, blend);
        return shader;
    };

    const char *basicVS =
        "#version 450\n"
        "layout(location = 0) in vec3 in_position;\n"
        "uniform mat4 igor_modelViewProjection;\n"
        "void main() { gl_Position = igor_modelViewProjection * vec4(in_position, 1.0); }\n";

    const char *opaqueFS =
        "#version 450\n"
        "layout(location = 0) out vec4 out_color;\n"
        "void main() { out_color = vec4(1.0, 0.0, 0.0, 1.0); }\n";

    const char *sceneCopyFS =
        "#version 450\n"
        "layout(location = 0) out vec4 out_color;\n"
        "uniform sampler2D igor_sceneColor;\n"
        "uniform sampler2D igor_sceneDepth;\n"
        "uniform vec4 igor_viewport;\n"
        "uniform vec2 igor_cameraClipPlanes;\n"
        "float linearize(float d, float n, float f) {\n"
        "    float z = d * 2.0 - 1.0;\n"
        "    return (2.0 * n * f) / (f + n - z * (f - n));\n"
        "}\n"
        "void main() {\n"
        "    vec2 uv = (gl_FragCoord.xy - igor_viewport.xy) / igor_viewport.zw;\n"
        "    vec3 bg = texture(igor_sceneColor, uv).rgb;\n"
        "    float sceneZ = linearize(texture(igor_sceneDepth, uv).r, igor_cameraClipPlanes.x, igor_cameraClipPlanes.y);\n"
        "    float selfZ = linearize(gl_FragCoord.z, igor_cameraClipPlanes.x, igor_cameraClipPlanes.y);\n"
        "    float diff = clamp((sceneZ - selfZ) / 10.0, 0.0, 1.0);\n"
        "    out_color = vec4(bg.r, diff, 0.5, 1.0);\n"
        "}\n";

    iShaderPtr opaqueShader = makeShader(basicVS, opaqueFS, iShader::RENDER_ORDER_DEFAULT, iRenderStateValue::Off);
    iShaderPtr sceneCopyShader = makeShader(basicVS, sceneCopyFS, iShader::RENDER_ORDER_TRANSPARENT, iRenderStateValue::On);

    IAUX_EXPECT_TRUE(!opaqueShader->needsSceneCopy());
    IAUX_EXPECT_TRUE(sceneCopyShader->hasSceneColor());
    IAUX_EXPECT_TRUE(sceneCopyShader->hasSceneDepth());
    IAUX_EXPECT_TRUE(sceneCopyShader->needsSceneCopy());
    IAUX_EXPECT_TRUE(sceneCopyShader->hasViewport());
    IAUX_EXPECT_TRUE(sceneCopyShader->hasCameraClipPlanes());
    IAUX_EXPECT_TRUE(opaqueShader->getOrder() < sceneCopyShader->getOrder());

    const iRenderTargetID rt = renderer.createRenderTarget(64, 64, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
    IAUX_EXPECT_TRUE(rt != DEFAULT_RENDER_TARGET);
    renderer.setRenderTarget(rt);
    renderer.setViewport(0, 0, 1, 1);
    renderer.setViewport(0, 0, 64, 64);
    renderer.clearColorBuffer(iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
    renderer.clearDepthBuffer(1.0f);
    renderer.setPerspective(60.0, 0.5, 100.0);
    renderer.setViewMatrixFromCam(iaMatrixd());

    iaMatrixd backModel;
    backModel.translate(0.0, 0.0, -5.0);
    renderer.setModelMatrix(backModel);
    renderer.setShader(opaqueShader);
    renderer.drawMesh(quad, nullptr);
    IAUX_EXPECT_TRUE(!renderer.hasValidSceneCopy());

    iaMatrixd frontModel;
    frontModel.translate(0.0, 0.0, -2.0);
    renderer.setModelMatrix(frontModel);
    renderer.setShader(sceneCopyShader);
    renderer.drawMesh(quad, nullptr);
    IAUX_EXPECT_TRUE(renderer.hasValidSceneCopy());
    IAUX_EXPECT_TRUE(renderer.getSceneColorTextureID() != 0);
    IAUX_EXPECT_TRUE(renderer.getSceneDepthTextureID() != 0);
    IAUX_EXPECT_EQUAL(renderer.getSceneCopySize()._x, 64);
    IAUX_EXPECT_EQUAL(renderer.getSceneCopySize()._y, 64);

    uint8 pixel[4] = {0, 0, 0, 0};
    renderer.readPixels(32, 32, 1, 1, iColorFormat::RGBA, pixel);
    IAUX_EXPECT_TRUE(pixel[0] >= 250);
    IAUX_EXPECT_TRUE(pixel[1] >= 70 && pixel[1] <= 84);
    IAUX_EXPECT_TRUE(pixel[2] >= 120 && pixel[2] <= 135);

    const iRenderTargetID rt2 = renderer.createRenderTarget(96, 48, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
    renderer.setRenderTarget(rt2);
    renderer.setViewport(0, 0, 96, 48);
    IAUX_EXPECT_TRUE(!renderer.hasValidSceneCopy());
    renderer.clearColorBuffer(iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
    renderer.clearDepthBuffer(1.0f);
    renderer.setPerspective(60.0, 0.5, 100.0);
    renderer.setModelMatrix(frontModel);
    renderer.setShader(sceneCopyShader);
    renderer.drawMesh(quad, nullptr);
    IAUX_EXPECT_TRUE(renderer.hasValidSceneCopy());
    IAUX_EXPECT_EQUAL(renderer.getSceneCopySize()._x, 96);
    IAUX_EXPECT_EQUAL(renderer.getSceneCopySize()._y, 48);

    renderer.releaseSceneCopy();
    renderer.setRenderTarget(prevTarget);
    renderer.destroyRenderTarget(rt);
    renderer.destroyRenderTarget(rt2);
    renderer.setViewport(prevViewport);
    renderer.setViewMatrixFromCam(prevCamera);
    renderer.setModelMatrix(prevModel);
}

IAUX_TEST(WaterOceanTests, DepthAwareWaterPixelShading)
{
    WaterTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }

    iWaterTestGuard guard;
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    std::filesystem::path dataDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (!dataDir.empty() && !std::filesystem::exists(dataDir / "data" / "igor_resource_dictionary.json"))
    {
        if (dataDir == dataDir.parent_path())
        {
            dataDir.clear();
            break;
        }
        dataDir = dataDir.parent_path();
    }
    iResourceManager::getInstance().addSearchPath(iaString((dataDir / "data").string().c_str()));
    iResourceManager::getInstance().loadResourceDictionary("igor_resource_dictionary.json");

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    iRenderer &renderer = iRenderer::getInstance();
    const iRenderTargetID prevTarget = renderer.getRenderTarget();
    const iaRectanglei prevViewport = renderer.getViewport();
    const iaMatrixd prevCamera = renderer.getCamMatrix();
    const iaMatrixd prevModel = renderer.getModelMatrix();

    auto buildXZQuad = [](float32 minX, float32 maxX, float32 minZ, float32 maxZ) -> iMeshPtr
    {
        iMeshBuilder builder;
        builder.setJoinVertices(false);
        const uint32 v0 = builder.addVertex(iaVector3f(minX, 0.0f, minZ));
        const uint32 v1 = builder.addVertex(iaVector3f(maxX, 0.0f, minZ));
        const uint32 v2 = builder.addVertex(iaVector3f(maxX, 0.0f, maxZ));
        const uint32 v3 = builder.addVertex(iaVector3f(minX, 0.0f, maxZ));
        builder.addTriangle(v0, v1, v2);
        builder.addTriangle(v0, v2, v3);
        return builder.createMesh();
    };

    iMeshPtr fullQuad = buildXZQuad(-50.0f, 50.0f, -50.0f, 50.0f);
    iMeshPtr rightHalfQuad = buildXZQuad(0.2f, 50.0f, -50.0f, 50.0f);

    const char *solidVS =
        "#version 450\n"
        "layout(location = 0) in vec3 in_position;\n"
        "uniform mat4 igor_modelViewProjection;\n"
        "void main() { gl_Position = igor_modelViewProjection * vec4(in_position, 1.0); }\n";

    const char *solidFS =
        "#version 450\n"
        "layout(location = 0) out vec4 out_color;\n"
        "uniform vec4 igor_solidColor;\n"
        "void main() { out_color = igor_solidColor; }\n";

    iShaderProgramPtr solidProg = iShaderProgram::create();
    solidProg->addSource(solidVS, iShaderObjectType::Vertex);
    solidProg->addSource(solidFS, iShaderObjectType::Fragment);
    solidProg->compile();
    iParameters shaderParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_SHADER},
                              {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iShaderPtr solidShader = iResourceManager::getInstance().loadResource<iShader>(shaderParams);
    solidShader->setShaderProgram(solidProg);
    solidShader->setRenderState(iRenderState::DepthTest, iRenderStateValue::On);
    solidShader->setRenderState(iRenderState::DepthMask, iRenderStateValue::On);
    solidShader->setRenderState(iRenderState::CullFace, iRenderStateValue::Off);
    solidShader->setRenderState(iRenderState::Blend, iRenderStateValue::Off);

    const iRenderTargetID rt = renderer.createRenderTarget(64, 64, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
    renderer.setRenderTarget(rt);
    renderer.setViewport(0, 0, 1, 1);
    renderer.setViewport(0, 0, 64, 64);
    renderer.setPerspective(60.0, 0.5, 200.0);

    iaMatrixd topDownCam;
    topDownCam._pos.set(0.0, 10.0, 0.0);
    topDownCam._right.set(1.0, 0.0, 0.0);
    topDownCam._top.set(0.0, 0.0, -1.0);
    topDownCam._depth.set(0.0, 1.0, 0.0);
    renderer.setViewMatrixFromCam(topDownCam);
    renderer.setDirectionalLight(0, iaVector3d(0.6, 0.8, 0.0));
    renderer.setLightAmbient(0, iaColor3f(0.4f, 0.4f, 0.4f));
    renderer.setLightDiffuse(0, iaColor3f(0.8f, 0.8f, 0.8f));
    renderer.setLightSpecular(0, iaColor3f(0.5f, 0.5f, 0.5f));
    iShaderPtr freshWaterShader = iResourceManager::getInstance().loadResource<iShader>(shaderParams);
    IAUX_EXPECT_TRUE(iShaderIO::read(iaString((dataDir / "data" / "shaders" / "ocean_water.shader").string().c_str()), freshWaterShader));
    IAUX_EXPECT_TRUE(freshWaterShader->isValid());
    IAUX_EXPECT_TRUE(freshWaterShader->hasSceneColor());
    IAUX_EXPECT_TRUE(freshWaterShader->hasSceneDepth());
    IAUX_EXPECT_EQUAL(freshWaterShader->getOrder(), iShader::RENDER_ORDER_TRANSPARENT);
    IAUX_EXPECT_EQUAL(freshWaterShader->getRenderState(iRenderState::Blend), iRenderStateValue::On);
    iParameters waterMatParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                                {IGOR_RESOURCE_PARAM_GENERATE, true},
                                {IGOR_RESOURCE_PARAM_SHADER, freshWaterShader}});
    iMaterialPtr freshWaterMat = iResourceManager::getInstance().loadResource<iMaterial>(waterMatParams);

    iWaterComponent water;
    water.*getWaterTestAccess(WaterTestMaterialTag()) = freshWaterMat;
    water.setResolution(32);
    water.setDiscRadius(100.0);
    water.setRadialRings(8);
    water.setAngularSegments(16);
    water.setAmplitudeScale(0.0);
    water.setShoreFoamWidth(0.0);
    water.setOpacityAbsorptionDistance(6.0);
    water.setColorAbsorptionDistance(12.0);
    water.setRefractionStrength(0.0);

    auto renderWithFloor = [&](float64 floorY, const iaColor4f &floorColor, uint8 outPixel[4])
    {
        renderer.clearColorBuffer(iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
        renderer.clearDepthBuffer(1.0f);
        iaMatrixd floorModel;
        floorModel.translate(0.0, floorY, 0.0);
        renderer.setModelMatrix(floorModel);
        renderer.setColor(floorColor);
        renderer.setShader(solidShader);
        renderer.drawMesh(fullQuad, nullptr);
        water.render(1.0, 0.0);
        renderer.readPixels(32, 32, 1, 1, iColorFormat::RGBA, outPixel);
    };

    uint8 shallowPix[4] = {0, 0, 0, 0};
    uint8 deepPix[4] = {0, 0, 0, 0};
    renderWithFloor(-1.0, iaColor4f(1.0f, 0.7f, 0.1f, 1.0f), shallowPix);
    renderWithFloor(-40.0, iaColor4f(1.0f, 0.7f, 0.1f, 1.0f), deepPix);
    uint8 shallowDarkPix[4] = {0, 0, 0, 0};
    uint8 shallowBrightPix[4] = {0, 0, 0, 0};
    uint8 deepDarkPix[4] = {0, 0, 0, 0};
    uint8 deepBrightPix[4] = {0, 0, 0, 0};
    renderWithFloor(-1.0, iaColor4f(0.0f, 0.0f, 0.0f, 1.0f), shallowDarkPix);
    renderWithFloor(-1.0, iaColor4f(1.0f, 1.0f, 1.0f, 1.0f), shallowBrightPix);
    renderWithFloor(-40.0, iaColor4f(0.0f, 0.0f, 0.0f, 1.0f), deepDarkPix);
    renderWithFloor(-40.0, iaColor4f(1.0f, 1.0f, 1.0f, 1.0f), deepBrightPix);
    IAUX_EXPECT_TRUE(shallowBrightPix[1] > shallowDarkPix[1] + 120);
    IAUX_EXPECT_TRUE(deepBrightPix[1] < deepDarkPix[1] + 10);
    IAUX_EXPECT_TRUE(shallowPix[1] > deepPix[1] + 60);
    IAUX_EXPECT_TRUE(deepPix[2] > deepPix[0]);

    uint8 noFoamPix[4] = {0, 0, 0, 0};
    uint8 foamPix[4] = {0, 0, 0, 0};
    water.setShoreFoamWidth(0.0);
    renderWithFloor(-0.15, iaColor4f(0.1f, 0.1f, 0.1f, 1.0f), noFoamPix);
    water.setShoreFoamWidth(2.0);
    renderWithFloor(-0.15, iaColor4f(0.1f, 0.1f, 0.1f, 1.0f), foamPix);
    IAUX_EXPECT_TRUE(foamPix[0] > noFoamPix[0] + 60);
    IAUX_EXPECT_TRUE(foamPix[1] > noFoamPix[1] + 60);
    IAUX_EXPECT_TRUE(foamPix[2] > noFoamPix[2] + 60);

    water.setAmplitudeScale(1.0);
    water.setShoreFoamWidth(0.0);
    water.setRefractionStrength(0.15);
    renderer.clearColorBuffer(iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
    renderer.clearDepthBuffer(1.0f);
    iaMatrixd floorModel;
    floorModel.translate(0.0, -2.0, 0.0);
    renderer.setModelMatrix(floorModel);
    renderer.setColor(iaColor4f(0.05f, 0.55f, 0.15f, 1.0f));
    renderer.setShader(solidShader);
    renderer.drawMesh(fullQuad, nullptr);
    iaMatrixd aboveModel;
    aboveModel.translate(0.0, 2.0, 0.0);
    renderer.setModelMatrix(aboveModel);
    renderer.setColor(iaColor4f(1.0f, 0.0f, 1.0f, 1.0f));
    renderer.drawMesh(rightHalfQuad, nullptr);
    uint8 beforeLeft[4] = {0, 0, 0, 0};
    uint8 beforeRight[4] = {0, 0, 0, 0};
    renderer.readPixels(28, 32, 1, 1, iColorFormat::RGBA, beforeLeft);
    renderer.readPixels(36, 32, 1, 1, iColorFormat::RGBA, beforeRight);
    const int32 waterSideX = (beforeLeft[0] < beforeRight[0]) ? 28 : 36;
    water.render(1.5, 0.0);
    uint8 nearPillarPix[4] = {0, 0, 0, 0};
    renderer.readPixels(waterSideX, 32, 1, 1, iColorFormat::RGBA, nearPillarPix);
    IAUX_EXPECT_TRUE(nearPillarPix[0] < 160);

    renderer.releaseSceneCopy();
    renderer.setRenderTarget(prevTarget);
    renderer.destroyRenderTarget(rt);
    renderer.setViewport(prevViewport);
    renderer.setViewMatrixFromCam(prevCamera);
    renderer.setModelMatrix(prevModel);
}
#endif

#ifdef WATER_TEST_EGL
namespace
{
    struct WaterShadingFixture
    {
        static constexpr int32 SIZE = 64;
        WaterTestGPU gpu;
        iWaterTestGuard guard;
        iRenderer *renderer = nullptr;
        iRenderTargetID previousTarget{};
        iaRectanglei previousViewport{};
        iaMatrixd previousCamera;
        iaMatrixd previousModel;
        iRenderTargetID target{};
        iMeshPtr flatFloor;
        iMeshPtr beachFloor;
        iShaderPtr floorShader;
        iWaterComponent water;
        bool waterShaderLoaded = false;

        explicit WaterShadingFixture(bool fileBackedShaders = false)
        {
            if (!gpu._available)
            {
                return;
            }
            if (!iRenderer::isInstantiated())
            {
                iRenderer::createInstance();
            }
            std::filesystem::path dataDir = std::filesystem::canonical("/proc/self/exe").parent_path();
            while (!dataDir.empty() && !std::filesystem::exists(dataDir / "data" / "igor_resource_dictionary.json"))
            {
                if (dataDir == dataDir.parent_path())
                {
                    dataDir.clear();
                    break;
                }
                dataDir = dataDir.parent_path();
            }
            iResourceManager::getInstance().addSearchPath(iaString((dataDir / "data").string().c_str()));
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            renderer = &iRenderer::getInstance();
            previousTarget = renderer->getRenderTarget();
            previousViewport = renderer->getViewport();
            previousCamera = renderer->getCamMatrix();
            previousModel = renderer->getModelMatrix();

            auto buildFloor = [](float32 slope) -> iMeshPtr
            {
                iMeshBuilder builder;
                builder.setJoinVertices(false);
                const float32 s = 300.0f;
                const uint32 v0 = builder.addVertex(iaVector3f(-s, slope * s, -s));
                const uint32 v1 = builder.addVertex(iaVector3f(s, -slope * s, -s));
                const uint32 v2 = builder.addVertex(iaVector3f(s, -slope * s, s));
                const uint32 v3 = builder.addVertex(iaVector3f(-s, slope * s, s));
                builder.addTriangle(v0, v1, v2);
                builder.addTriangle(v0, v2, v3);
                return builder.createMesh();
            };
            flatFloor = buildFloor(0.0f);
            beachFloor = buildFloor(0.1f);

            const char *vs =
                "#version 450\n"
                "layout(location = 0) in vec3 in_position;\n"
                "uniform mat4 igor_modelViewProjection;\n"
                "void main() { gl_Position = igor_modelViewProjection * vec4(in_position, 1.0); }\n";
            const char *fs =
                "#version 450\n"
                "layout(location = 0) out vec4 out_color;\n"
                "uniform vec4 igor_solidColor;\n"
                "void main() { out_color = igor_solidColor; }\n";
            iShaderProgramPtr program = iShaderProgram::create();
            program->addSource(vs, iShaderObjectType::Vertex);
            program->addSource(fs, iShaderObjectType::Fragment);
            program->compile();
            iParameters shaderParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_SHADER},
                                      {IGOR_RESOURCE_PARAM_GENERATE, true}});
            iParameters floorShaderParams = shaderParams;
            if (fileBackedShaders)
            {
                floorShaderParams.setParameter(IGOR_RESOURCE_PARAM_SOURCE, iaString((dataDir / "data" / "shaders" / "default.shader").string().c_str()));
                shaderParams.setParameter(IGOR_RESOURCE_PARAM_SOURCE, iaString((dataDir / "data" / "shaders" / "ocean_water.shader").string().c_str()));
            }
            floorShader = iResourceManager::getInstance().loadResource<iShader>(floorShaderParams);
            floorShader->setShaderProgram(program);
            floorShader->setRenderState(iRenderState::DepthTest, iRenderStateValue::On);
            floorShader->setRenderState(iRenderState::DepthMask, iRenderStateValue::On);
            floorShader->setRenderState(iRenderState::CullFace, iRenderStateValue::Off);
            floorShader->setRenderState(iRenderState::Blend, iRenderStateValue::Off);

            iShaderPtr waterShader = iResourceManager::getInstance().loadResource<iShader>(shaderParams);
            waterShaderLoaded = iShaderIO::read(iaString((dataDir / "data" / "shaders" / "ocean_water.shader").string().c_str()), waterShader) && waterShader->isValid();
            iParameters materialParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                                        {IGOR_RESOURCE_PARAM_GENERATE, true},
                                        {IGOR_RESOURCE_PARAM_SHADER, waterShader}});
            water.*getWaterTestAccess(WaterTestMaterialTag()) = iResourceManager::getInstance().loadResource<iMaterial>(materialParams);

            water.setResolution(32);
            water.setDiscRadius(300.0);
            water.setRadialRings(16);
            water.setAngularSegments(32);
            water.setAmplitudeScale(0.0);
            water.setColorAbsorptionDistance(20.0);
            water.setOpacityAbsorptionDistance(16.0);
            water.setShoreFoamWidth(0.0);
            water.setRefractionStrength(0.0);
            water.setShallowColor(iaColor3f(0.16f, 0.72f, 0.66f));
            water.setDeepColor(iaColor3f(0.04f, 0.30f, 0.38f));

            target = renderer->createRenderTarget(SIZE, SIZE, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
            renderer->setRenderTarget(target);
            renderer->setViewport(0, 0, 1, 1);
            renderer->setViewport(0, 0, SIZE, SIZE);
            renderer->setPerspective(60.0, 0.5, 1000.0);
            renderer->setDirectionalLight(0, iaVector3d(0.6, 0.8, 0.0));
            renderer->setLightAmbient(0, iaColor3f(0.4f, 0.4f, 0.4f));
            renderer->setLightDiffuse(0, iaColor3f(0.8f, 0.8f, 0.8f));
            renderer->setLightSpecular(0, iaColor3f(0.0f, 0.0f, 0.0f));
            setCamera(20.0, 90.0, 0.0);
        }

        ~WaterShadingFixture()
        {
            if (renderer != nullptr)
            {
                renderer->releaseSceneCopy();
                renderer->setRenderTarget(previousTarget);
                renderer->destroyRenderTarget(target);
                renderer->setViewport(previousViewport);
                renderer->setViewMatrixFromCam(previousCamera);
                renderer->setModelMatrix(previousModel);
            }
        }

        void setCamera(float64 height, float64 angleDegrees, float64 waterHeight)
        {
            const float64 angle = angleDegrees * 3.14159265358979323846 / 180.0;
            const float64 distance = height / std::sin(angle);
            iaMatrixd camera;
            camera._right.set(1.0, 0.0, 0.0);
            camera._top.set(0.0, std::cos(angle), -std::sin(angle));
            camera._depth.set(0.0, std::sin(angle), std::cos(angle));
            camera._pos.set(0.0, waterHeight + height, distance * std::cos(angle));
            renderer->setViewMatrixFromCam(camera);
        }

        void drawFloor(float64 depth, const iaColor4f &color, float64 waterHeight = 0.0, bool beach = false)
        {
            renderer->clearColorBuffer(color);
            renderer->clearDepthBuffer(1.0f);
            iaMatrixd model;
            model.translate(0.0, waterHeight - depth, 0.0);
            renderer->setModelMatrix(model);
            renderer->setColor(color);
            renderer->setShader(floorShader);
            renderer->drawMesh(beach ? beachFloor : flatFloor, nullptr);
        }

        std::vector<uint8> read()
        {
            std::vector<uint8> pixels(SIZE * SIZE * 4, 0);
            renderer->readPixels(0, 0, SIZE, SIZE, iColorFormat::RGBA, pixels.data());
            return pixels;
        }

        std::vector<uint8> center(float64 depth, const iaColor4f &color, float64 waterHeight = 0.0)
        {
            drawFloor(depth, color, waterHeight);
            water.render(1.0, waterHeight);
            std::vector<uint8> pixel(4, 0);
            renderer->readPixels(31, 31, 1, 1, iColorFormat::RGBA, pixel.data());
            return pixel;
        }
    };
}
#endif

#ifdef WATER_TEST_EGL
IAUX_TEST(WaterOceanTests, GrazingWaterKeepsVerticalShallowsTransparent)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f dark(0.0f, 0.0f, 0.0f, 1.0f);
    const iaColor4f bright(1.0f, 1.0f, 1.0f, 1.0f);
    for (const float64 waterHeight : {0.0, 3.0})
    {
        for (const float64 angle : {90.0, 10.0})
        {
            f.setCamera(angle > 80.0 ? 20.0 : 2.0, angle, waterHeight);
            const auto a = f.center(3.0, dark, waterHeight);
            const auto b = f.center(3.0, bright, waterHeight);
            const auto c = f.center(40.0, dark, waterHeight);
            const auto d = f.center(40.0, bright, waterHeight);
            const int32 shallowDifference = int32(b[1]) - int32(a[1]);
            const int32 deepDifference = int32(d[1]) - int32(c[1]);
            IAUX_EXPECT_TRUE(shallowDifference > 110);
            IAUX_EXPECT_TRUE(shallowDifference > deepDifference + 50);
        }
    }
}

IAUX_TEST(WaterOceanTests, BeachContactHasNoPaleRim)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f floorColor(0.12f, 0.10f, 0.08f, 1.0f);
    for (const float64 angle : {90.0, 15.0})
    {
        f.setCamera(angle > 80.0 ? 10.0 : 3.0, angle, 0.0);
        for (const float64 foam : {0.0, 0.85, 1.5})
        {
            f.water.setShoreFoamWidth(foam);
            for (const float64 depth : {0.002, 0.005, 0.01, 0.02, 0.04, 0.08, 0.15, 0.3})
            {
                const auto p = f.center(depth, floorColor);
                if (depth <= 0.005)
                {
                    IAUX_EXPECT_TRUE(p[0] < 60 && p[1] < 60 && p[2] < 60);
                }
            }
        }
    }

    f.setCamera(20.0, 90.0, 0.0);
    f.water.setAmplitudeScale(0.0);
    f.water.setShoreFoamWidth(0.85);
    f.water.setRefractionStrength(0.018);
    f.drawFloor(0.0, floorColor, 0.0, true);
    const auto before = f.read();
    float floorDepth[WaterShadingFixture::SIZE] = {0};
    glReadPixels(0, 32, WaterShadingFixture::SIZE, 1, GL_DEPTH_COMPONENT, GL_FLOAT, floorDepth);
    f.water.render(1.0, 0.0);
    const auto after = f.read();
    int32 contactPixels = 0;
    int32 foamPixels = 0;
    for (int32 x = 0; x < WaterShadingFixture::SIZE; ++x)
    {
        const int32 i = (32 * WaterShadingFixture::SIZE + x) * 4;
        const float64 nearPlane = 0.5;
        const float64 farPlane = 1000.0;
        const float64 z = floorDepth[x] * 2.0 - 1.0;
        const float64 depth = (2.0 * nearPlane * farPlane) / (farPlane + nearPlane - z * (farPlane - nearPlane)) - 20.0;
        if (depth < 0.04)
        {
            contactPixels++;
            for (int32 c = 0; c < 3; ++c)
            {
                IAUX_EXPECT_TRUE(std::abs(int32(after[i + c]) - int32(before[i + c])) < 25);
            }
        }
        else if (depth > 0.1 && depth < 0.6 && after[i] > before[i] + 60)
        {
            foamPixels++;
        }
    }
    IAUX_EXPECT_TRUE(contactPixels > 30);
    IAUX_EXPECT_TRUE(foamPixels > 5);
}
IAUX_TEST(WaterOceanTests, ShallowWaterOverSandReadsTurquoise)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f sand(0.82f, 0.74f, 0.55f, 1.0f);
    f.water.setShoreFoamWidth(0.85);
    f.water.setRefractionStrength(0.018);
    f.setCamera(20.0, 90.0, 0.0);
    for (const float64 depth : {1.0, 1.5, 2.0, 3.0})
    {
        const auto p = f.center(depth, sand);
        if (depth >= 1.0 && depth <= 3.0)
        {
            IAUX_EXPECT_TRUE(int32(p[1]) > int32(p[0]) + 40);
            IAUX_EXPECT_TRUE(int32(p[2]) > int32(p[0]) + 30);
            IAUX_EXPECT_TRUE(p[1] > 110);
        }
    }
    IAUX_EXPECT_TRUE(f.renderer->hasValidSceneCopy());
}
#endif

#ifdef WATER_TEST_EGL
IAUX_TEST(WaterOceanTests, WaterDepthBlendAndFresnelChangeShading)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f dark(0.0f, 0.0f, 0.0f, 1.0f);
    const iaColor4f bright(1.0f, 1.0f, 1.0f, 1.0f);
    f.setCamera(2.0, 10.0, 0.0);
    auto transparency = [&]() -> int32
    {
        const auto a = f.center(3.0, dark);
        const auto b = f.center(3.0, bright);
        return int32(b[1]) - int32(a[1]);
    };

    f.water.setDepthVerticalBlend(1.0);
    const int32 vertical = transparency();
    f.water.setDepthVerticalBlend(0.5);
    const int32 mixed = transparency();
    f.water.setDepthVerticalBlend(0.0);
    const int32 ray = transparency();
    IAUX_EXPECT_TRUE(vertical > mixed + 10);
    IAUX_EXPECT_TRUE(mixed > ray + 10);

    f.water.setDepthVerticalBlend(1.0);
    const int32 defaultFresnel = transparency();
    f.water.setFresnelBias(0.02);
    f.water.setFresnelPower(5.0);
    IAUX_EXPECT_EQUAL(transparency(), defaultFresnel);
    f.water.setFresnelPower(15.0);
    const int32 highPower = transparency();
    IAUX_EXPECT_TRUE(highPower > defaultFresnel + 20);
    f.water.setFresnelBias(1.0);
    IAUX_EXPECT_TRUE(transparency() < defaultFresnel / 2);

    f.water.setFresnelBias(0.02);
    f.water.setFresnelPower(5.0);
    f.renderer->setViewport(8, 8, 48, 48);
    f.drawFloor(3.0, dark);
    f.water.render(1.0, 0.0);
    uint8 offsetDark[4] = {0, 0, 0, 0};
    uint8 offsetBright[4] = {0, 0, 0, 0};
    f.renderer->readPixels(31, 31, 1, 1, iColorFormat::RGBA, offsetDark);
    f.drawFloor(3.0, bright);
    f.water.render(1.0, 0.0);
    f.renderer->readPixels(31, 31, 1, 1, iColorFormat::RGBA, offsetBright);
    IAUX_EXPECT_TRUE(std::abs((int32(offsetBright[1]) - int32(offsetDark[1])) - vertical) <= 8);
    f.renderer->releaseSceneCopy();

    f.renderer->clearColorBuffer(dark);
    f.renderer->clearDepthBuffer(1.0f);
    f.renderer->setModelMatrix(iaMatrixd());
    f.renderer->setColor(dark);
    f.renderer->setShader(f.floorShader);
    f.renderer->drawMesh(f.flatFloor, nullptr);
    IAUX_EXPECT_TRUE(!f.renderer->hasValidSceneCopy());
}
#endif

IAUX_TEST(WaterOceanTests, UnderwaterFogDistanceValidationAndCopy)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("water_underwater_params_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    IAUX_EXPECT_NEAR(water->getUnderwaterFogDistance(), 40.0, 1e-9);

    const uint16 version = water->getVersion();
    const float64 nan = std::numeric_limits<float64>::quiet_NaN();
    const float64 inf = std::numeric_limits<float64>::infinity();
    water->setUnderwaterFogDistance(nan);
    water->setUnderwaterFogDistance(inf);
    IAUX_EXPECT_EQUAL(water->getVersion(), version);

    water->setUnderwaterFogDistance(-1.0);
    IAUX_EXPECT_NEAR(water->getUnderwaterFogDistance(), 0.01, 1e-9);

    water->setUnderwaterFogDistance(25.0);
    iEntityPtr copied = scene->createEntity(entity, false);
    auto copiedWater = copied->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(copiedWater != nullptr && copiedWater != water);
    if (copiedWater != nullptr)
    {
        IAUX_EXPECT_NEAR(copiedWater->getUnderwaterFogDistance(), 25.0, 1e-9);
    }
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(WaterOceanTests, UnderwaterFogDistancePrefabRoundTripAndDefaults)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_underwater_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setUnderwaterFogDistance(25.0);
    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water_underwater.prefab");
    {
        std::ofstream out("/tmp/igor_test_water_underwater.prefab");
        out << iaString::toStdString(iPrefabIO::serializeScene(scene));
    }
    iEntitySystemModule::getInstance().destroyScene(scene);

    json data = iJsonUtil::parse(tmpPath);
    bool found = false;
    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            if (componentJson.contains("underwaterFogDistance"))
            {
                found = true;
            }
        }
    }
    IAUX_EXPECT_TRUE(found);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));
    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);
    if (loadedScene != nullptr)
    {
        iEntityPtr loadedEntity = loadedScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(loadedEntity != nullptr);
        if (loadedEntity != nullptr)
        {
            auto loadedWater = loadedEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(loadedWater != nullptr);
            if (loadedWater != nullptr)
            {
                IAUX_EXPECT_NEAR(loadedWater->getUnderwaterFogDistance(), 25.0, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(loadedScene);
    }

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            componentJson.erase("underwaterFogDistance");
        }
    }
    const iaString legacyPath("/tmp/igor_test_water_underwater_legacy.prefab");
    {
        std::ofstream out("/tmp/igor_test_water_underwater_legacy.prefab");
        out << data.dump(2);
    }

    iPrefabPtr legacyPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(legacyPath, legacyPrefab));
    iEntityScenePtr legacyScene = iEntitySystemModule::getInstance().getScene(legacyPrefab->getSceneID());
    IAUX_EXPECT_TRUE(legacyScene != nullptr);
    if (legacyScene != nullptr)
    {
        iEntityPtr legacyEntity = legacyScene->getEntity(entityID);
        IAUX_EXPECT_TRUE(legacyEntity != nullptr);
        if (legacyEntity != nullptr)
        {
            auto legacyWater = legacyEntity->getComponent<iWaterComponent>();
            IAUX_EXPECT_TRUE(legacyWater != nullptr);
            if (legacyWater != nullptr)
            {
                IAUX_EXPECT_NEAR(legacyWater->getUnderwaterFogDistance(), 40.0, 1e-9);
            }
        }
        iEntitySystemModule::getInstance().destroyScene(legacyScene);
    }

    std::filesystem::remove("/tmp/igor_test_water_underwater.prefab");
    std::filesystem::remove("/tmp/igor_test_water_underwater_legacy.prefab");
}

#ifdef WATER_TEST_EGL
namespace
{
    struct UnderwaterFixture
    {
        static constexpr int32 SIZE = 64;
        WaterShadingFixture base;
        iMeshPtr wall;

        UnderwaterFixture()
            : base(true)
        {
            if (!base.gpu._available)
            {
                return;
            }
            iMeshBuilder builder;
            builder.setJoinVertices(false);
            const float32 s = 400.0f;
            const uint32 v0 = builder.addVertex(iaVector3f(-s, -s, 0.0f));
            const uint32 v1 = builder.addVertex(iaVector3f(s, -s, 0.0f));
            const uint32 v2 = builder.addVertex(iaVector3f(s, s, 0.0f));
            const uint32 v3 = builder.addVertex(iaVector3f(-s, s, 0.0f));
            builder.addTriangle(v0, v1, v2);
            builder.addTriangle(v0, v2, v3);
            wall = builder.createMesh();
        }

        void setCamera(const iaVector3d &position, const iaVector3d &depth, const iaVector3d &top)
        {
            iaMatrixd camera;
            camera._depth = depth;
            camera._top = top;
            camera._right = top % depth;
            camera._pos = position;
            base.renderer->setViewMatrixFromCam(camera);
        }

        void lookDown(float64 cameraY)
        {
            setCamera(iaVector3d(0.0, cameraY, 0.0), iaVector3d(0.0, 1.0, 0.0), iaVector3d(0.0, 0.0, -1.0));
        }

        void lookUp(float64 cameraY)
        {
            setCamera(iaVector3d(0.0, cameraY, 0.0), iaVector3d(0.0, -1.0, 0.0), iaVector3d(0.0, 0.0, 1.0));
        }

        void lookForward(float64 cameraY)
        {
            setCamera(iaVector3d(0.0, cameraY, 0.0), iaVector3d(0.0, 0.0, 1.0), iaVector3d(0.0, 1.0, 0.0));
        }

        void clear(const iaColor4f &color)
        {
            base.renderer->clearColorBuffer(color);
            base.renderer->clearDepthBuffer(1.0f);
        }

        void drawWall(float64 z, const iaColor4f &color)
        {
            iaMatrixd model;
            model.translate(0.0, 0.0, z);
            base.renderer->setModelMatrix(model);
            base.renderer->setColor(color);
            base.renderer->setShader(base.floorShader);
            base.renderer->drawMesh(wall, nullptr);
        }

        void drawFloor(float64 y, const iaColor4f &color)
        {
            iaMatrixd model;
            model.translate(0.0, y, 0.0);
            base.renderer->setModelMatrix(model);
            base.renderer->setColor(color);
            base.renderer->setShader(base.floorShader);
            base.renderer->drawMesh(base.flatFloor, nullptr);
        }

        std::vector<uint8> pixel(int32 x = 31, int32 y = 31)
        {
            std::vector<uint8> result(4, 0);
            base.renderer->readPixels(x, y, 1, 1, iColorFormat::RGBA, result.data());
            return result;
        }
    };

    static int32 channelSum(const std::vector<uint8> &pixel)
    {
        return int32(pixel[0]) + int32(pixel[1]) + int32(pixel[2]);
    }
}

IAUX_TEST(WaterOceanTests, UnderwaterViewPixelChecks)
{
    UnderwaterFixture f;
    if (!f.base.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    const iaColor4f white(1.0f, 1.0f, 1.0f, 1.0f);
    iWaterComponent &water = f.base.water;

    f.lookDown(0.5);
    f.clear(white);
    f.drawFloor(-10.0, white);
    const std::vector<uint8> floorOnly = f.pixel();
    water.render(1.0, 0.0);
    const std::vector<uint8> above = f.pixel();

    f.lookDown(-0.5);
    f.clear(white);
    f.drawFloor(-10.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> below = f.pixel();
    IAUX_EXPECT_TRUE(channelSum(below) < channelSum(floorOnly) - 60);
    IAUX_EXPECT_TRUE(below[2] > below[0] + 20);

    f.lookDown(0.5);
    f.clear(white);
    f.drawFloor(-10.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> aboveAgain = f.pixel();
    IAUX_EXPECT_TRUE(aboveAgain == above);

    water.setAmplitudeScale(3.0);
    water.render(1.0, 0.0);
    const float64 waveHeight = water.sampleHeight(0.0, 0.0);
    IAUX_EXPECT_TRUE(std::abs(waveHeight) > 0.05);
    const float64 cameraY = waveHeight * 0.5;
    f.lookDown(cameraY);
    f.clear(white);
    f.drawFloor(-10.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> displaced = f.pixel();
    if (waveHeight > 0.0)
    {
        IAUX_EXPECT_TRUE(cameraY > 0.0);
        IAUX_EXPECT_TRUE(channelSum(displaced) < channelSum(floorOnly) - 60);
    }
    else
    {
        IAUX_EXPECT_TRUE(cameraY < 0.0);
        IAUX_EXPECT_TRUE(std::abs(channelSum(displaced) - channelSum(floorOnly)) < 12);
    }
    water.setAmplitudeScale(0.0);

    f.lookForward(-3.0);

    f.clear(white);
    f.drawWall(-5.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> nearPixel = f.pixel();

    f.clear(white);
    f.drawWall(-60.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> farPixel = f.pixel();

    IAUX_EXPECT_TRUE(channelSum(farPixel) < channelSum(nearPixel) - 40);
    IAUX_EXPECT_TRUE(nearPixel[0] < 250);

    water.setUnderwaterFogDistance(400.0);
    f.clear(white);
    f.drawWall(-60.0, white);
    water.render(1.0, 0.0);
    const std::vector<uint8> farClearPixel = f.pixel();
    IAUX_EXPECT_TRUE(channelSum(farClearPixel) > channelSum(farPixel) + 40);
    water.setUnderwaterFogDistance(40.0);

    const iaColor4f sky(0.9f, 0.2f, 0.9f, 1.0f);
    water.setShoreFoamWidth(3.0);
    f.lookUp(-3.0);

    f.clear(sky);
    const std::vector<uint8> skyOnly = f.pixel();
    water.render(1.0, 0.0);
    const std::vector<uint8> underside = f.pixel();

    IAUX_EXPECT_TRUE(std::abs(int32(underside[0]) - int32(skyOnly[0])) + std::abs(int32(underside[1]) - int32(skyOnly[1])) > 40);
    IAUX_EXPECT_TRUE(!(underside[0] > 200 && underside[1] > 200 && underside[2] > 200));
    IAUX_EXPECT_TRUE(underside[2] > underside[1]);

    bool anyWhite = false;
    const std::vector<uint8> image = f.base.read();
    for (size_t i = 0; i < image.size(); i += 4)
    {
        if (image[i] > 200 && image[i + 1] > 200 && image[i + 2] > 200)
        {
            anyWhite = true;
        }
    }
    IAUX_EXPECT_FALSE(anyWhite);
    water.setShoreFoamWidth(0.0);

    const iaColor4f sand(0.76f, 0.70f, 0.50f, 1.0f);
    water.setShoreFoamWidth(1.5);
    f.base.setCamera(6.0, 35.0, 0.0);

    f.base.drawFloor(2.0, sand);
    water.render(1.0, 0.0);
    const std::vector<uint8> reference = f.base.read();

    water.setUnderwaterFogDistance(2.0);
    f.base.drawFloor(2.0, sand);
    water.render(1.0, 0.0);
    const std::vector<uint8> changed = f.base.read();
    IAUX_EXPECT_TRUE(reference == changed);
}

#endif

#ifdef WATER_TEST_EGL
IAUX_TEST(WaterOceanTests, WaterlineWithoutFoamFadesWithoutPaleHairline)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    f.water.setColorAbsorptionDistance(42.0);
    f.water.setOpacityAbsorptionDistance(14.0);
    f.water.setShoreFoamWidth(0.0);
    f.water.setRefractionStrength(0.018);
    f.water.setDepthVerticalBlend(1.0);
    f.water.setFresnelBias(0.018);
    f.water.setFresnelPower(10.0);
    f.renderer->setLightSpecular(0, iaColor3f(1.0f, 1.0f, 1.0f));

    f.water.setShallowColor(iaColor3f(0.2f, 0.2f, 0.2f));
    f.water.setDeepColor(iaColor3f(0.2f, 0.2f, 0.2f));
    const iaColor4f floorColor(0.60f, 0.60f, 0.60f, 1.0f);
    for (const float64 angle : {90.0, 30.0, 15.0, 5.0})
    {
        f.setCamera(angle > 80.0 ? 20.0 : 3.0, angle, 0.0);
        f.drawFloor(0.01, floorColor);
        const auto before = f.read();
        const int32 ci = (31 * WaterShadingFixture::SIZE + 31) * 4;
        std::vector<uint8> previous(before.begin() + ci, before.begin() + ci + 4);
        for (const float64 depth : {0.001, 0.003, 0.006, 0.01, 0.02, 0.035, 0.05, 0.07, 0.09})
        {
            const auto pixel = f.center(depth, floorColor);
            for (int32 c = 0; c < 3; ++c)
            {
                if (depth <= 0.02)
                {
                    IAUX_EXPECT_TRUE(int32(pixel[c]) <= int32(before[ci + c]) + 6);
                }
                IAUX_EXPECT_TRUE(int32(pixel[c]) <= int32(before[ci + c]) + 60);
                IAUX_EXPECT_TRUE(std::abs(int32(pixel[c]) - int32(previous[c])) <= 20);
            }
            previous = pixel;
        }
    }
}
#endif

#ifdef WATER_TEST_EGL
namespace
{
    iTexturePtr waterTestSkyTexture(bool directional, const std::array<uint8, 3> &color)
    {
        const uint32 width = 16;
        const uint32 height = 12;
        std::vector<uint8> pixels(width * height * 4, 255);
        for (uint32 y = 0; y < height; ++y)
        {
            for (uint32 x = 0; x < width; ++x)
            {
                const uint32 i = (y * width + x) * 4;
                std::array<uint8, 3> value = color;
                if (directional)
                {
                    const uint32 face = x / 4;
                    if (y < 4)
                    {
                        value = {255, 255, 0};
                    }
                    else if (y >= 8)
                    {
                        value = {80, 80, 80};
                    }
                    else if (face == 0)
                    {
                        value = {0, 0, 255};
                    }
                    else if (face == 1)
                    {
                        value = {255, 0, 0};
                    }
                    else if (face == 2)
                    {
                        value = {0, 255, 0};
                    }
                    else
                    {
                        value = {255, 0, 255};
                    }
                }
                pixels[i] = value[0];
                pixels[i + 1] = value[1];
                pixels[i + 2] = value[2];
            }
        }
        iParameters params({{IGOR_RESOURCE_PARAM_ID, iaUUID()},
                            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free},
                            {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal},
                            {IGOR_RESOURCE_PARAM_PIXMAP, iPixmap::createPixmap(width, height, iColorFormat::RGBA, pixels.data())}});
        return iResourceManager::getInstance().loadResource<iTexture>(params);
    }

    int32 waterTestDifference(const std::vector<uint8> &a, const std::vector<uint8> &b)
    {
        int32 result = 0;
        for (int32 c = 0; c < 3; ++c)
        {
            result = std::max(result, std::abs(int32(a[c]) - int32(b[c])));
        }
        return result;
    }
}

IAUX_TEST(WaterOceanTests, WaterEdgeFadeDistanceControlsWaterline)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f floorColor(0.20f, 0.16f, 0.10f, 1.0f);
    const std::vector<uint8> floor = {51, 41, 26, 255};
    f.setCamera(3.0, 15.0, 0.0);
    f.water.setFresnelBias(1.0);
    f.water.setSkyReflectionColor(iaColor3f(0.9f, 0.9f, 0.9f));

    f.water.setEdgeFadeDistance(2.0);
    const auto wide = f.center(0.2, floorColor);
    f.water.setEdgeFadeDistance(0.08);
    const auto normal = f.center(0.2, floorColor);
    f.water.setEdgeFadeDistance(0.0);
    const auto disabledContact = f.center(0.04, floorColor);
    f.water.setEdgeFadeDistance(0.08);
    const auto fadedContact = f.center(0.01, floorColor);
    const auto faded = f.center(0.04, floorColor);

    IAUX_EXPECT_TRUE(waterTestDifference(wide, floor) + 20 < waterTestDifference(normal, floor));
    IAUX_EXPECT_TRUE(waterTestDifference(fadedContact, floor) <= 8);
    IAUX_EXPECT_TRUE(waterTestDifference(disabledContact, floor) > 30);
    IAUX_EXPECT_TRUE(waterTestDifference(faded, floor) + 20 < waterTestDifference(disabledContact, floor));

    f.water.setEdgeFadeDistance(0.04);
    const auto narrow = f.center(0.5, floorColor);
    f.water.setEdgeFadeDistance(0.08);
    const auto deep = f.center(0.5, floorColor);
    IAUX_EXPECT_TRUE(waterTestDifference(narrow, deep) <= 1);
}

IAUX_TEST(WaterOceanTests, SeafloorTintDistanceIndependentOfColorAbsorption)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f sand(0.90f, 0.60f, 0.20f, 1.0f);
    const iaColor4f black(0.0f, 0.0f, 0.0f, 1.0f);
    f.setCamera(20.0, 90.0, 0.0);
    f.water.setOpacityAbsorptionDistance(100.0);

    auto floorContribution = [&]() -> std::vector<int32>
    {
        const auto a = f.center(1.5, sand);
        const auto b = f.center(1.5, black);
        return {int32(a[0]) - int32(b[0]), int32(a[1]) - int32(b[1]), int32(a[2]) - int32(b[2])};
    };
    auto close = [](const std::vector<int32> &a, const std::vector<int32> &b) -> bool
    {
        for (int32 c = 0; c < 3; ++c)
        {
            if (std::abs(a[c] - b[c]) > 3)
            {
                return false;
            }
        }
        return true;
    };

    f.water.setSeafloorTintDistance(0.6);
    f.water.setColorAbsorptionDistance(12.0);
    const auto shortAbsorption = floorContribution();
    const auto shortBlack = f.center(1.5, black);
    f.water.setColorAbsorptionDistance(42.0);
    const auto longAbsorption = floorContribution();
    const auto longBlack = f.center(1.5, black);
    IAUX_EXPECT_TRUE(close(shortAbsorption, longAbsorption));
    IAUX_EXPECT_TRUE(int32(shortAbsorption[1]) > int32(shortAbsorption[0]) + 30);

    f.water.setOpacityAbsorptionDistance(100.0);
    f.water.setColorAbsorptionDistance(42.0);
    f.water.setSeafloorTintDistance(30.0);
    const auto weakTint = floorContribution();
    const auto weakBlack = f.center(1.5, black);
    IAUX_EXPECT_TRUE(weakTint[0] > weakTint[1] + 30);
    IAUX_EXPECT_TRUE(waterTestDifference(weakBlack, longBlack) <= 2);

    f.water.setColorAbsorptionDistance(12.0);
    const auto weakShort = floorContribution();
    IAUX_EXPECT_TRUE(close(weakTint, weakShort));

    f.water.setColorAbsorptionDistance(12.0);
    f.water.setOpacityAbsorptionDistance(2.0);
    f.water.setSeafloorTintDistance(0.6);
    const auto bodyShort = f.center(12.0, black);
    f.water.setSeafloorTintDistance(30.0);
    const auto bodyShortOther = f.center(12.0, black);
    IAUX_EXPECT_TRUE(waterTestDifference(bodyShort, bodyShortOther) <= 2);
    f.water.setColorAbsorptionDistance(42.0);
    const auto bodyLong = f.center(12.0, black);
    IAUX_EXPECT_TRUE(waterTestDifference(bodyShort, bodyLong) > 8);
}
#endif

#ifdef WATER_TEST_EGL
IAUX_TEST(WaterOceanTests, SkyReflectionColorChangesReflectedSky)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    const iaColor4f black(0.0f, 0.0f, 0.0f, 1.0f);
    f.setCamera(3.0, 10.0, 0.0);
    f.water.setFresnelBias(1.0);

    f.renderer->setLightDiffuse(0, iaColor3f(0.4f, 0.4f, 0.4f));
    const auto defaults = f.center(100.0, black);
    const float64 expected[3] = {0.4 * 0.8 + 0.2, 0.4 * 0.8 + 0.35, 0.4 * 0.8 + 0.55};
    const iaColor3f oldColor = f.water.getSkyReflectionColor();

    f.water.setSkyReflectionColor(iaColor3f(0.8f, 0.1f, 0.0f));
    const auto red = f.center(100.0, black);
    f.water.setSkyReflectionColor(iaColor3f(0.0f, 0.1f, 0.2f));
    const auto blue = f.center(100.0, black);
    IAUX_EXPECT_TRUE(int32(red[0]) > int32(blue[0]) + 120);
    IAUX_EXPECT_TRUE(int32(red[2]) < int32(blue[2]));

    for (int32 c = 0; c < 3; ++c)
    {
        const float64 deltaRed = float64(red[c]);
        const float64 redValue[3] = {0.8, 0.1, 0.0};
        const float64 blueValue[3] = {0.0, 0.1, 0.2};
        const float64 predicted = blue[c] + (redValue[c] - blueValue[c]) * 0.75 * 255.0;
        IAUX_EXPECT_NEAR(deltaRed, predicted, 4.0);
        const float64 predictedDefault = blue[c] + (expected[c] - blueValue[c]) * 0.75 * 255.0;
        IAUX_EXPECT_NEAR(defaults[c], predictedDefault, 4.0);
    }

    f.water.resetSkyReflectionColor();
    IAUX_EXPECT_TRUE(waterTestDifference(f.center(100.0, black), defaults) <= 1);
    IAUX_EXPECT_TRUE(f.water.getSkyReflectionColor() == oldColor);
}

IAUX_TEST(WaterOceanTests, SkyBoxTextureReflectedByWaterWithColorFallback)
{
    WaterShadingFixture f;
    if (!f.gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    IAUX_EXPECT_TRUE(f.waterShaderLoaded);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("water_skybox_reflection_test");
    if (scene->getSystem<iSkyBoxSystem>() == nullptr)
    {
        scene->addSystem(iSkyBoxSystem::getTypeName());
    }
    iEntityPtr ocean = scene->createEntity("ocean");
    ocean->setParent(scene->getRootEntity());
    auto water = ocean->addComponent(new iWaterComponent());
    water->*getWaterTestAccess(WaterTestMaterialTag()) = f.water.*getWaterTestAccess(WaterTestMaterialTag());
    water->setResolution(32);
    water->setDiscRadius(300.0);
    water->setRadialRings(16);
    water->setAngularSegments(32);
    water->setAmplitudeScale(0.0);
    water->setShoreFoamWidth(0.0);
    water->setRefractionStrength(0.0);
    water->setFresnelBias(1.0);
    water->setSkyReflectionColor(iaColor3f(0.1f, 0.2f, 0.3f));

    iEntityPtr skyEntity = scene->createEntity("sky");
    skyEntity->setParent(scene->getRootEntity());
    auto sky = skyEntity->addComponent(new iSkyBoxComponent());
    (scene->*getWaterTestAccess(WaterTestFlushQueuesTag()))();

    const iaColor4f black(0.0f, 0.0f, 0.0f, 1.0f);
    auto render = [&]() -> std::vector<uint8>
    {
        f.drawFloor(100.0, black);
        water->render(1.0, 0.0);
        std::vector<uint8> pixel(4, 0);
        f.renderer->readPixels(31, 31, 1, 1, iColorFormat::RGBA, pixel.data());
        return pixel;
    };

    f.setCamera(3.0, 10.0, 0.0);
    const auto fallback = render();

    iTexturePtr green = waterTestSkyTexture(false, {0, 255, 0});
    IAUX_EXPECT_TRUE(green != nullptr);
    sky->setTexture(green);
    const auto skyGreen = render();
    IAUX_EXPECT_TRUE(int32(skyGreen[1]) > int32(fallback[1]) + 100);
    IAUX_EXPECT_TRUE(int32(skyGreen[1]) > int32(skyGreen[0]) + 100);

    skyEntity->setActive(false);
    (scene->*getWaterTestAccess(WaterTestFlushQueuesTag()))();
    IAUX_EXPECT_TRUE(waterTestDifference(render(), fallback) <= 1);
    skyEntity->setActive(true);
    (scene->*getWaterTestAccess(WaterTestFlushQueuesTag()))();
    IAUX_EXPECT_TRUE(waterTestDifference(render(), skyGreen) <= 1);

    sky->setTexture(nullptr);
    IAUX_EXPECT_TRUE(waterTestDifference(render(), fallback) <= 1);

    iTexturePtr directional = waterTestSkyTexture(true, {0, 0, 0});
    sky->setTexture(directional);
    const auto front = render();
    IAUX_EXPECT_TRUE(int32(front[0]) > int32(front[1]) + 100 && int32(front[0]) > int32(front[2]) + 100);

    iaMatrixd camera;
    camera._right.set(-1.0, 0.0, 0.0);
    const float64 angle = 10.0 * 3.14159265358979323846 / 180.0;
    camera._top.set(0.0, std::cos(angle), std::sin(angle));
    camera._depth.set(0.0, std::sin(angle), -std::cos(angle));
    camera._pos.set(0.0, 3.0, -3.0 / std::tan(angle));
    f.renderer->setViewMatrixFromCam(camera);
    const auto back = render();
    IAUX_EXPECT_TRUE(int32(back[0]) > int32(back[1]) + 100 && int32(back[2]) > int32(back[1]) + 100);

    f.setCamera(20.0, 90.0, 0.0);
    const auto top = render();
    IAUX_EXPECT_TRUE(int32(top[0]) > int32(top[2]) + 100 && int32(top[1]) > int32(top[2]) + 100);

    water->*getWaterTestAccess(WaterTestMaterialTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}
#endif

IAUX_TEST(WaterOceanTests, WaterTintControlsValidationAndCopy)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("water_tint_controls_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    IAUX_EXPECT_NEAR(water->getEdgeFadeDistance(), 0.08, 1e-9);
    IAUX_EXPECT_NEAR(water->getSeafloorTintDistance(), 0.6, 1e-9);
    IAUX_EXPECT_TRUE(water->getSkyReflectionColor() == iaColor3f(0.2f, 0.35f, 0.55f));

    static_assert(std::is_same<decltype(water->getEdgeFadeDistance()), float64>::value, "edge fade distance is double precision");
    static_assert(std::is_same<decltype(water->getSeafloorTintDistance()), float64>::value, "seafloor tint distance is double precision");

    const uint16 version = water->getVersion();
    const float64 nan = std::numeric_limits<float64>::quiet_NaN();
    const float64 inf = std::numeric_limits<float64>::infinity();
    water->setEdgeFadeDistance(nan);
    water->setSeafloorTintDistance(inf);
    water->setSkyReflectionColor(iaColor3f(std::numeric_limits<float32>::quiet_NaN(), 0.0f, 0.0f));
    IAUX_EXPECT_EQUAL(water->getVersion(), version);

    water->setEdgeFadeDistance(-1.0);
    water->setSeafloorTintDistance(-1.0);
    IAUX_EXPECT_NEAR(water->getEdgeFadeDistance(), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(water->getSeafloorTintDistance(), 0.01, 1e-9);

    water->setEdgeFadeDistance(0.123456789);
    water->setSeafloorTintDistance(2.123456789);
    water->setSkyReflectionColor(iaColor3f(0.1f, 0.3f, 0.7f));
    water->setColorAbsorptionDistance(42.0);
    IAUX_EXPECT_NEAR(water->getSeafloorTintDistance(), 2.123456789, 1e-12);

    iEntityPtr copied = scene->createEntity(entity, false);
    auto copiedWater = copied->getComponent<iWaterComponent>();
    IAUX_EXPECT_TRUE(copiedWater != nullptr && copiedWater != water);
    if (copiedWater != nullptr)
    {
        IAUX_EXPECT_NEAR(copiedWater->getEdgeFadeDistance(), 0.123456789, 1e-12);
        IAUX_EXPECT_NEAR(copiedWater->getSeafloorTintDistance(), 2.123456789, 1e-12);
        IAUX_EXPECT_TRUE(copiedWater->getSkyReflectionColor() == iaColor3f(0.1f, 0.3f, 0.7f));
    }
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(WaterOceanTests, WaterTintControlsPrefabRoundTripAndDefaults)
{
    iWaterTestGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_water_tint_controls_test");
    iEntityPtr entity = scene->createEntity("ocean");
    auto water = entity->addComponent(new iWaterComponent());
    water->setEdgeFadeDistance(0.35);
    water->setSeafloorTintDistance(2.4);
    water->setSkyReflectionColor(iaColor3f(0.12f, 0.34f, 0.56f));
    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_water_tint_controls.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));
    iEntitySystemModule::getInstance().destroyScene(scene);

    json data = iJsonUtil::parse(tmpPath);
    bool foundAll = false;
    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            if (componentJson.contains("edgeFadeDistance") &&
                componentJson.contains("seafloorTintDistance") &&
                componentJson.contains("skyReflectionColor"))
            {
                foundAll = true;
            }
        }
    }
    IAUX_EXPECT_TRUE(foundAll);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    auto check = [&](const iaString &path, bool legacy)
    {
        iPrefabPtr prefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
        IAUX_EXPECT_TRUE(iPrefabIO::read(path, prefab));
        iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
        IAUX_EXPECT_TRUE(loadedScene != nullptr);
        if (loadedScene != nullptr)
        {
            iEntityPtr loadedEntity = loadedScene->getEntity(entityID);
            IAUX_EXPECT_TRUE(loadedEntity != nullptr);
            if (loadedEntity != nullptr)
            {
                auto loadedWater = loadedEntity->getComponent<iWaterComponent>();
                IAUX_EXPECT_TRUE(loadedWater != nullptr);
                if (loadedWater != nullptr)
                {
                    IAUX_EXPECT_NEAR(loadedWater->getEdgeFadeDistance(), (legacy ? 0.08 : 0.35), 1e-9);
                    IAUX_EXPECT_NEAR(loadedWater->getSeafloorTintDistance(), (legacy ? 0.6 : 2.4), 1e-9);
                    const iaColor3f expected = legacy ? iaColor3f(0.2f, 0.35f, 0.55f) : iaColor3f(0.12f, 0.34f, 0.56f);
                    IAUX_EXPECT_TRUE(loadedWater->getSkyReflectionColor() == expected);
                }
            }
            iEntitySystemModule::getInstance().destroyScene(loadedScene);
        }
    };
    check(tmpPath, false);

    for (auto &entityJson : data["entityScene"]["entities"])
    {
        for (auto &componentJson : entityJson["components"])
        {
            componentJson.erase("edgeFadeDistance");
            componentJson.erase("seafloorTintDistance");
            componentJson.erase("skyReflectionColor");
        }
    }
    const iaString legacyPath("/tmp/igor_test_water_tint_controls_legacy.prefab");
    {
        std::ofstream out("/tmp/igor_test_water_tint_controls_legacy.prefab");
        out << data.dump(2);
    }
    check(legacyPath, true);
    std::filesystem::remove("/tmp/igor_test_water_tint_controls.prefab");
    std::filesystem::remove("/tmp/igor_test_water_tint_controls_legacy.prefab");
}
