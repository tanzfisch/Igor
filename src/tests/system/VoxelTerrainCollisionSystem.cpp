// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsBody.h>
#include <igor/physics/iPhysicsQuery.h>

#include <chrono>
#include <cmath>
#include <string>
#include <thread>

#include "../common/TestVoxelGenerator.h"
#include "SystemTestFixture.h"

using namespace igor;

namespace
{
    struct CollisionBlocksMapTag
    {
        typedef std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> iVoxelTerrainComponent::*type;
        friend type get(CollisionBlocksMapTag);
    };

    template struct SystemTestAccess<CollisionBlocksMapTag, &iVoxelTerrainComponent::_voxelBlocksMap>;

    struct CollisionPhysicsUpdateTag
    {
        typedef void (igor::iPhysics::*type)();
        friend type get(CollisionPhysicsUpdateTag);
    };

    template struct SystemTestAccess<CollisionPhysicsUpdateTag, &igor::iPhysics::onUpdate>;

    struct CollisionTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type get(CollisionTimerTag);
    };

    template struct SystemTestAccess<CollisionTimerTag, &igor::iTimer::_gameTime>;

    static void stepPhysics()
    {
        auto gameTime = get(CollisionTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 60.0);
        (iPhysics::getInstance().*get(CollisionPhysicsUpdateTag()))();
    }

    /*! headless terrain fixture with physics for terrain collider tests
    */
    struct CollisionTerrainFixture : SystemTestFixture
    {
        iEntityPtr _observer = nullptr;
        iEntityPtr _terrainEntity = nullptr;
        iVoxelTerrainComponentPtr _terrain = nullptr;
        TestVoxelGenerator _generator;
        iPhysicsSystem *_physicsSystem = nullptr;
        bool _createdPhysics = false;

        void start(uint32 lodCount, uint32 ringRadius, const iaVector3I &bounds, const iaVector3d &observerPosition, const iaVector3I &discoveryDistance)
        {
            _createdConfig = !igor::iConfig::isInstantiated();
            if (_createdConfig)
            {
                igor::iConfig::createInstance();
            }
            _createdPhysics = !iPhysics::isInstantiated();
            if (_createdPhysics)
            {
                iPhysics::createInstance();
            }
            iPhysics::getInstance().start();

            SystemTestFixture::start("vt_collision_test", 100000.0);
            createSystem<iTransformSystem>();
            _physicsSystem = createSystem<iPhysicsSystem>();
            createSystem<iVoxelTerrainSystem>();
            _scene->addSystem(iPhysicsSystem::getTypeName());

            _observer = _scene->createEntity("observer");
            _observer->addComponent(new iTransformComponent(observerPosition));

            _terrainEntity = _scene->createEntity("terrain");
            _terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
            _terrain = _terrainEntity->addComponent(new iVoxelTerrainComponent(
                iVoxelTerrainGenerateDelegate(&_generator, &TestVoxelGenerator::generateFlatPlane),
                iVoxelTerrainPlacePropsDelegate(),
                lodCount,
                ringRadius,
                bounds));
            _terrain->setDiscoveryDistance(discoveryDistance);
            _terrain->setObserver(_observer->getID());
        }

        void stop()
        {
            SystemTestFixture::stop();
            _physicsSystem = nullptr;
            if (_createdPhysics)
            {
                iPhysics::destroyInstance();
                _createdPhysics = false;
            }
        }

        void moveObserver(const iaVector3d &position)
        {
            _observer->getComponent<iTransformComponent>()->setPosition(position);
        }

        const std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> &blocks() const
        {
            return _terrain->*get(CollisionBlocksMapTag());
        }

        /*! initializes physics bodies like the scene's own physics system would

        the fixture drives systems that are not attached to the scene, so their views stay empty
        */
        void initBodies()
        {
            for (auto entity : _scene->getEntities())
            {
                auto body = entity->getComponent<iPhysicsBodyComponent>();
                auto transform = entity->getComponent<iTransformComponent>();
                if (body != nullptr && transform != nullptr && entity->isActive() && !body->isInitialized())
                {
                    body->initPhysicsBody(entity, transform->getWorldMatrix());
                }
            }
        }

        void step(bool sleep = false)
        {
            frame(sleep);
            initBodies();
        }

        /*! runs frames until the terrain block states stay unchanged for a while
        */
        void settle(int maxFrames = 3000)
        {
            std::string last;
            int stable = 0;
            for (int i = 0; i < maxFrames && stable < 40; ++i)
            {
                step(true);
                std::string signature = std::to_string(_generator._generateCount.load()) + ":" + std::to_string(blocks().size()) + ":" + std::to_string(colliderCount());
                for (const auto &pair : blocks())
                {
                    signature += "," + std::to_string(static_cast<int>(pair.second->_state));
                }
                if (signature == last)
                {
                    stable++;
                }
                else
                {
                    stable = 0;
                    last = signature;
                }
            }
        }

        /*! \returns number of terrain collider entities currently in the scene
        */
        size_t colliderCount() const
        {
            size_t count = 0;
            for (auto child : _terrainEntity->getChildren())
            {
                if (child->getComponent<iPhysicsBodyComponent>() != nullptr && child->getName().find("collision") != iaString::INVALID_POSITION)
                {
                    count++;
                }
            }
            return count;
        }

        bool raycastDown(float64 x, float64 z, iPhysicsHit &hit) const
        {
            return _scene->getSystem<iPhysicsSystem>()->raycast(iaVector3d(x, 200.0, z), iaVector3d(x, -200.0, z), hit);
        }
    };
}

