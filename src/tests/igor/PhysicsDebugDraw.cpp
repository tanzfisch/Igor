// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/systems/iPhysicsDebugRenderSystem.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/physics/iPhysics.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/renderer/iView.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/system/iTimer.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    struct iPhysicsDebugTestGuard
    {
        bool _createdConfig = false;
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdPhysics = false;
        bool _createdEntityModule = false;

        iPhysicsDebugTestGuard()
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
        }

        ~iPhysicsDebugTestGuard()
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
            if (_createdConfig)
            {
                iConfig::destroyInstance();
            }
        }
    };

    struct PhysicsDebugRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct PhysicsDebugRenderEngineAccess
    {
        friend typename Tag::type getPhysicsDebugRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct PhysicsDebugRenderEngineAccess<PhysicsDebugRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    struct PhysicsDebugTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getPhysicsDebugTimer(PhysicsDebugTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct PhysicsDebugTimerAccess
    {
        friend typename Tag::type getPhysicsDebugTimer(Tag)
        {
            return Member;
        }
    };

    template struct PhysicsDebugTimerAccess<PhysicsDebugTimerTag, &igor::iTimer::_gameTime>;

    void tickPhysicsDebugScene()
    {
        auto gameTime = getPhysicsDebugTimer(PhysicsDebugTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
        iEntitySystemModule::getInstance().onUpdate(true);
    }

    iMeshPtr createDebugQuadMesh(float32 size)
    {
        iMeshBuilder builder;
        const float32 h = size * 0.5f;
        builder.addVertex(iaVector3f(-h, 0.0f, -h));
        builder.addVertex(iaVector3f(-h, 0.0f, h));
        builder.addVertex(iaVector3f(h, 0.0f, h));
        builder.addVertex(iaVector3f(h, 0.0f, -h));
        builder.addTriangle(0, 1, 2);
        builder.addTriangle(0, 2, 3);
        builder.calcNormals();
        return builder.createMesh();
    }

    struct iLineBounds
    {
        iaVector3d _min = iaVector3d(1.0e30, 1.0e30, 1.0e30);
        iaVector3d _max = iaVector3d(-1.0e30, -1.0e30, -1.0e30);

        void add(const iaVector3d &point)
        {
            _min._x = std::min(_min._x, point._x);
            _min._y = std::min(_min._y, point._y);
            _min._z = std::min(_min._z, point._z);
            _max._x = std::max(_max._x, point._x);
            _max._y = std::max(_max._y, point._y);
            _max._z = std::max(_max._z, point._z);
        }
    };

    iLineBounds boundsOf(const std::vector<iPhysicsDebugLine> &lines)
    {
        iLineBounds bounds;
        for (const auto &line : lines)
        {
            bounds.add(line._start);
            bounds.add(line._end);
        }
        return bounds;
    }
}

IAUX_TEST(PhysicsDebugDrawTests, BoxColliderLinesMatchBoxExtents)
{
    iPhysicsDebugTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_debug_box_scene");
    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    if (scene->getSystem(iTransformSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iTransformSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsSystem::getTypeName());
    }

    iEntityPtr box = scene->createEntity("box");
    box->addComponent(new iTransformComponent(iaVector3d(10.0, 0.0, 0.0)));
    auto bodyComp = box->addComponent(new iPhysicsBodyComponent());
    bodyComp->addBox(2.0, 4.0, 6.0);
    bodyComp->finalizeCollision(false);

    tickPhysicsDebugScene();
    IAUX_EXPECT_TRUE(bodyComp->isInitialized());

    std::vector<iPhysicsDebugLine> lines;
    IAUX_EXPECT_TRUE(iPhysics::getInstance().getCollisionDebugLines(bodyComp->getBodyID(), lines));
    IAUX_EXPECT_TRUE(lines.size() >= 12);

    const iLineBounds bounds = boundsOf(lines);
    IAUX_EXPECT_NEAR(bounds._min._x, 9.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._max._x, 11.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._min._y, -2.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._max._y, 2.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._min._z, -3.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._max._z, 3.0, 1e-4);

    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsDebugDrawTests, UnknownBodyHasNoLines)
{
    iPhysicsDebugTestGuard guard;

    std::vector<iPhysicsDebugLine> lines;
    IAUX_EXPECT_FALSE(iPhysics::getInstance().getCollisionDebugLines(iPhysicsBody::INVALID_PHYSICSBODY_ID, lines));
    IAUX_EXPECT_TRUE(lines.empty());
}

IAUX_TEST(PhysicsDebugDrawTests, OffsetShapeIsPlacedAtItsOffset)
{
    iPhysicsDebugTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_debug_offset_scene");
    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    if (scene->getSystem(iTransformSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iTransformSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsSystem::getTypeName());
    }

    iEntityPtr box = scene->createEntity("box");
    box->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto bodyComp = box->addComponent(new iPhysicsBodyComponent());
    iaMatrixd offset;
    offset._pos = iaVector3d(0.0, 5.0, 0.0);
    bodyComp->addBox(2.0, 2.0, 2.0, offset);
    bodyComp->finalizeCollision(false);

    tickPhysicsDebugScene();

    std::vector<iPhysicsDebugLine> lines;
    IAUX_EXPECT_TRUE(iPhysics::getInstance().getCollisionDebugLines(bodyComp->getBodyID(), lines));
    const iLineBounds bounds = boundsOf(lines);
    IAUX_EXPECT_NEAR(bounds._min._y, 4.0, 1e-4);
    IAUX_EXPECT_NEAR(bounds._max._y, 6.0, 1e-4);

    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsDebugDrawTests, CompoundColliderContainsAllShapes)
{
    iPhysicsDebugTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_debug_compound_scene");
    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    if (scene->getSystem(iTransformSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iTransformSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsSystem::getTypeName());
    }

    iEntityPtr body = scene->createEntity("compound");
    body->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto bodyComp = body->addComponent(new iPhysicsBodyComponent());
    iaMatrixd left;
    left._pos = iaVector3d(-5.0, 0.0, 0.0);
    iaMatrixd right;
    right._pos = iaVector3d(5.0, 0.0, 0.0);
    bodyComp->addBox(2.0, 2.0, 2.0, left);
    bodyComp->addSphere(1.0, right);
    bodyComp->finalizeCollision(false);

    tickPhysicsDebugScene();

    std::vector<iPhysicsDebugLine> lines;
    IAUX_EXPECT_TRUE(iPhysics::getInstance().getCollisionDebugLines(bodyComp->getBodyID(), lines));
    const iLineBounds bounds = boundsOf(lines);
    IAUX_EXPECT_NEAR(bounds._min._x, -6.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._x, 6.0, 1e-3);

    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsDebugDrawTests, MeshColliderLinesFollowMeshAndScale)
{
    iPhysicsDebugTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_debug_mesh_scene");
    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    if (scene->getSystem(iTransformSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iTransformSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsSystem::getTypeName());
    }

    iEntityPtr body = scene->createEntity("mesh");
    body->addComponent(new iTransformComponent(iaVector3d(0.0, 3.0, 0.0), iaQuaterniond(), iaVector3d(2.0, 2.0, 2.0)));
    auto bodyComp = body->addComponent(new iPhysicsBodyComponent());
    bodyComp->addMesh(createDebugQuadMesh(4.0f));
    bodyComp->finalizeCollision(false);

    tickPhysicsDebugScene();
    IAUX_EXPECT_TRUE(bodyComp->isInitialized());

    std::vector<iPhysicsDebugLine> lines;
    IAUX_EXPECT_TRUE(iPhysics::getInstance().getCollisionDebugLines(bodyComp->getBodyID(), lines));
    IAUX_EXPECT_FALSE(lines.empty());
    const iLineBounds bounds = boundsOf(lines);
    IAUX_EXPECT_NEAR(bounds._min._x, -4.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._x, 4.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._min._z, -4.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._z, 4.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._min._y, 3.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._y, 3.0, 1e-3);

    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsDebugDrawTests, SceneCollectsBodiesAndCharacterControllers)
{
    iPhysicsDebugTestGuard guard;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("physics_debug_scene_collect");
    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    if (scene->getSystem(iTransformSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iTransformSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsSystem::getTypeName());
    }
    if (scene->getSystem(iPhysicsDebugRenderSystem::getTypeName()) == nullptr)
    {
        scene->addSystem(iPhysicsDebugRenderSystem::getTypeName());
    }

    iEntityPtr box = scene->createEntity("box");
    box->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto bodyComp = box->addComponent(new iPhysicsBodyComponent());
    bodyComp->addBox(2.0, 2.0, 2.0);
    bodyComp->finalizeCollision(false);

    iEntityPtr character = scene->createEntity("character");
    character->addComponent(new iTransformComponent(iaVector3d(20.0, 0.0, 0.0)));
    auto controller = character->addComponent(new iCharacterControllerComponent());
    controller->setRadius(0.5);
    controller->setHeight(2.0);

    tickPhysicsDebugScene();

    auto debugSystem = scene->getSystem<iPhysicsDebugRenderSystem>();
    IAUX_EXPECT_TRUE(debugSystem != nullptr);

    std::vector<iPhysicsDebugLine> lines;
    debugSystem->appendDebugLines(lines);
    IAUX_EXPECT_FALSE(lines.empty());

    const iLineBounds bounds = boundsOf(lines);
    IAUX_EXPECT_NEAR(bounds._min._x, -1.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._x, 20.5, 1e-3);
    IAUX_EXPECT_NEAR(bounds._max._y, 1.0, 1e-3);
    IAUX_EXPECT_NEAR(bounds._min._y, -1.0, 1e-3);

    scene->*getPhysicsDebugRenderEngine(PhysicsDebugRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(PhysicsDebugDrawTests, ViewColliderVisibilityDefaultsOffAndToggles)
{
    iView view;
    IAUX_EXPECT_FALSE(view.isPhysicsCollidersVisible());
    view.setPhysicsCollidersVisible(true);
    IAUX_EXPECT_TRUE(view.isPhysicsCollidersVisible());
    view.setPhysicsCollidersVisible(false);
    IAUX_EXPECT_FALSE(view.isPhysicsCollidersVisible());
}
