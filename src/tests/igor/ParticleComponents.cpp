// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iParticleSimulationSystem.h>
#include <igor/entities/systems/iParticleRenderSystem.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/system/iTimer.h>

using namespace igor;

namespace
{
    struct iParticleTestGuard
    {
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        iParticleTestGuard()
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

        ~iParticleTestGuard()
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

IAUX_TEST(ParticleComponentTests, EmitterAndParticleSystemDefaults)
{
    iParticleEmitterComponent emitter;
    IAUX_EXPECT_EQUAL(iParticleEmitterComponent::getTypeName(), "igor_particle_emitter_component");
    IAUX_EXPECT_EQUAL(iParticleEmitterComponent::getDisplayName(), "Particle Emitter");
    IAUX_EXPECT_TRUE(emitter.getEmitterType() == iEmitterType::Point);

    emitter.setEmitterType(iEmitterType::Sphere);
    emitter.setSize(4.5f);
    IAUX_EXPECT_TRUE(emitter.getEmitterType() == iEmitterType::Sphere);
    IAUX_EXPECT_NEAR(emitter.getSize(), 4.5f, 1e-5f);

    iParticleSystemComponent ps;
    IAUX_EXPECT_EQUAL(iParticleSystemComponent::getTypeName(), "igor_particle_system_component");
    IAUX_EXPECT_EQUAL(iParticleSystemComponent::getDisplayName(), "Particle System");
    IAUX_EXPECT_FALSE(ps.getEmitter().isValid());

    ps.setMaxParticleCount(250);
    ps.setLoop(false);
    IAUX_EXPECT_EQUAL(ps.getMaxParticleCount(), 250u);
    IAUX_EXPECT_FALSE(ps.isLooped());

    iEntityID emitterID;
    ps.setEmitter(emitterID);
    IAUX_EXPECT_TRUE(ps.getEmitter() == emitterID);
}

IAUX_TEST(ParticleComponentTests, PrefabRoundTripParticles)
{
    iParticleTestGuard guard;

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_particle_test");

    iEntityPtr emitterEntity = scene->createEntity("emitter");
    emitterEntity->addComponent(new iTransformComponent(iaVector3d(1.0, 2.0, 3.0)));
    auto emitterComp = emitterEntity->addComponent(new iParticleEmitterComponent());
    emitterComp->setEmitterType(iEmitterType::Cube);
    emitterComp->setSize(3.0f);

    iEntityPtr psEntity = scene->createEntity("particles");
    psEntity->addComponent(new iTransformComponent());
    auto psComp = psEntity->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEntity->getID());
    psComp->setMaxParticleCount(128);
    psComp->setLoop(false);

    const iEntityID emitterID = emitterEntity->getID();
    const iEntityID psID = psEntity->getID();

    const iaString tmpPath("/tmp/igor_test_particles.prefab");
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

    auto loadedEmitter = loadedScene->getEntity(emitterID)->getComponent<iParticleEmitterComponent>();
    IAUX_EXPECT_TRUE(loadedEmitter != nullptr);
    IAUX_EXPECT_TRUE(loadedEmitter->getEmitterType() == iEmitterType::Cube);
    IAUX_EXPECT_NEAR(loadedEmitter->getSize(), 3.0f, 1e-5f);

    auto loadedPS = loadedScene->getEntity(psID)->getComponent<iParticleSystemComponent>();
    IAUX_EXPECT_TRUE(loadedPS != nullptr);
    IAUX_EXPECT_TRUE(loadedPS->getEmitter() == emitterID);
    IAUX_EXPECT_EQUAL(loadedPS->getMaxParticleCount(), 128u);
    IAUX_EXPECT_FALSE(loadedPS->isLooped());

    iEntitySystemModule::getInstance().destroyScene(loadedScene);
}