IAUX_TEST(VoxelTerrainCollisionTests, RaycastDownHitsTerrainSurface)
{
    CollisionTerrainFixture fixture;
    fixture.start(3, 1, iaVector3I(4, 2, 4), iaVector3d(48.0, 20.0, 48.0), iaVector3I(3, 2, 3));
    fixture.settle();

    iPhysicsHit hit;
    const bool rayHit = fixture.raycastDown(48.0, 48.0, hit);
    IAUX_EXPECT_TRUE(rayHit);
    if (rayHit)
    {
        IAUX_EXPECT_NEAR(hit._position._y, 10.0, 1.5);
        IAUX_EXPECT_TRUE(hit._normal._y > 0.9);
    }

    iPhysicsHit sweepHit;
    const bool sweepHitFound = fixture._scene->getSystem<iPhysicsSystem>()->shapeCast(iPhysicsCastShape::createSphere(1.0), iaVector3d(40.0, 60.0, 40.0), iaVector3d(40.0, -20.0, 40.0), sweepHit);
    IAUX_EXPECT_TRUE(sweepHitFound);
    if (sweepHitFound)
    {
        IAUX_EXPECT_NEAR(sweepHit._position._y, 10.0, 1.5);
    }

    IAUX_EXPECT_TRUE(fixture.colliderCount() > 0);
    fixture.stop();
}

IAUX_TEST(VoxelTerrainCollisionTests, DynamicSphereRestsOnTerrain)
{
    CollisionTerrainFixture fixture;
    fixture.start(3, 1, iaVector3I(4, 2, 4), iaVector3d(48.0, 20.0, 48.0), iaVector3I(3, 2, 3));
    fixture.settle();

    iEntityPtr sphere = fixture._scene->createEntity("sphere");
    sphere->addComponent(new iTransformComponent(iaVector3d(48.0, 30.0, 48.0)));
    auto body = sphere->addComponent(new iPhysicsBodyComponent());
    body->setMass(1.0);
    body->addSphere(1.0);
    body->finalizeCollision(false);
    body->setForceAndTorqueDelegate(iApplyForceAndTorqueDelegate([](iPhysicsBody *b, float64)
                                                               { b->setForce(iaVector3d(0.0, -9.81 * b->getMass(), 0.0)); }));

    for (int i = 0; i < 400; ++i)
    {
        fixture.step(true);
        if (body->isInitialized())
        {
            body->setForce(iaVector3d(0.0, -9.81, 0.0));
        }
        stepPhysics();
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }

    const float64 y = sphere->getComponent<iTransformComponent>()->getWorldPosition()._y;
    con_info("[terrain collision sphere] y=" << y);
    IAUX_EXPECT_TRUE(y > 8.0);
    IAUX_EXPECT_TRUE(y < 14.0);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainCollisionTests, CollidersFollowObserverAndReleaseOldArea)
{
    CollisionTerrainFixture fixture;
    fixture.start(4, 1, iaVector3I(8, 2, 8), iaVector3d(48.0, 20.0, 48.0), iaVector3I(2, 2, 2));
    fixture._terrain->setCollisionRadius(2);
    fixture.settle();

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(fixture.raycastDown(48.0, 48.0, hit));

    fixture.moveObserver(iaVector3d(400.0, 20.0, 400.0));
    fixture.settle();

    IAUX_EXPECT_TRUE(fixture.raycastDown(400.0, 400.0, hit));
    IAUX_EXPECT_FALSE(fixture.raycastDown(48.0, 48.0, hit));

    fixture.stop();
}

