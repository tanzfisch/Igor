// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/physics/iPhysics.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/system/iTimer.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/resources/config/iConfig.h>

#include <chrono>
#include <fstream>
#include <cmath>
#include <thread>

using namespace igor;

namespace
{
    struct iCharacterTestGuard
    {
        bool _createdConfig = false;
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdPhysics = false;
        bool _createdEntityModule = false;

        iCharacterTestGuard()
        {
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
                _createdConfig = true;
            }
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
            iPhysics::getInstance().start();
        }

        ~iCharacterTestGuard()
        {
            iPhysics::getInstance().stop();
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdPhysics)
            {
                iPhysics::destroyInstance();
            }
        }

    };

    struct CharTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getCharTimer(CharTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct CharTimerAccess
    {
        friend typename Tag::type getCharTimer(Tag)
        {
            return Member;
        }
    };

    template struct CharTimerAccess<CharTimerTag, &igor::iTimer::_gameTime>;

    struct CharRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getCharRenderEngine(CharRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct CharRenderEngineAccess
    {
        friend typename Tag::type getCharRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct CharRenderEngineAccess<CharRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    struct CharPhysicsUpdateTag
    {
        typedef void (igor::iPhysics::*type)();
        friend type getCharPhysicsUpdate(CharPhysicsUpdateTag);
    };


    template <typename Tag, typename Tag::type Member>
    struct CharPhysicsUpdateAccessImpl
    {
        friend typename Tag::type getCharPhysicsUpdate(Tag)
        {
            return Member;
        }
    };

    template struct CharPhysicsUpdateAccessImpl<CharPhysicsUpdateTag, &igor::iPhysics::onUpdate>;

    static void tickCharacterScene()
    {
        auto gameTime = getCharTimer(CharTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 60.0);
        iEntitySystemModule::getInstance().onUpdate(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        (iPhysics::getInstance().*getCharPhysicsUpdate(CharPhysicsUpdateTag()))();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    struct iCharacterTestScene
    {
        iCharacterTestGuard _guard;
        iRenderEngine _renderEngine;
        iEntityScenePtr _scene = nullptr;
        std::vector<iEntityPtr> _entities;

        iCharacterTestScene()
        {
            _scene = iEntitySystemModule::getInstance().createScene("character_test_scene");
            _scene->*getCharRenderEngine(CharRenderEngineTag()) = &_renderEngine;
            iEntitySystemModule::getInstance().activateScene(_scene);
        }

        ~iCharacterTestScene()
        {
            for (auto entity : _entities)
            {
                entity->destroyComponent<iPhysicsBodyComponent>();
            }
            _scene->*getCharRenderEngine(CharRenderEngineTag()) = nullptr;
            iEntitySystemModule::getInstance().destroyScene(_scene);
        }

        iEntityPtr box(const iaVector3d &position, const iaVector3d &size, bool kinematic = false)
        {
            iEntityPtr entity = _scene->createEntity("box");
            entity->addComponent(new iTransformComponent(position));
            auto body = entity->addComponent(new iPhysicsBodyComponent());
            body->setKinematic(kinematic);
            body->addBox(size._x, size._y, size._z);
            body->finalizeCollision(false);
            _entities.push_back(entity);
            return entity;
        }

        iEntityPtr ground()
        {
            return box(iaVector3d(0.0, -0.5, 0.0), iaVector3d(40.0, 1.0, 40.0));
        }

        iEntityPtr character(const iaVector3d &position)
        {
            iEntityPtr entity = _scene->createEntity("character");
            entity->addComponent(new iTransformComponent(position));
            entity->addComponent(new iCharacterControllerComponent());
            return entity;
        }

        void init()
        {
            for (int i = 0; i < 2; ++i)
            {
                tickCharacterScene();
            }
        }

        iPhysicsSystem *physics()
        {
            return _scene->getSystem<iPhysicsSystem>();
        }
    };

    iaVector3d positionOf(iEntityPtr entity)
    {
        return entity->getComponent<iTransformComponent>()->getPosition();
    }

    void setPositionOf(iEntityPtr entity, const iaVector3d &position)
    {
        entity->getComponent<iTransformComponent>()->setPosition(position);
    }

    iCharacterControllerComponent *controllerOf(iEntityPtr entity)
    {
        return entity->getComponent<iCharacterControllerComponent>();
    }

    void walk(iEntityPtr character, const iaVector3d &step, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            controllerOf(character)->move(step);
            tickCharacterScene();
        }
    }
}

IAUX_TEST(KinematicBodyTests, DefaultsCopyAndPrefabRoundTrip)
{
    iCharacterTestGuard guard;
    iPhysicsBodyComponent component;
    IAUX_EXPECT_FALSE(component.isKinematic());
    component.setKinematic(true);
    IAUX_EXPECT_TRUE(component.isKinematic());

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("kinematic_prefab_scene");
    iEntityPtr entity = scene->createEntity("boat");
    entity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto body = entity->addComponent(new iPhysicsBodyComponent());
    body->setKinematic(true);
    body->addBox(1.0, 1.0, 1.0);
    const iEntityID id = entity->getID();

    const iaString path("/tmp/igor_test_kinematic.prefab");
    {
        std::ofstream stream("/tmp/igor_test_kinematic.prefab");
        const iaString text = iPrefabIO::serializeScene(scene);
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        stream << buffer.data();
    }
    iEntitySystemModule::getInstance().destroyScene(scene);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_SOURCE, path}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(loadPrefab != nullptr && loadPrefab->isValid());
    iEntityScenePtr loaded = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loaded != nullptr);
    auto loadedBody = loaded->getEntity(id)->getComponent<iPhysicsBodyComponent>();
    IAUX_EXPECT_TRUE(loadedBody != nullptr && loadedBody->isKinematic());
    iEntitySystemModule::getInstance().destroyScene(loaded);
}

IAUX_TEST(KinematicBodyTests, FollowsEntityTransformAndIsHitByRaycast)
{
    iCharacterTestScene test;
    iEntityPtr platform = test.box(iaVector3d(0.0, 0.0, 0.0), iaVector3d(4.0, 1.0, 4.0), true);
    auto body = platform->getComponent<iPhysicsBodyComponent>();
    test.init();
    IAUX_EXPECT_TRUE(body->isInitialized());
    IAUX_EXPECT_TRUE(iPhysics::getInstance().getBody(body->getBodyID())->isKinematic());

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));

    setPositionOf(platform, iaVector3d(6.0, 2.0, 0.0));
    for (int i = 0; i < 4; ++i)
    {
        tickCharacterScene();
    }

    IAUX_EXPECT_NEAR(positionOf(platform)._x, 6.0, 1e-6);
    IAUX_EXPECT_NEAR(positionOf(platform)._y, 2.0, 1e-6);

    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));
    const bool movedHit = test.physics()->raycast(iaVector3d(6, 7, 0), iaVector3d(6, -3, 0), hit);
    IAUX_EXPECT_TRUE(movedHit);
    if (movedHit)
    {
        IAUX_EXPECT_TRUE(hit._entityID == platform->getID());
        IAUX_EXPECT_NEAR(hit._position._y, 2.5, 1e-3);
    }

    iaMatrixd bodyMatrix;
    iPhysics::getInstance().getBody(body->getBodyID())->getMatrix(bodyMatrix);
    IAUX_EXPECT_NEAR(bodyMatrix._pos._x, 6.0, 1e-6);
    IAUX_EXPECT_NEAR(bodyMatrix._pos._y, 2.0, 1e-6);
}

