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
#include <igor/resources/iResourceManager.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/system/iTimer.h>

#include <atomic>
#include <cmath>
#include <functional>
#include <thread>
#include <vector>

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
    iMeshPtr createPlaneMesh(float64 slope = 0.0)
    {
        iMeshBuilder builder;
        builder.addVertex(iaVector3f(-10.0f, static_cast<float32>(-10.0 * slope), -10.0f));
        builder.addVertex(iaVector3f(-10.0f, static_cast<float32>(-10.0 * slope), 10.0f));
        builder.addVertex(iaVector3f(10.0f, static_cast<float32>(10.0 * slope), 10.0f));
        builder.addVertex(iaVector3f(10.0f, static_cast<float32>(10.0 * slope), -10.0f));
        builder.addTriangle(0, 1, 2);
        builder.addTriangle(0, 2, 3);
        builder.calcNormals();
        return builder.createMesh();
    }

    struct iQueryTestScene
    {
        iPhysicsTestGuard _guard;
        iRenderEngine _renderEngine;
        iEntityScenePtr _scene = nullptr;

        iQueryTestScene()
        {
            _scene = createScene("physics_query_test_scene");
            iEntitySystemModule::getInstance().activateScene(_scene);
        }

        ~iQueryTestScene()
        {
            for (auto entity : _entities)
            {
                entity->destroyComponent<iPhysicsBodyComponent>();
            }

            for (auto scene : _scenes)
            {
                scene->*getPhysRenderEngine(PhysRenderEngineTag()) = nullptr;
                iEntitySystemModule::getInstance().destroyScene(scene);
            }
        }

        iEntityScenePtr createScene(const char *name)
        {
            iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene(name);
            scene->*getPhysRenderEngine(PhysRenderEngineTag()) = &_renderEngine;
            for (const auto &system : {iTransformSystem::getTypeName(), iPhysicsSystem::getTypeName()})
            {
                if (scene->getSystem(system) == nullptr)
                {
                    scene->addSystem(system);
                }
            }
            _scenes.push_back(scene);
            return scene;
        }

        iEntityPtr add(iEntityScenePtr scene, const iaVector3d &position, const std::function<void(iPhysicsBodyComponent *)> &setup, float64 mass = 0.0)
        {
            iEntityPtr entity = scene->createEntity("body");
            entity->addComponent(new iTransformComponent(position));
            auto body = entity->addComponent(new iPhysicsBodyComponent());
            body->setMass(mass);
            setup(body);
            body->finalizeCollision(false);
            _entities.push_back(entity);
            return entity;
        }

        iEntityPtr box(const iaVector3d &position, const iaVector3d &size = iaVector3d(2.0, 2.0, 2.0))
        {
            return add(_scene, position, [size](iPhysicsBodyComponent *body)
                       { body->addBox(size._x, size._y, size._z); });
        }

        iEntityPtr ground()
        {
            return box(iaVector3d(0.0, -0.5, 0.0), iaVector3d(20.0, 1.0, 20.0));
        }

        iEntityPtr mesh(const iaVector3d &position, float64 slope = 0.0)
        {
            return add(_scene, position, [slope](iPhysicsBodyComponent *body)
                       { body->addMesh(createPlaneMesh(slope)); });
        }

        bool init()
        {
            tickPhysicsScene();
            bool initialized = true;
            for (auto entity : _entities)
            {
                auto body = entity->getComponent<iPhysicsBodyComponent>();
                if (!body->isInitialized())
                {
                    body->initPhysicsBody(entity, entity->getComponent<iTransformComponent>()->getWorldMatrix());
                }
                initialized = initialized && body->isInitialized();
            }
            return initialized;
        }

        iPhysicsSystem *physics()
        {
            return _scene->getSystem<iPhysicsSystem>();
        }

        std::vector<iEntityScenePtr> _scenes;
        std::vector<iEntityPtr> _entities;
    };
}

