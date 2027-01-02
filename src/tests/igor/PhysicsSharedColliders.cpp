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


#include <algorithm>
#include <functional>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    struct SharedTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getSharedTimer(SharedTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct SharedTimerAccess
    {
        friend typename Tag::type getSharedTimer(Tag)
        {
            return Member;
        }
    };

    template struct SharedTimerAccess<SharedTimerTag, &igor::iTimer::_gameTime>;

    struct SharedRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getSharedRenderEngine(SharedRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct SharedRenderEngineAccess
    {
        friend typename Tag::type getSharedRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct SharedRenderEngineAccess<SharedRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    struct iSharedColliderTestScene
    {
        iRenderEngine _renderEngine;
        iEntityScenePtr _scene = nullptr;
        std::vector<iEntityPtr> _entities;

        iSharedColliderTestScene()
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
            }
            if (!iPhysics::isInstantiated())
            {
                iPhysics::createInstance();
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
            }

            _scene = iEntitySystemModule::getInstance().createScene("physics_shared_collider_test_scene");
            _scene->*getSharedRenderEngine(SharedRenderEngineTag()) = &_renderEngine;
            for (const auto &system : {iTransformSystem::getTypeName(), iPhysicsSystem::getTypeName()})
            {
                if (_scene->getSystem(system) == nullptr)
                {
                    _scene->addSystem(system);
                }
            }
            iEntitySystemModule::getInstance().activateScene(_scene);
        }

        ~iSharedColliderTestScene()
        {
            for (auto entity : _entities)
            {
                entity->destroyComponent<iPhysicsBodyComponent>();
            }

            _scene->*getSharedRenderEngine(SharedRenderEngineTag()) = nullptr;
            iEntitySystemModule::getInstance().destroyScene(_scene);
        }

        iEntityPtr add(const iaVector3d &position, const std::function<void(iPhysicsBodyComponent *)> &setup)
        {
            iEntityPtr entity = _scene->createEntity("body");
            entity->addComponent(new iTransformComponent(position));
            auto body = entity->addComponent(new iPhysicsBodyComponent());
            body->setMass(0.0);
            setup(body);
            body->finalizeCollision(false);
            _entities.push_back(entity);
            return entity;
        }

        iEntityPtr mesh(const iaVector3d &position, iMeshPtr mesh)
        {
            return add(position, [mesh](iPhysicsBodyComponent *body)
                       { body->addMesh(mesh); });
        }

        void remove(iEntityPtr entity)
        {
            entity->destroyComponent<iPhysicsBodyComponent>();
            _scene->destroyEntity(entity);
            _entities.erase(std::remove(_entities.begin(), _entities.end(), entity), _entities.end());
        }

        bool init()
        {
            auto gameTime = getSharedTimer(SharedTimerTag());
            iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
            iEntitySystemModule::getInstance().onUpdate(true);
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
    };

    iMeshPtr createSharedTestMesh(float32 size)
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
}

IAUX_TEST(PhysicsSharedColliderTests, SameMeshCreatesOneCollision)
{
    iSharedColliderTestScene test;
    const uint64 before = iPhysics::getInstance().getCollisionCount();

    iMeshPtr mesh = createSharedTestMesh(2.0f);
    for (int i = 0; i < 5; ++i)
    {
        test.mesh(iaVector3d(i * 5.0, 0.0, 0.0), mesh);
    }

    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 1);
    IAUX_EXPECT_TRUE(test.init());
    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 1);
}

IAUX_TEST(PhysicsSharedColliderTests, CollisionReleasedWhenLastBodyIsRemoved)
{
    iSharedColliderTestScene test;
    const uint64 before = iPhysics::getInstance().getCollisionCount();

    iMeshPtr mesh = createSharedTestMesh(2.0f);
    std::vector<iEntityPtr> entities;
    for (int i = 0; i < 4; ++i)
    {
        entities.push_back(test.mesh(iaVector3d(i * 5.0, 0.0, 0.0), mesh));
    }
    IAUX_EXPECT_TRUE(test.init());
    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 1);

    for (int i = 0; i < 3; ++i)
    {
        test.remove(entities[i]);
        IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 1);
    }

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(test.physics()->raycast(iaVector3d(15.0, 5.0, 0.0), iaVector3d(15.0, -5.0, 0.0), hit));

    test.remove(entities[3]);
    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before);
}