IAUX_TEST(KinematicBodyTests, DynamicBodyRestsOnKinematicBody)
{
    iCharacterTestScene test;
    test.box(iaVector3d(0.0, 0.0, 0.0), iaVector3d(6.0, 1.0, 6.0), true);
    iEntityPtr sphere = test._scene->createEntity("sphere");
    sphere->addComponent(new iTransformComponent(iaVector3d(0.0, 3.0, 0.0)));
    auto sphereBody = sphere->addComponent(new iPhysicsBodyComponent());
    sphereBody->setMass(1.0);
    sphereBody->addSphere(0.5);
    sphereBody->finalizeCollision(false);
    sphereBody->setForceAndTorqueDelegate(iApplyForceAndTorqueDelegate([](iPhysicsBody *b, float64)
                                                                     { b->setForce(iaVector3d(0.0, -9.81 * b->getMass(), 0.0)); }));
    test._entities.push_back(sphere);

    for (int i = 0; i < 240; ++i)
    {
        tickCharacterScene();
    }

    const float64 y = positionOf(sphere)._y;
    IAUX_EXPECT_TRUE(y > 0.8);
    IAUX_EXPECT_TRUE(y < 1.3);
}

IAUX_TEST(CharacterControllerTests, DefaultsCopyAndPrefabRoundTrip)
{
    iCharacterTestGuard guard;
    iCharacterControllerComponent component;
    IAUX_EXPECT_EQUAL(iCharacterControllerComponent::getTypeName(), "igor_character_controller_component");
    IAUX_EXPECT_NEAR(component.getRadius(), 0.35, 1e-9);
    IAUX_EXPECT_NEAR(component.getHeight(), 1.8, 1e-9);
    IAUX_EXPECT_NEAR(component.getMaxSlopeAngle(), M_PI * 0.25, 1e-9);
    IAUX_EXPECT_NEAR(component.getStepHeight(), 0.35, 1e-9);
    IAUX_EXPECT_NEAR(component.getSkinWidth(), 0.02, 1e-9);
    IAUX_EXPECT_FALSE(component.isGrounded());

    component.setRadius(0.4);
    component.setHeight(2.0);
    component.setMaxSlopeAngle(0.6);
    component.setStepHeight(0.5);
    component.setSkinWidth(0.03);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("character_prefab_scene");
    iEntityPtr entity = scene->createEntity("pilot");
    entity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto controller = entity->addComponent(new iCharacterControllerComponent());
    controller->setRadius(0.3);
    controller->setStepHeight(0.4);
    const iEntityID id = entity->getID();

    const iaString path("/tmp/igor_test_character.prefab");
    {
        std::ofstream stream("/tmp/igor_test_character.prefab");
        const iaString text = iPrefabIO::serializeScene(scene);
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        stream << buffer.data();
    }
    iEntitySystemModule::getInstance().destroyScene(scene);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_SOURCE, path}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(loadPrefab != nullptr && loadPrefab->isValid());
    iEntityScenePtr loaded = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    auto loadedController = loaded->getEntity(id)->getComponent<iCharacterControllerComponent>();
    IAUX_EXPECT_TRUE(loadedController != nullptr);
    if (loadedController != nullptr)
    {
        IAUX_EXPECT_NEAR(loadedController->getRadius(), 0.3, 1e-9);
        IAUX_EXPECT_NEAR(loadedController->getStepHeight(), 0.4, 1e-9);
        IAUX_EXPECT_NEAR(loadedController->getHeight(), 1.8, 1e-9);
    }
    iEntitySystemModule::getInstance().destroyScene(loaded);
}

