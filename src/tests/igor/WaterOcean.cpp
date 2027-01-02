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
#include <igor/renderer/iRenderer.h>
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

    struct WaterTestTextureIDTag
    {
        typedef uint32 igor::iTexture::*type;
        friend type getWaterTestAccess(WaterTestTextureIDTag);
    };

    template struct WaterTestAccess<WaterTestTextureIDTag, &igor::iTexture::_textureID>;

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
#endif
