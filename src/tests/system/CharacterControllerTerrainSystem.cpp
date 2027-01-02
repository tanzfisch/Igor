// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iPhysicsSystem.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsQuery.h>

#include <string>

#include "../common/TestVoxelGenerator.h"
#include "SystemTestFixture.h"

using namespace igor;

namespace
{
    struct CharacterTerrainFixture : SystemTestFixture
    {
        iEntityPtr _observer = nullptr;
        iEntityPtr _terrainEntity = nullptr;
        iVoxelTerrainComponentPtr _terrain = nullptr;
        TestVoxelGenerator _generator;
        bool _createdPhysics = false;

        void start()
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

            SystemTestFixture::start("character_terrain_test", 100000.0);
            createSystem<iTransformSystem>();
            createSystem<iPhysicsSystem>();
            createSystem<iVoxelTerrainSystem>();
            _scene->addSystem(iPhysicsSystem::getTypeName());

            _observer = _scene->createEntity("observer");
            _observer->addComponent(new iTransformComponent(iaVector3d(48.0, 20.0, 48.0)));

            _terrainEntity = _scene->createEntity("terrain");
            _terrainEntity->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
            _terrain = _terrainEntity->addComponent(new iVoxelTerrainComponent(
                iVoxelTerrainGenerateDelegate(&_generator, &TestVoxelGenerator::generateFlatPlane),
                iVoxelTerrainPlacePropsDelegate(),
                3,
                1,
                iaVector3I(4, 2, 4)));
            _terrain->setDiscoveryDistance(iaVector3I(3, 2, 3));
            _terrain->setObserver(_observer->getID());
        }

        void stop()
        {
            SystemTestFixture::stop();
            if (_createdPhysics)
            {
                iPhysics::destroyInstance();
                _createdPhysics = false;
            }
        }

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

        void settle(int maxFrames = 3000)
        {
            std::string last;
            int stable = 0;
            for (int i = 0; i < maxFrames && stable < 40; ++i)
            {
                frame(true);
                initBodies();
                std::string signature = std::to_string(_generator._generateCount.load());
                for (auto child : _terrainEntity->getChildren())
                {
                    signature += child->getComponent<iPhysicsBodyComponent>() != nullptr ? "c" : ".";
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

    };
}

IAUX_TEST(CharacterControllerTerrainTests, WalksOnVoxelTerrain)
{
    CharacterTerrainFixture fixture;
    fixture.start();
    fixture.settle();

    iPhysicsSystem *physics = fixture._scene->getSystem<iPhysicsSystem>();
    iPhysicsHit groundHit;
    const bool groundFound = physics->raycast(iaVector3d(48.0, 200.0, 48.0), iaVector3d(48.0, -200.0, 48.0), groundHit);
    IAUX_EXPECT_TRUE(groundFound);

    iEntityPtr character = fixture._scene->createEntity("character");
    character->addComponent(new iTransformComponent(iaVector3d(44.0, groundHit._position._y + 3.0, 48.0)));
    auto controller = character->addComponent(new iCharacterControllerComponent());

    for (int i = 0; i < 60; ++i)
    {
        controller->move(iaVector3d(0.0, -0.1, 0.0));
        fixture.frame(false);
        fixture.initBodies();
    }

    const float64 halfHeight = controller->getHeight() * 0.5;
    iaVector3d p = character->getComponent<iTransformComponent>()->getPosition();
    IAUX_EXPECT_TRUE(controller->isGrounded());
    IAUX_EXPECT_NEAR(p._y, groundHit._position._y + halfHeight, 0.3);

    for (int i = 0; i < 40; ++i)
    {
        controller->move(iaVector3d(0.1, -0.05, 0.0));
        fixture.frame(false);
        fixture.initBodies();
    }

    p = character->getComponent<iTransformComponent>()->getPosition();
    IAUX_EXPECT_TRUE(p._x > 47.0);
    IAUX_EXPECT_TRUE(controller->isGrounded());
    IAUX_EXPECT_NEAR(p._y, groundHit._position._y + halfHeight, 0.3);

    fixture.stop();
}