IAUX_TEST(VoxelTerrainCollisionTests, NoColliderGapsDuringLODTransitions)
{
    CollisionTerrainFixture fixture;
    fixture.start(4, 1, iaVector3I(8, 2, 8), iaVector3d(100.0, 20.0, 100.0), iaVector3I(3, 2, 3));
    fixture._terrain->setCollisionRadius(3);
    fixture.settle();

    int misses = 0;
    int checks = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int i = 0; i <= 80; ++i)
        {
            const int step = pass == 0 ? i : 80 - i;
            fixture.moveObserver(iaVector3d(100.0 + step * 3.0, 20.0, 100.0 + step * 2.0));
            for (int s = 0; s < 2; ++s)
            {
                fixture.step(i % 2 == 0);
                const iaVector3d observer = fixture._observer->getComponent<iTransformComponent>()->getWorldPosition();
                for (const iaVector3d &offset : {iaVector3d(0.0, 0.0, 0.0), iaVector3d(20.0, 0.0, 0.0), iaVector3d(-20.0, 0.0, 20.0), iaVector3d(0.0, 0.0, -20.0)})
                {
                    iPhysicsHit hit;
                    checks++;
                    if (!fixture.raycastDown(observer._x + offset._x, observer._z + offset._z, hit))
                    {
                        misses++;
                    }
                }
            }
        }
    }

    con_info("[terrain collision gaps] checks=" << checks << " misses=" << misses);
    IAUX_EXPECT_EQUAL(misses, 0);

    fixture.stop();
}

IAUX_TEST(VoxelTerrainCollisionTests, CollisionAnchorKeepsCollidersAwayFromObserver)
{
    CollisionTerrainFixture fixture;
    fixture.start(4, 1, iaVector3I(8, 2, 8), iaVector3d(48.0, 20.0, 48.0), iaVector3I(2, 2, 2));
    fixture._terrain->setCollisionRadius(2);

    iEntityPtr anchor = fixture._scene->createEntity("anchor");
    anchor->addComponent(new iTransformComponent(iaVector3d(48.0, 20.0, 48.0)));
    fixture._terrain->addCollisionAnchor(anchor->getID());
    fixture.settle();

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(fixture.raycastDown(48.0, 48.0, hit));

    fixture.moveObserver(iaVector3d(400.0, 20.0, 400.0));
    fixture.settle();

    IAUX_EXPECT_TRUE(fixture.raycastDown(400.0, 400.0, hit));
    IAUX_EXPECT_TRUE(fixture.raycastDown(48.0, 48.0, hit));

    fixture._terrain->removeCollisionAnchor(anchor->getID());
    fixture.settle();

    IAUX_EXPECT_FALSE(fixture.raycastDown(48.0, 48.0, hit));

    fixture.stop();
}

IAUX_TEST(VoxelTerrainCollisionTests, CollisionSettingsDefaultsAndDisable)
{
    CollisionTerrainFixture fixture;
    fixture.start(3, 1, iaVector3I(4, 2, 4), iaVector3d(48.0, 20.0, 48.0), iaVector3I(3, 2, 3));
    IAUX_EXPECT_TRUE(fixture._terrain->isCollisionEnabled());
    IAUX_EXPECT_EQUAL(fixture._terrain->getCollisionRadius(), 4u);
    fixture.settle();

    iPhysicsHit hit;
    IAUX_EXPECT_TRUE(fixture.raycastDown(48.0, 48.0, hit));

    fixture._terrain->setCollisionEnabled(false);
    fixture.settle();
    IAUX_EXPECT_FALSE(fixture.raycastDown(48.0, 48.0, hit));
    IAUX_EXPECT_EQUAL(fixture.colliderCount(), 0u);

    fixture.stop();
}