IAUX_TEST(PhysicsQueryTests, EmptyWorldAndMiss)
{
    iQueryTestScene test;
    iPhysicsHit hit;
    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));
    IAUX_EXPECT_TRUE(test.physics()->raycastAll(iaVector3d(0, 5, 0), iaVector3d(0, -5, 0)).empty());
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.5), iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));

    test.box(iaVector3d(0, 0, 0));
    IAUX_EXPECT_TRUE(test.init());

    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(5, 5, 0), iaVector3d(5, -5, 0), hit));
    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, 2, 0), hit));
    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, 5, 0), hit));
    IAUX_EXPECT_TRUE(test.physics()->raycastAll(iaVector3d(5, 5, 0), iaVector3d(5, -5, 0)).empty());
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.5), iaVector3d(0, 5, 0), iaVector3d(0, 2, 0), hit));
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.5), iaVector3d(5, 5, 0), iaVector3d(5, -5, 0), hit));
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.0), iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));
}

IAUX_TEST(PhysicsQueryTests, RaycastReturnsClosestHit)
{
    iQueryTestScene test;
    iEntityPtr lower = test.box(iaVector3d(0, 0, 0));
    iEntityPtr upper = test.box(iaVector3d(0, 4, 0));
    iEntityPtr middle = test.add(test._scene, iaVector3d(0, -4, 0), [](iPhysicsBodyComponent *body)
                                { body->addSphere(1.0); });
    IAUX_EXPECT_TRUE(test.init());

    iPhysicsHit hit;
    const bool found = test.physics()->raycast(iaVector3d(0, 10, 0), iaVector3d(0, -10, 0), hit);
    IAUX_EXPECT_TRUE(found);
    IAUX_EXPECT_TRUE(hit._entityID == upper->getID());
    IAUX_EXPECT_NEAR(hit._position._x, 0.0, 1e-4);
    IAUX_EXPECT_NEAR(hit._position._y, 5.0, 1e-4);
    IAUX_EXPECT_NEAR(hit._position._z, 0.0, 1e-4);
    IAUX_EXPECT_NEAR(hit._distance, 5.0, 1e-4);
    IAUX_EXPECT_NEAR(hit._fraction, 0.25, 1e-4);

    const auto all = test.physics()->raycastAll(iaVector3d(0, 10, 0), iaVector3d(0, -10, 0));
    IAUX_EXPECT_EQUAL(all.size(), 3u);
    if (all.size() == 3)
    {
        IAUX_EXPECT_TRUE(all[0]._entityID == upper->getID());
        IAUX_EXPECT_TRUE(all[1]._entityID == lower->getID());
        IAUX_EXPECT_TRUE(all[2]._entityID == middle->getID());
        IAUX_EXPECT_NEAR(all[1]._position._y, 1.0, 1e-4);
        IAUX_EXPECT_NEAR(all[2]._position._y, -3.0, 1e-4);
    }
}

