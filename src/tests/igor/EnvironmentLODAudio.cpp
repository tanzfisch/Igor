// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/entities/systems/iLODSystem.h>
#include <igor/entities/systems/iAudioSystem.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>

#include <igor/system/iTimer.h>
#include <thread>
#include <chrono>

using namespace igor;

namespace
{
    struct iTestEnvGuard
    {
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        iTestEnvGuard()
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

        ~iTestEnvGuard()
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

    struct TestTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getTestTimer(TestTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TestTimerAccess
    {
        friend typename Tag::type getTestTimer(Tag)
        {
            return Member;
        }
    };

    template struct TestTimerAccess<TestTimerTag, &igor::iTimer::_gameTime>;

    struct TestRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getTestRenderEngine(TestRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TestRenderEngineAccess
    {
        friend typename Tag::type getTestRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct TestRenderEngineAccess<TestRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    static void tickScene()
    {
        auto gameTime = getTestTimer(TestTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
        iEntitySystemModule::getInstance().onUpdate(true);
    }

}

IAUX_TEST(EnvironmentLODAudioTests, SkyBoxComponentDefaultsAndCopy)
{
    iSkyBoxComponent comp;
    IAUX_EXPECT_EQUAL(iSkyBoxComponent::getTypeName(), "igor_skybox_component");
    IAUX_EXPECT_EQUAL(iSkyBoxComponent::getDisplayName(), "Sky Box");
    IAUX_EXPECT_NEAR(comp.getBoxSize(), 100.0, 1e-6);
    IAUX_EXPECT_TRUE(comp.getTexture() == nullptr);

    comp.setBoxSize(500.0);
    IAUX_EXPECT_NEAR(comp.getBoxSize(), 500.0, 1e-6);

    iEntityComponentPtr instance = iSkyBoxComponent::createInstance();
    IAUX_EXPECT_TRUE(instance != nullptr);
    delete instance;
}

IAUX_TEST(EnvironmentLODAudioTests, LODSwitchSystemActivatesByDistance)
{
    iTestEnvGuard guard;
    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("lod_test_scene");
    scene->*getTestRenderEngine(TestRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iLODSystem::getTypeName());

    iEntityPtr trigger = scene->createEntity("trigger");
    auto triggerTransform = trigger->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    trigger->addComponent(new iLODTriggerComponent());

    iEntityPtr lodRoot = scene->createEntity("lod_root");
    lodRoot->addComponent(new iTransformComponent(iaVector3d(10.0, 0.0, 0.0)));
    auto lodSwitch = lodRoot->addComponent(new iLODSwitchComponent());

    iEntityPtr lodHigh = scene->createEntity("lod_high");
    lodHigh->setParent(lodRoot);
    iEntityPtr lodLow = scene->createEntity("lod_low");
    lodLow->setParent(lodRoot);

    lodSwitch->setThresholds(lodHigh, 0.0, 25.0);
    lodSwitch->setThresholds(lodLow, 20.0, 100.0);
    lodSwitch->addTrigger(trigger->getID());

    tickScene();
    tickScene();
    IAUX_EXPECT_TRUE(lodHigh->isActive());
    IAUX_EXPECT_FALSE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-12.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_TRUE(lodHigh->isActive());
    IAUX_EXPECT_TRUE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-50.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_FALSE(lodHigh->isActive());
    IAUX_EXPECT_TRUE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-150.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_FALSE(lodHigh->isActive());
    IAUX_EXPECT_FALSE(lodLow->isActive());

    scene->*getTestRenderEngine(TestRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(EnvironmentLODAudioTests, AudioComponentsDefaultsAndSettings)
{
    iAudioSourceComponent source;
    IAUX_EXPECT_EQUAL(iAudioSourceComponent::getTypeName(), "igor_audio_source_component");
    IAUX_EXPECT_EQUAL(iAudioSourceComponent::getDisplayName(), "Audio Source");
    IAUX_EXPECT_NEAR(source.getPitch(), 1.0f, 1e-6f);
    IAUX_EXPECT_NEAR(source.getGain(), 1.0f, 1e-6f);
    IAUX_EXPECT_FALSE(source.isLooped());

    source.setPitch(1.5f);
    source.setGain(0.5f);
    source.setLoop(true);
    IAUX_EXPECT_NEAR(source.getPitch(), 1.5f, 1e-6f);
    IAUX_EXPECT_NEAR(source.getGain(), 0.5f, 1e-6f);
    IAUX_EXPECT_TRUE(source.isLooped());

    iAudioListenerComponent listener;
    IAUX_EXPECT_EQUAL(iAudioListenerComponent::getTypeName(), "igor_audio_listener_component");
    IAUX_EXPECT_EQUAL(iAudioListenerComponent::getDisplayName(), "Audio Listener");
    IAUX_EXPECT_FALSE(listener.isActiveListener());
    listener.setActiveListener(true);
    IAUX_EXPECT_TRUE(listener.isActiveListener());
}

IAUX_TEST(EnvironmentLODAudioTests, PrefabRoundTripNewComponents)
{
    iTestEnvGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_env_test");
    iEntityPtr sky = scene->createEntity("sky");
    auto skyComp = sky->addComponent(new iSkyBoxComponent());
    skyComp->setBoxSize(250.0);

    iEntityPtr lod = scene->createEntity("lod");
    lod->addComponent(new iTransformComponent());
    auto lodComp = lod->addComponent(new iLODSwitchComponent());
    iEntityPtr child = scene->createEntity("lod_child");
    child->setParent(lod);
    lodComp->setThresholds(child, 5.0, 75.0);

    iEntityPtr trig = scene->createEntity("trig");
    trig->addComponent(new iTransformComponent());
    trig->addComponent(new iLODTriggerComponent());
    lodComp->addTrigger(trig->getID());

    iEntityPtr src = scene->createEntity("audio_src");
    src->addComponent(new iTransformComponent());
    auto srcComp = src->addComponent(new iAudioSourceComponent());
    srcComp->setPitch(1.25f);
    srcComp->setGain(0.75f);
    srcComp->setLoop(true);

    iEntityPtr lst = scene->createEntity("audio_lst");
    lst->addComponent(new iTransformComponent());
    auto lstComp = lst->addComponent(new iAudioListenerComponent());
    lstComp->setActiveListener(true);

    const iaString tmpPath("/tmp/igor_test_env_lod_audio.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));

    const iEntityID skyID = sky->getID();
    const iEntityID srcID = src->getID();
    const iEntityID lstID = lst->getID();
    const iEntityID lodID = lod->getID();
    iEntitySystemModule::getInstance().destroyScene(scene);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));

    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);

    auto loadedSky = loadedScene->getEntity(skyID);
    IAUX_EXPECT_TRUE(loadedSky != nullptr);
    IAUX_EXPECT_NEAR(loadedSky->getComponent<iSkyBoxComponent>()->getBoxSize(), 250.0, 1e-6);

    auto loadedSrc = loadedScene->getEntity(srcID);
    IAUX_EXPECT_TRUE(loadedSrc != nullptr);
    auto loadedSrcComp = loadedSrc->getComponent<iAudioSourceComponent>();
    IAUX_EXPECT_NEAR(loadedSrcComp->getPitch(), 1.25f, 1e-5f);
    IAUX_EXPECT_NEAR(loadedSrcComp->getGain(), 0.75f, 1e-5f);
    IAUX_EXPECT_TRUE(loadedSrcComp->isLooped());

    auto loadedLst = loadedScene->getEntity(lstID);
    IAUX_EXPECT_TRUE(loadedLst != nullptr);
    IAUX_EXPECT_TRUE(loadedLst->getComponent<iAudioListenerComponent>()->isActiveListener());

    auto loadedLod = loadedScene->getEntity(lodID);
    IAUX_EXPECT_TRUE(loadedLod != nullptr);
    auto loadedLodComp = loadedLod->getComponent<iLODSwitchComponent>();
    IAUX_EXPECT_EQUAL(loadedLodComp->getThresholds().size(), 1u);
    IAUX_EXPECT_EQUAL(loadedLodComp->getTriggers().size(), 1u);

    iEntitySystemModule::getInstance().destroyScene(loadedScene);
}