IAUX_TEST(CharacterControllerTests, FallsAndSnapsToFlatGround)
{
    iCharacterTestScene test;
    iEntityPtr ground = test.ground();
    iEntityPtr character = test.character(iaVector3d(0.0, 3.0, 0.0));
    test.init();

    auto controller = controllerOf(character);
    IAUX_EXPECT_FALSE(controller->isGrounded());
    walk(character, iaVector3d(0.0, -0.1, 0.0), 40);

    const iaVector3d p = positionOf(character);
    IAUX_EXPECT_TRUE(controller->isGrounded());
    IAUX_EXPECT_NEAR(p._y, 0.9, 0.05);
    IAUX_EXPECT_NEAR(controller->getGroundNormal()._y, 1.0, 1e-3);
    IAUX_EXPECT_TRUE(controller->getGroundEntity() == ground->getID());
    IAUX_EXPECT_NEAR(controller->getGroundPoint()._y, 0.0, 0.03);

    walk(character, iaVector3d(0.2, -0.05, 0.0), 10);
    IAUX_EXPECT_TRUE(controller->isGrounded());
    IAUX_EXPECT_NEAR(positionOf(character)._y, 0.9, 0.05);
    IAUX_EXPECT_NEAR(positionOf(character)._x, 2.0, 0.05);
}