IAUX_TEST(PhysicsQueryTests, RaycastNormals)
{
    iQueryTestScene test;
    test.box(iaVector3d(0, 0, 0));
    test.mesh(iaVector3d(40, 0, 0), 1.0);
    IAUX_EXPECT_TRUE(test.init());

    struct Sample
    {
        iaVector3d _from;
        iaVector3d _normal;
    };

    const std::vector<Sample> samples = {
        {iaVector3d(0, 5, 0), iaVector3d(0, 1, 0)},
        {iaVector3d(0, -5, 0), iaVector3d(0, -1, 0)},
        {iaVector3d(5, 0, 0), iaVector3d(1, 0, 0)},
        {iaVector3d(-5, 0, 0), iaVector3d(-1, 0, 0)},
        {iaVector3d(0, 0, 5), iaVector3d(0, 0, 1)},
        {iaVector3d(0, 0, -5), iaVector3d(0, 0, -1)}};

    for (const auto &sample : samples)
    {
        iPhysicsHit hit;
        IAUX_EXPECT_TRUE(test.physics()->raycast(sample._from, iaVector3d(0, 0, 0), hit));
        IAUX_EXPECT_NEAR(hit._normal._x, sample._normal._x, 1e-4);
        IAUX_EXPECT_NEAR(hit._normal._y, sample._normal._y, 1e-4);
        IAUX_EXPECT_NEAR(hit._normal._z, sample._normal._z, 1e-4);
    }

    iPhysicsHit meshHit;
    IAUX_EXPECT_TRUE(test.physics()->raycast(iaVector3d(41, 5, 2), iaVector3d(41, -5, 2), meshHit));
    IAUX_EXPECT_NEAR(meshHit._position._y, 1.0, 1e-3);
    IAUX_EXPECT_NEAR(meshHit._normal._x, -std::sqrt(0.5), 1e-3);
    IAUX_EXPECT_NEAR(meshHit._normal._y, std::sqrt(0.5), 1e-3);
    IAUX_EXPECT_NEAR(meshHit._normal._z, 0.0, 1e-3);
}

IAUX_TEST(PhysicsQueryTests, FiltersIgnoreEntities)
{
    iQueryTestScene test;
    iEntityPtr upper = test.box(iaVector3d(0, 4, 0));
    iEntityPtr lower = test.box(iaVector3d(0, 0, 0));
    iEntityPtr compound = test.add(test._scene, iaVector3d(0, 8, 0), [](iPhysicsBodyComponent *body)
                                   {
                                       body->addBox(2.0, 1.0, 2.0);
                                       iaMatrixd offset;
                                       offset.translate(iaVector3d(0.0, 0.5, 0.0));
                                       body->addSphere(1.0, offset);
                                   });
    IAUX_EXPECT_TRUE(test.init());

    const iaVector3d from(0, 12, 0);
    const iaVector3d to(0, -5, 0);
    iPhysicsHit hit;

    iPhysicsQueryFilter filter;
    filter._ignoreEntities = {compound->getID(), upper->getID()};

    IAUX_EXPECT_TRUE(test.physics()->raycast(from, to, hit, filter));
    IAUX_EXPECT_TRUE(hit._entityID == lower->getID());
    auto all = test.physics()->raycastAll(from, to, filter);
    IAUX_EXPECT_EQUAL(all.size(), 1u);

    const auto sphere = iPhysicsCastShape::createSphere(0.5);
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == compound->getID());
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, from, to, hit, filter));
    IAUX_EXPECT_TRUE(hit._entityID == lower->getID());

    const iEntityID upperID = upper->getID();
    iPhysicsQueryFilter predicate;
    predicate._predicate = [upperID](iEntityID entity)
    {
        return entity == upperID;
    };
    IAUX_EXPECT_TRUE(test.physics()->raycast(from, to, hit, predicate));
    IAUX_EXPECT_TRUE(hit._entityID == upperID);
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, from, to, hit, predicate));
    IAUX_EXPECT_TRUE(hit._entityID == upperID);
    all = test.physics()->raycastAll(from, to, predicate);
    IAUX_EXPECT_EQUAL(all.size(), 1u);

    filter._predicate = predicate._predicate;
    IAUX_EXPECT_FALSE(test.physics()->raycast(from, to, hit, filter));
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(sphere, from, to, hit, filter));
}

