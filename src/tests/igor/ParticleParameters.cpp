// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/system/iTimer.h>
#include <igor/utils/iJsonUtil.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace igor;

namespace
{
    struct ParticleParametersTestGuard
    {
        bool _createdTimer = false;
        bool _createdConfig = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        ParticleParametersTestGuard()
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
                _createdConfig = true;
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

        ~ParticleParametersTestGuard()
        {
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdResourceManager)
            {
                iResourceManager::destroyInstance();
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
    };

    template <typename T>
    iaKeyFrameGraph<T> makeParticleTestGradient(const T &a, const T &b, const T &c, iInterpolationMode mode = iInterpolationMode::Linear)
    {
        iaKeyFrameGraph<T> graph;
        graph.setValue(0.0, a);
        graph.setValue(0.375, b);
        graph.setValue(1.0, c);
        graph.setInterpolationMode(mode);
        return graph;
    }

    void configureParticleTestSystem(iParticleSystemComponent *component)
    {
        component->setEmitter(iEntityID(iaUUID("1234-5678-9abc-def0")));
        component->setMaxParticleCount(321);
        component->setLoop(false);
        iParticleSystem &ps = component->getParticleSystem();
        ps.setPeriodTime(4.25f);
        ps.setAirDrag(0.875f);
        ps.setVelocityOriented(true);
        ps.setTextureTiling(4, 3);
        ps.setTileIncrement(0.125f);
        ps.setSecondTextureRotation(0.075f);
        ps.setThirdTextureRotation(-0.045f);
        ps.setVortexTorque(1.25f, 2.5f);
        ps.setVortexRange(7.5f, 15.5f);
        ps.setVortexCheckRange(37);
        ps.setVortexToParticleRate(0.2f);
        ps.setVorticityConfinement(0.35f);
        ps.setColorGradient(makeParticleTestGradient<iaColor4f>(iaColor4f(1, 0, 0, 1), iaColor4f(0, 1, 0, 0.5f), iaColor4f(0, 0, 1, 0)));
        ps.setEmissionGradient(makeParticleTestGradient<float32>(0.1f, 0.7f, 0.2f, iInterpolationMode::None));
        ps.setSizeScaleGradient(makeParticleTestGradient<float32>(0.3f, 1.4f, 2.1f));
        ps.setStartAgeGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(1, 2), iaVector2f(2, 3), iaVector2f(3, 4)));
        ps.setStartSizeGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(0.4f, 0.5f), iaVector2f(0.6f, 0.8f), iaVector2f(0.9f, 1.1f)));
        ps.setStartVelocityGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(0.02f, 0.03f), iaVector2f(0.04f, 0.06f), iaVector2f(0.07f, 0.09f)));
        ps.setStartLiftGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(-0.2f, -0.1f), iaVector2f(0.1f, 0.2f), iaVector2f(0.3f, 0.4f), iInterpolationMode::None));
        ps.setStartOrientationGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(-1, 1), iaVector2f(-0.5f, 0.5f), iaVector2f(0, 2)));
        ps.setStartOrientationRateGradient(makeParticleTestGradient<iaVector2f>(iaVector2f(-0.3f, 0.3f), iaVector2f(-0.2f, 0.4f), iaVector2f(0.1f, 0.5f)));
    }

    template <typename T>
    bool expectParticleGradient(const iaKeyFrameGraph<T> &actual, const iaKeyFrameGraph<T> &expected)
    {
        bool ok = true;
        if (!(actual.getInterpolationMode() == expected.getInterpolationMode()))
        {
            ok = false;
        }
        const auto &a = actual.getValues();
        const auto &e = expected.getValues();
        if (!(a.size() == e.size()))
        {
            ok = false;
        }
        for (size_t i = 0; i < a.size() && i < e.size(); ++i)
        {
            if (!(std::abs(a[i].first - e[i].first) <= 1e-9))
            {
                ok = false;
            }
            if (!(a[i].second == e[i].second))
            {
                ok = false;
            }
        }
        return ok;
    }

    bool expectParticleSystem(iParticleSystemComponent *actual, iParticleSystemComponent *expected)
    {
        if (actual == nullptr)
        {
            return false;
        }
        bool ok = true;

        if (!(actual->getEmitter() == expected->getEmitter()))
        {
            ok = false;
        }
        if (!(actual->getMaxParticleCount() == expected->getMaxParticleCount()))
        {
            ok = false;
        }
        if (!(actual->isLooped() == expected->isLooped()))
        {
            ok = false;
        }

        iParticleSystem &a = actual->getParticleSystem();
        iParticleSystem &e = expected->getParticleSystem();
        if (!(std::abs(a.getPeriodTime() - e.getPeriodTime()) <= 1e-5f))
        {
            ok = false;
        }
        if (!(std::abs(a.getAirDrag() - e.getAirDrag()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(a.getVelocityOriented() == e.getVelocityOriented()))
        {
            ok = false;
        }
        if (!(a.getTextureColumns() == e.getTextureColumns()))
        {
            ok = false;
        }
        if (!(a.getTextureRows() == e.getTextureRows()))
        {
            ok = false;
        }
        if (!(std::abs(a.getTileIncrement() - e.getTileIncrement()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getSecondTextureRotation() - e.getSecondTextureRotation()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getThirdTextureRotation() - e.getThirdTextureRotation()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getVortexTorqueMin() - e.getVortexTorqueMin()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getVortexTorqueMax() - e.getVortexTorqueMax()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getVortexRangeMin() - e.getVortexRangeMin()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getVortexRangeMax() - e.getVortexRangeMax()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(a.getVortexCheckRange() == e.getVortexCheckRange()))
        {
            ok = false;
        }
        if (!(std::abs(a.getVortexToParticleRate() - e.getVortexToParticleRate()) <= 1e-6f))
        {
            ok = false;
        }
        if (!(std::abs(a.getVorticityConfinement() - e.getVorticityConfinement()) <= 1e-6f))
        {
            ok = false;
        }

        if (!expectParticleGradient(a.getColorGradient(), e.getColorGradient()))
        {
            ok = false;
        }

        iaKeyFrameGraphf af, ef;
        a.getEmissionGradient(af);
        e.getEmissionGradient(ef);
        if (!expectParticleGradient(af, ef))
        {
            ok = false;
        }
        a.getSizeScaleGradient(af);
        e.getSizeScaleGradient(ef);
        if (!expectParticleGradient(af, ef))
        {
            ok = false;
        }

        using VectorGetter = void (iParticleSystem::*)(iaKeyFrameGraphVector2f &) const;
        const std::vector<VectorGetter> getters = {
            &iParticleSystem::getStartAgeGradient,
            &iParticleSystem::getStartSizeGradient,
            &iParticleSystem::getStartVelocityGradient,
            &iParticleSystem::getStartLiftGradient,
            &iParticleSystem::getStartOrientationGradient,
            &iParticleSystem::getStartOrientationRateGradient};
        for (auto getter : getters)
        {
            iaKeyFrameGraphVector2f av, ev;
            (a.*getter)(av);
            (e.*getter)(ev);
            if (!expectParticleGradient(av, ev))
            {
                ok = false;
            }
        }
        return ok;
    }

    bool saveParticleTestScene(iEntityScenePtr scene, const iaString &path)
    {
        iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
        iPrefabPtr prefab = iResourceManager::getInstance().loadResource<iPrefab>(params);
        return iPrefabIO::write(path, prefab);
    }

    iEntityScenePtr loadParticleTestScene(const iaString &path)
    {
        iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
        iPrefabPtr prefab = iResourceManager::getInstance().loadResource<iPrefab>(params);
        if (!iPrefabIO::read(path, prefab))
        {
            return nullptr;
        }
        return iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
    }

    iParticleSystemComponent *getParticleTestComponent(iEntityScenePtr scene, const iEntityID &id)
    {
        if (scene == nullptr)
        {
            return nullptr;
        }
        iEntityPtr entity = scene->getEntity(id);
        return entity != nullptr ? entity->getComponent<iParticleSystemComponent>() : nullptr;
    }

    json readParticleTestJson(const std::string &path)
    {
        std::ifstream stream(path);
        return json::parse(stream);
    }

    void writeParticleTestJson(const std::string &path, const json &data)
    {
        std::ofstream stream(path);
        stream << data.dump(4);
    }

    template <typename F>
    void editParticleTestJson(const std::string &path, F edit)
    {
        json data = readParticleTestJson(path);
        for (auto &entity : data["entityScene"]["entities"])
        {
            for (auto &component : entity["components"])
            {
                if (component["componentType"] == "particleSystem")
                {
                    edit(component);
                }
            }
        }
        writeParticleTestJson(path, data);
    }
}

IAUX_TEST(ParticleParameterTests, PrefabRoundTripAllParameters)
{
    ParticleParametersTestGuard guard;
    const iaString path("/tmp/igor_test_particle_all_parameters.prefab");

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("particle_all_parameters");
    iEntityPtr entity = scene->createEntity("particles");
    const iEntityID id = entity->getID();
    configureParticleTestSystem(entity->addComponent(new iParticleSystemComponent()));

    IAUX_EXPECT_TRUE(saveParticleTestScene(scene, path));
    iEntitySystemModule::getInstance().destroyScene(scene);

    iParticleSystemComponent expected;
    configureParticleTestSystem(&expected);

    iEntityScenePtr loaded = loadParticleTestScene(path);
    IAUX_EXPECT_TRUE(expectParticleSystem(getParticleTestComponent(loaded, id), &expected));
    if (loaded != nullptr)
    {
        iEntitySystemModule::getInstance().destroyScene(loaded);
    }
    std::filesystem::remove("/tmp/igor_test_particle_all_parameters.prefab");
}

IAUX_TEST(ParticleParameterTests, CopyAllParameters)
{
    ParticleParametersTestGuard guard;

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("particle_copy_parameters");
    iEntityPtr entity = scene->createEntity("particles");
    auto original = entity->addComponent(new iParticleSystemComponent());
    configureParticleTestSystem(original);

    iEntityPtr copyEntity = scene->createEntity(entity, false);
    auto copy = copyEntity->getComponent<iParticleSystemComponent>();
    IAUX_EXPECT_TRUE(expectParticleSystem(copy, original));

    if (copy != nullptr)
    {
        copy->getParticleSystem().setTextureTiling(2, 2);
        copy->getParticleSystem().setVortexTorque(0.1f, 0.2f);
        copy->getParticleSystem().setColorGradient(iaKeyFrameGraphColor4f());
        iParticleSystemComponent expected;
        configureParticleTestSystem(&expected);
        IAUX_EXPECT_TRUE(expectParticleSystem(original, &expected));
    }

    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(ParticleParameterTests, LegacyPrefabLoadsDefaults)
{
    ParticleParametersTestGuard guard;
    const std::string path = "/tmp/igor_test_particle_legacy.prefab";

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("particle_legacy");
    iEntityPtr entity = scene->createEntity("particles");
    const iEntityID id = entity->getID();
    configureParticleTestSystem(entity->addComponent(new iParticleSystemComponent()));
    IAUX_EXPECT_TRUE(saveParticleTestScene(scene, iaString(path.c_str())));
    iEntitySystemModule::getInstance().destroyScene(scene);

    editParticleTestJson(path, [](json &component)
                         { component = json{{"componentType", "particleSystem"}, {"maxParticleCount", 64}, {"loop", false}}; });

    iParticleSystemComponent legacyExpected;
    legacyExpected.setMaxParticleCount(64);
    legacyExpected.setLoop(false);

    iEntityScenePtr loaded = loadParticleTestScene(iaString(path.c_str()));
    IAUX_EXPECT_TRUE(expectParticleSystem(getParticleTestComponent(loaded, id), &legacyExpected));

    if (loaded != nullptr)
    {
        IAUX_EXPECT_TRUE(saveParticleTestScene(loaded, iaString(path.c_str())));
        iEntitySystemModule::getInstance().destroyScene(loaded);
    }

    iEntityScenePtr second = iEntitySystemModule::getInstance().createScene("particle_partial");
    iEntityPtr secondEntity = second->createEntity("particles");
    const iEntityID secondID = secondEntity->getID();
    configureParticleTestSystem(secondEntity->addComponent(new iParticleSystemComponent()));
    IAUX_EXPECT_TRUE(saveParticleTestScene(second, iaString(path.c_str())));
    iEntitySystemModule::getInstance().destroyScene(second);

    editParticleTestJson(path, [](json &component)
                         {
                             component["airDrag"] = 0.5f;
                             component.erase("colorGradient");
                             component.erase("startLiftGradient");
                             component.erase("vortexTorqueMin"); });

    iEntityScenePtr partial = loadParticleTestScene(iaString(path.c_str()));
        auto partialComponent = getParticleTestComponent(partial, secondID);
    IAUX_EXPECT_TRUE(partialComponent != nullptr);
    if (partialComponent != nullptr)
    {
        iParticleSystemComponent defaults;
        IAUX_EXPECT_TRUE(expectParticleGradient(partialComponent->getParticleSystem().getColorGradient(), defaults.getParticleSystem().getColorGradient()));
        iaKeyFrameGraphVector2f actualLift, defaultLift;
        partialComponent->getParticleSystem().getStartLiftGradient(actualLift);
        defaults.getParticleSystem().getStartLiftGradient(defaultLift);
        IAUX_EXPECT_TRUE(expectParticleGradient(actualLift, defaultLift));
        IAUX_EXPECT_NEAR(partialComponent->getParticleSystem().getVortexTorqueMin(), defaults.getParticleSystem().getVortexTorqueMin(), 1e-6f);
        IAUX_EXPECT_NEAR(partialComponent->getParticleSystem().getAirDrag(), 0.5f, 1e-6f);
    }
    if (partial != nullptr)
    {
        iEntitySystemModule::getInstance().destroyScene(partial);
    }
    std::filesystem::remove(path);
}