IAUX_TEST(CharacterControllerTests, SlidesAlongVerticalWallWithoutPenetrating)
{
    iCharacterTestScene test;
    test.ground();
    iEntityPtr wall = test.box(iaVector3d(3.0, 2.0, 0.0), iaVector3d(1.0, 4.0, 20.0));
    iEntityPtr character = test.character(iaVector3d(0.0, 0.95, 0.0));
    test.init();

    auto controller = controllerOf(character);
    walk(character, iaVector3d(0.0, -0.1, 0.0), 5);
    IAUX_EXPECT_TRUE(controller->isGrounded());

    walk(character, iaVector3d(0.15, -0.05, 0.1), 40);
    const iaVector3d p = positionOf(character);
    IAUX_EXPECT_TRUE(p._x <= 2.5 - 0.35 + 0.005);
    IAUX_EXPECT_TRUE(p._x >= 2.5 - 0.35 - 0.05);
    IAUX_EXPECT_TRUE(p._z > 3.0);
    IAUX_EXPECT_TRUE(controller->isGrounded());

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(test.physics()->raycast(iaVector3d(p._x, p._y, p._z), iaVector3d(4.0, p._y, p._z), hit));
    IAUX_EXPECT_TRUE(hit._entityID == wall->getID());
}

IAUX_TEST(CharacterControllerTests, ClimbsLowStepAndStopsAtHighStep)
{
    iCharacterTestScene test;
    test.ground();
    test.box(iaVector3d(3.0, 0.125, 0.0), iaVector3d(2.0, 0.25, 6.0));
    test.box(iaVector3d(3.0, 0.4, 10.0), iaVector3d(2.0, 0.8, 6.0));
    iEntityPtr low = test.character(iaVector3d(0.0, 0.95, 0.0));
    iEntityPtr high = test.character(iaVector3d(0.0, 0.95, 10.0));
    test.init();

    walk(low, iaVector3d(0.0, -0.1, 0.0), 5);
    walk(high, iaVector3d(0.0, -0.1, 0.0), 5);
    walk(low, iaVector3d(0.1, -0.05, 0.0), 40);
    walk(high, iaVector3d(0.1, -0.05, 0.0), 40);

    const iaVector3d lp = positionOf(low);
    const iaVector3d hp = positionOf(high);
    IAUX_EXPECT_TRUE(lp._x > 2.5);
    IAUX_EXPECT_NEAR(lp._y, 0.25 + 0.9, 0.06);
    IAUX_EXPECT_TRUE(controllerOf(low)->isGrounded());

    IAUX_EXPECT_TRUE(hp._x <= 2.0 - 0.35 + 0.01);
    IAUX_EXPECT_NEAR(hp._y, 0.9, 0.06);
}

IAUX_TEST(CharacterControllerTests, ClimbsGentleSlopeAndIsBlockedBySteepSlope)
{
    iCharacterTestScene test;
    test.ground();

    auto ramp = [&](float64 z, float64 angle)
    {
        const float32 slope = static_cast<float32>(std::tan(angle));
        iMeshBuilder builder;
        builder.addVertex(iaVector3f(-2.0f, -2.0f * slope, -3.0f));
        builder.addVertex(iaVector3f(-2.0f, -2.0f * slope, 3.0f));
        builder.addVertex(iaVector3f(8.0f, 8.0f * slope, 3.0f));
        builder.addVertex(iaVector3f(8.0f, 8.0f * slope, -3.0f));
        builder.addTriangle(0, 1, 2);
        builder.addTriangle(0, 2, 3);
        builder.calcNormals();
        iEntityPtr entity = test._scene->createEntity("ramp");
        entity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, z)));
        auto body = entity->addComponent(new iPhysicsBodyComponent());
        body->addMesh(builder.createMesh());
        body->finalizeCollision(false);
        test._entities.push_back(entity);
        return entity;
    };

    const float64 gentle = 25.0 * M_PI / 180.0;
    const float64 steep = 60.0 * M_PI / 180.0;
    ramp(0.0, gentle);
    ramp(10.0, steep);

    iEntityPtr gentleCharacter = test.character(iaVector3d(0.0, 0.95, 0.0));
    iEntityPtr steepCharacter = test.character(iaVector3d(0.0, 0.95, 10.0));
    test.init();

    walk(gentleCharacter, iaVector3d(0.0, -0.1, 0.0), 5);
    walk(steepCharacter, iaVector3d(0.0, -0.1, 0.0), 5);
    walk(gentleCharacter, iaVector3d(0.1, -0.05, 0.0), 50);
    walk(steepCharacter, iaVector3d(0.1, -0.05, 0.0), 50);

    const iaVector3d gp = positionOf(gentleCharacter);
    const iaVector3d sp = positionOf(steepCharacter);
    IAUX_EXPECT_TRUE(gp._x > 3.0);
    IAUX_EXPECT_TRUE(gp._y > 1.3);
    IAUX_EXPECT_TRUE(controllerOf(gentleCharacter)->isGrounded());

    IAUX_EXPECT_TRUE(sp._y < 1.3);
    IAUX_EXPECT_TRUE(sp._x < gp._x - 1.0);
}