IAUX_TEST(PhysicsQueryTests, QueriesAreLimitedToOwnSceneAndRemoveInactiveBodies)
{
    iQueryTestScene test;
    iEntityScenePtr other = test.createScene("physics_query_other_scene");
    iEntityPtr otherBox = test.add(other, iaVector3d(0, 4, 0), [](iPhysicsBodyComponent *body)
                                   { body->addBox(2.0, 2.0, 2.0); });
    iEntityPtr ownBox = test.box(iaVector3d(0, 0, 0));
    IAUX_EXPECT_TRUE(test.init());

    const iaVector3d from(0, 10, 0);
    const iaVector3d to(0, -10, 0);
    const auto sphere = iPhysicsCastShape::createSphere(0.5);
    iPhysicsHit hit;

    IAUX_EXPECT_TRUE(test.physics()->raycast(from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == ownBox->getID());
    IAUX_EXPECT_EQUAL(test.physics()->raycastAll(from, to).size(), 1u);
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == ownBox->getID());

    IAUX_EXPECT_TRUE(other->getSystem<iPhysicsSystem>()->raycast(from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == otherBox->getID());

    ownBox->setActive(false);
    tickPhysicsScene();
    IAUX_EXPECT_FALSE(test.physics()->raycast(from, to, hit));
    IAUX_EXPECT_FALSE(test.physics()->shapeCast(sphere, from, to, hit));
}

IAUX_TEST(PhysicsQueryTests, SweepGroundBox)
{
    iQueryTestScene test;
    iEntityPtr ground = test.ground();
    IAUX_EXPECT_TRUE(test.init());

    const iaVector3d from(1, 5, 1);
    const iaVector3d to(1, -5, 1);
    iPhysicsHit hit;

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(1.0), from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == ground->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.4, 0.01);
    IAUX_EXPECT_NEAR(hit._distance, 4.0, 0.1);
    IAUX_EXPECT_NEAR(hit._position._y, 0.0, 0.02);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createCapsule(0.5, 2.0), from, to, hit));
    IAUX_EXPECT_TRUE(hit._entityID == ground->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.4, 0.01);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);

    auto lyingCapsule = iPhysicsCastShape::createCapsule(0.5, 2.0);
    lyingCapsule._rotation.rotate(std::acos(-1.0) * 0.5, iaAxis::Z);
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(lyingCapsule, from, to, hit));
    IAUX_EXPECT_NEAR(hit._fraction, 0.45, 0.01);

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createBox(iaVector3d(2.0, 1.0, 2.0)), from, to, hit));
    IAUX_EXPECT_NEAR(hit._fraction, 0.45, 0.01);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);
}

IAUX_TEST(PhysicsQueryTests, SweepReturnsFirstHitAndHandlesInitialOverlap)
{
    iQueryTestScene test;
    test.box(iaVector3d(10, 0, 0));
    iEntityPtr nearWall = test.box(iaVector3d(5, 0, 0));
    IAUX_EXPECT_TRUE(test.init());

    const auto sphere = iPhysicsCastShape::createSphere(0.5);
    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, iaVector3d(0, 0, 0), iaVector3d(14, 0, 0), hit));
    IAUX_EXPECT_TRUE(hit._entityID == nearWall->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.25, 0.01);
    IAUX_EXPECT_NEAR(hit._normal._x, -1.0, 0.01);

    iPhysicsHit overlap;
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(sphere, iaVector3d(3.8, 0, 0), iaVector3d(8, 0, 0), overlap));
    IAUX_EXPECT_TRUE(overlap._entityID == nearWall->getID());
    IAUX_EXPECT_NEAR(overlap._fraction, 0.0, 1e-6);
}

IAUX_TEST(PhysicsQueryTests, SweepAgainstMesh)
{
    iQueryTestScene test;
    iEntityPtr flat = test.mesh(iaVector3d(0, 0, 0));
    iEntityPtr slope = test.mesh(iaVector3d(40, 0, 0), 1.0);
    IAUX_EXPECT_TRUE(test.init());

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(1.0), iaVector3d(1, 5, 2), iaVector3d(1, -5, 2), hit));
    IAUX_EXPECT_TRUE(hit._entityID == flat->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.4, 0.01);
    IAUX_EXPECT_NEAR(hit._position._y, 0.0, 0.02);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createCapsule(0.5, 2.0), iaVector3d(-2, 5, 1), iaVector3d(-2, -5, 1), hit));
    IAUX_EXPECT_TRUE(hit._entityID == flat->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.4, 0.01);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(1.0), iaVector3d(41, 5, 2), iaVector3d(41, -5, 2), hit));
    IAUX_EXPECT_TRUE(hit._entityID == slope->getID());
    IAUX_EXPECT_NEAR(hit._fraction, (5.0 - (1.0 + std::sqrt(2.0))) / 10.0, 0.01);
    IAUX_EXPECT_NEAR(hit._normal._x, -std::sqrt(0.5), 0.01);
    IAUX_EXPECT_NEAR(hit._normal._y, std::sqrt(0.5), 0.01);

    IAUX_EXPECT_FALSE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(1.0), iaVector3d(20, 5, 2), iaVector3d(20, -5, 2), hit));
}