IAUX_TEST(PhysicsSharedColliderTests, DifferentMeshesAreNotShared)
{
    iSharedColliderTestScene test;
    const uint64 before = iPhysics::getInstance().getCollisionCount();

    iMeshPtr meshA = createSharedTestMesh(2.0f);
    iMeshPtr meshB = createSharedTestMesh(3.0f);
    test.mesh(iaVector3d(0.0, 0.0, 0.0), meshA);
    test.mesh(iaVector3d(5.0, 0.0, 0.0), meshA);
    test.mesh(iaVector3d(10.0, 0.0, 0.0), meshB);
    test.mesh(iaVector3d(15.0, 0.0, 0.0), meshB);

    IAUX_EXPECT_TRUE(test.init());
    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 2);
}

IAUX_TEST(PhysicsSharedColliderTests, QueriesHitEverySharedInstance)
{
    iSharedColliderTestScene test;

    iMeshPtr mesh = createSharedTestMesh(2.0f);
    std::vector<iEntityPtr> entities;
    for (int i = 0; i < 4; ++i)
    {
        entities.push_back(test.mesh(iaVector3d(i * 5.0, 0.0, 0.0), mesh));
    }
    IAUX_EXPECT_TRUE(test.init());

    for (int i = 0; i < 4; ++i)
    {
        const float64 x = i * 5.0;
        iPhysicsHit hit;
        IAUX_EXPECT_TRUE(test.physics()->raycast(iaVector3d(x, 5.0, 0.0), iaVector3d(x, -5.0, 0.0), hit));
        IAUX_EXPECT_TRUE(hit._entityID == entities[i]->getID());

        iPhysicsHit sweep;
        IAUX_EXPECT_TRUE(test.physics()->shapeCast(iPhysicsCastShape::createSphere(0.25), iaVector3d(x, 5.0, 0.0), iaVector3d(x, -5.0, 0.0), sweep));
        IAUX_EXPECT_TRUE(sweep._entityID == entities[i]->getID());
    }
}

IAUX_TEST(PhysicsSharedColliderTests, IdenticalPrimitivesAreShared)
{
    iSharedColliderTestScene test;
    const uint64 before = iPhysics::getInstance().getCollisionCount();

    for (int i = 0; i < 3; ++i)
    {
        test.add(iaVector3d(i * 5.0, 0.0, 0.0), [](iPhysicsBodyComponent *body)
                 { body->addBox(2.0, 2.0, 2.0); });
    }
    test.add(iaVector3d(20.0, 0.0, 0.0), [](iPhysicsBodyComponent *body)
             { body->addBox(3.0, 2.0, 2.0); });

    IAUX_EXPECT_TRUE(test.init());
    IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 2);
}

IAUX_TEST(PhysicsSharedColliderTests, CompoundBodiesLeaveNoCollisionsBehind)
{
    {
        iSharedColliderTestScene test;
        const uint64 before = iPhysics::getInstance().getCollisionCount();

        std::vector<iEntityPtr> entities;
        for (int i = 0; i < 3; ++i)
        {
            entities.push_back(test.add(iaVector3d(i * 5.0, 0.0, 0.0), [](iPhysicsBodyComponent *body)
                                        {
                                            body->addBox(1.0, 1.0, 1.0);
                                            body->addSphere(0.5);
                                        }));
        }
        IAUX_EXPECT_TRUE(test.init());
        IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before + 1);

        for (auto entity : entities)
        {
            test.remove(entity);
        }
        IAUX_EXPECT_EQUAL(iPhysics::getInstance().getCollisionCount(), before);
    }

}