IAUX_TEST(CharacterControllerTests, RidesMovingKinematicPlatform)
{
    iCharacterTestScene test;
    iEntityPtr platform = test.box(iaVector3d(0.0, 0.0, 0.0), iaVector3d(6.0, 1.0, 6.0), true);
    iEntityPtr character = test.character(iaVector3d(0.0, 3.0, 0.0));
    test.init();

    auto controller = controllerOf(character);
    walk(character, iaVector3d(0.0, -0.1, 0.0), 40);
    IAUX_EXPECT_TRUE(controller->isGrounded());
    IAUX_EXPECT_TRUE(controller->getGroundEntity() == platform->getID());

    for (int i = 1; i <= 20; ++i)
    {
        setPositionOf(platform, iaVector3d(0.1 * i, 0.0, 0.0));
        tickCharacterScene();
        controller->move(iaVector3d(0.0, -0.05, 0.0));
    }

    iaVector3d p = positionOf(character);
    IAUX_EXPECT_NEAR(p._x, 2.0, 0.05);
    IAUX_EXPECT_NEAR(p._y, 1.4, 0.06);
    IAUX_EXPECT_TRUE(controller->isGrounded());

    for (int i = 1; i <= 10; ++i)
    {
        setPositionOf(platform, iaVector3d(2.0, 0.05 * i, 0.0));
        tickCharacterScene();
        controller->move(iaVector3d(0.0, -0.05, 0.0));
    }
    p = positionOf(character);
    IAUX_EXPECT_NEAR(p._y, 1.9, 0.06);
}

IAUX_TEST(CharacterControllerTests, SnapsToGroundWalkingDownGentleSlope)
{
    iCharacterTestScene test;
    const float32 slope = static_cast<float32>(std::tan(25.0 * M_PI / 180.0));
    iMeshBuilder builder;
    builder.addVertex(iaVector3f(-8.0f, 8.0f * slope, -3.0f));
    builder.addVertex(iaVector3f(-8.0f, 8.0f * slope, 3.0f));
    builder.addVertex(iaVector3f(8.0f, -8.0f * slope, 3.0f));
    builder.addVertex(iaVector3f(8.0f, -8.0f * slope, -3.0f));
    builder.addTriangle(0, 1, 2);
    builder.addTriangle(0, 2, 3);
    builder.calcNormals();
    iEntityPtr ramp = test._scene->createEntity("ramp");
    ramp->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto body = ramp->addComponent(new iPhysicsBodyComponent());
    body->addMesh(builder.createMesh());
    body->finalizeCollision(false);
    test._entities.push_back(ramp);

    iEntityPtr character = test.character(iaVector3d(-3.0, 3.0 * std::tan(25.0 * M_PI / 180.0) + 0.95, 0.0));
    test.init();
    auto controller = controllerOf(character);
    walk(character, iaVector3d(0.0, -0.05, 0.0), 5);
    IAUX_EXPECT_TRUE(controller->isGrounded());

    int airborne = 0;
    for (int i = 0; i < 40; ++i)
    {
        controller->move(iaVector3d(0.1, 0.0, 0.0));
        tickCharacterScene();
        if (!controller->isGrounded())
        {
            airborne++;
        }
    }
    const iaVector3d p = positionOf(character);
    IAUX_EXPECT_TRUE(p._x > 0.0);
    IAUX_EXPECT_EQUAL(airborne, 0);
    IAUX_EXPECT_TRUE(controller->isGrounded());
}