IAUX_TEST(PhysicsQueryTests, SeesMovedBodiesAndSupportsConcurrentQueries)
{
    iQueryTestScene test;
    iEntityPtr first = test.box(iaVector3d(0, 0, 0));
    IAUX_EXPECT_TRUE(test.init());

    iaMatrixd moved;
    moved.translate(iaVector3d(10, 0, 0));
    iPhysics::getInstance().getBody(first->getComponent<iPhysicsBodyComponent>()->getBodyID())->setMatrix(moved);

    iPhysicsHit hit;
    IAUX_EXPECT_FALSE(test.physics()->raycast(iaVector3d(0, 5, 0), iaVector3d(0, -5, 0), hit));

    iPhysics::getInstance().start();
    std::atomic<int32> failures(0);
    std::vector<std::thread> threads;
    for (int32 i = 0; i < 4; ++i)
    {
        threads.emplace_back([&]()
                             {
                                 for (int32 j = 0; j < 50; ++j)
                                 {
                                     iPhysicsHit result;
                                     if (!test.physics()->raycast(iaVector3d(10, 5, 0), iaVector3d(10, -5, 0), result) ||
                                         result._entityID != first->getID())
                                     {
                                         ++failures;
                                     }
                                     if (!test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.5), iaVector3d(10, 5, 0), iaVector3d(10, -5, 0), result) ||
                                         result._entityID != first->getID())
                                     {
                                         ++failures;
                                     }
                                 }
                             });
    }
    for (int32 i = 0; i < 10; ++i)
    {
        tickPhysicsScene();
    }
    for (auto &thread : threads)
    {
        thread.join();
    }
    iPhysics::getInstance().stop();
    IAUX_EXPECT_EQUAL(failures.load(), 0);
}

IAUX_TEST(PhysicsQueryTests, SweepCanLeaveOrSlideAlongInitialContact)
{
    iQueryTestScene test;
    iEntityPtr ground = test.ground();
    iEntityPtr wall = test.box(iaVector3d(5, 2, 0), iaVector3d(2, 4, 10));
    test.init();

    const auto capsule = iPhysicsCastShape::createCapsule(0.5, 2.0);
    const iaVector3d start(0, 0.9, 0);
    iPhysicsHit hit;

    IAUX_EXPECT_TRUE(test.physics()->shapeCast(capsule, start, iaVector3d(0, -1, 0), hit));
    IAUX_EXPECT_TRUE(hit._entityID == ground->getID());
    IAUX_EXPECT_NEAR(hit._fraction, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(hit._normal._y, 1.0, 0.01);

    IAUX_EXPECT_FALSE(test.physics()->shapeCast(capsule, start, iaVector3d(0, 3, 0), hit));

    iPhysicsHit slide;
    IAUX_EXPECT_TRUE(test.physics()->shapeCast(capsule, start, iaVector3d(8, 0.9, 0), slide));
    IAUX_EXPECT_TRUE(slide._entityID == wall->getID());
    IAUX_EXPECT_NEAR(slide._fraction, 3.5 / 8.0, 0.02);
    IAUX_EXPECT_NEAR(slide._normal._x, -1.0, 0.01);
}
