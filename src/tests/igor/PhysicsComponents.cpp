// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/physics/iPhysics.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/system/iTimer.h>

using namespace igor;

namespace
{
    struct iPhysicsTestGuard
    {
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdPhysics = false;
        bool _createdEntityModule = false;

        iPhysicsTestGuard()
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
            if (!iPhysics::isInstantiated())
            {
                iPhysics::createInstance();
                _createdPhysics = true;
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }
        }

        ~iPhysicsTestGuard()
        {
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdPhysics)
            {
                iPhysics::destroyInstance();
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

    struct PhysTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getPhysTimer(PhysTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct PhysTimerAccess
    {
        friend typename Tag::type getPhysTimer(Tag)
        {
            return Member;
        }
    };

    template struct PhysTimerAccess<PhysTimerTag, &igor::iTimer::_gameTime>;

    struct PhysRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getPhysRenderEngine(PhysRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct PhysRenderEngineAccess
    {
        friend typename Tag::type getPhysRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct PhysRenderEngineAccess<PhysRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    static void tickPhysicsScene()
    {
        auto gameTime = getPhysTimer(PhysTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
        iEntitySystemModule::getInstance().onUpdate(true);
    }
}

IAUX_TEST(PhysicsComponentTests, DefaultsAndSettings)
{
    iPhysicsTestGuard guard;

    iPhysicsBodyComponent comp;
    IAUX_EXPECT_EQUAL(iPhysicsBodyComponent::getTypeName(), "igor_physics_body_component");
    IAUX_EXPECT_EQUAL(iPhysicsBodyComponent::getDisplayName(), "Physics Body");
    IAUX_EXPECT_NEAR(comp.getMass(), 0.0, 1e-6);
    IAUX_EXPECT_FALSE(comp.isInitialized());

    comp.setMass(12.5);
    comp.setLinearDamping(0.2);
    comp.setAngularDamping(iaVector3d(0.1, 0.2, 0.3));
    comp.setForce(iaVector3d(0.0, -9.81, 0.0));
    comp.setTorque(iaVector3d(1.0, 0.0, 0.0));

    IAUX_EXPECT_NEAR(comp.getMass(), 12.5, 1e-6);
    IAUX_EXPECT_NEAR(comp.getLinearDamping(), 0.2, 1e-6);
    IAUX_EXPECT_NEAR(comp.getAngularDamping()._y, 0.2, 1e-6);
    IAUX_EXPECT_NEAR(comp.getForce()._y, -9.81, 1e-6);
    IAUX_EXPECT_NEAR(comp.getTorque()._x, 1.0, 1e-6);
}

IAUX_TEST(PhysicsComponentTests, SystemInitializesBodyAndBindsEntity)
{
    iPhysicsTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_test_scene");
    scene->*getPhysRenderEngine(PhysRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iPhysicsSystem::getTypeName());

    iEntityPtr box = scene->createEntity("box");
    box->addComponent(new iTransformComponent(iaVector3d(0.0, 10.0, 0.0)));
    auto bodyComp = box->addComponent(new iPhysicsBodyComponent());
    bodyComp->setMass(5.0);
    bodyComp->addBox(1.0, 1.0, 1.0);
    bodyComp->finalizeCollision(false);

    tickPhysicsScene();

    IAUX_EXPECT_TRUE(bodyComp->isInitialized());
    IAUX_EXPECT_NOT_EQUAL(bodyComp->getBodyID(), iPhysicsBody::INVALID_PHYSICSBODY_ID);

    iPhysicsBody *body = iPhysics::getInstance().getBody(bodyComp->getBodyID());
    IAUX_EXPECT_TRUE(body != nullptr);
    IAUX_EXPECT_TRUE(body->getEntityID() == box->getID());
    IAUX_EXPECT_TRUE(body->getEntitySceneID() == scene->getID());

    iaMatrixd bodyMat;
    body->getMatrix(bodyMat);
    IAUX_EXPECT_NEAR(bodyMat._pos._y, 10.0, 1e-5);

    scene->*getPhysRenderEngine(PhysRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsComponentTests, PrefabRoundTripPhysicsBody)
{
    iPhysicsTestGuard guard;

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_physics_test");
    iEntityPtr entity = scene->createEntity("phys_entity");
    entity->addComponent(new iTransformComponent(iaVector3d(0.0, 5.0, 0.0)));
    auto bodyComp = entity->addComponent(new iPhysicsBodyComponent());
    bodyComp->setMass(3.5);
    bodyComp->setLinearDamping(0.15);
    bodyComp->addSphere(2.0);
    bodyComp->addBox(1.0, 2.0, 3.0);

    const iEntityID entityID = entity->getID();

    const iaString tmpPath("/tmp/igor_test_physics.prefab");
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

    auto loadedComp = loadedScene->getEntity(entityID)->getComponent<iPhysicsBodyComponent>();
    IAUX_EXPECT_TRUE(loadedComp != nullptr);
    IAUX_EXPECT_NEAR(loadedComp->getMass(), 3.5, 1e-6);
    IAUX_EXPECT_NEAR(loadedComp->getLinearDamping(), 0.15, 1e-6);
    IAUX_EXPECT_EQUAL(loadedComp->getShapes().size(), 2u);

    iEntitySystemModule::getInstance().destroyScene(loadedScene);
}
