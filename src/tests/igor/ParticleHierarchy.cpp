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
#include <igor/renderer/iRenderEngine.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/config/iConfig.h>
#include <igor/system/iTimer.h>

#include <cmath>
#include <vector>

using namespace igor;

namespace
{
    template <typename Tag, typename Tag::type Member>
    struct ParticleHierarchyAccess
    {
        friend typename Tag::type getParticleHierarchyAccess(Tag)
        {
            return Member;
        }
    };

    struct ParticleHierarchyTimerTag
    {
        typedef iaTime iTimer::*type;
        friend type getParticleHierarchyAccess(ParticleHierarchyTimerTag);
    };
    template struct ParticleHierarchyAccess<ParticleHierarchyTimerTag, &iTimer::_gameTime>;

    struct ParticleHierarchyEngineTag
    {
        typedef iRenderEnginePtr iEntityScene::*type;
        friend type getParticleHierarchyAccess(ParticleHierarchyEngineTag);
    };
    template struct ParticleHierarchyAccess<ParticleHierarchyEngineTag, &iEntityScene::_renderEngine>;

    struct ParticleHierarchyFlushTag
    {
        typedef void (iEntityScene::*type)();
        friend type getParticleHierarchyAccess(ParticleHierarchyFlushTag);
    };
    template struct ParticleHierarchyAccess<ParticleHierarchyFlushTag, &iEntityScene::flushQueues>;

    struct ParticleHierarchyPoolTag
    {
        typedef std::vector<iParticle> iParticleSystem::*type;
        friend type getParticleHierarchyAccess(ParticleHierarchyPoolTag);
    };
    template struct ParticleHierarchyAccess<ParticleHierarchyPoolTag, &iParticleSystem::_particlePool>;

    iaVector3d particleHierarchyDirection(const iaMatrixd &matrix, const iaVector3d &direction)
    {
        return matrix * direction - matrix._pos;
    }

    struct ParticleHierarchyFixture
    {
        bool _createdTimer = false;
        bool _createdResources = false;
        bool _createdModule = false;
        iRenderEngine _engine;
        iEntityScenePtr _scene = nullptr;
        iTransformComponent *_parent = nullptr;
        iTransformComponent *_emitter = nullptr;
        iTransformComponent *_system = nullptr;
        iEntityPtr _parentEntity = nullptr;
        iEntityPtr _emitterEntity = nullptr;
        iEntityPtr _systemEntity = nullptr;
        iParticleEmitterComponent *_emitterComponent = nullptr;
        iParticleSystemComponent *_systemComponent = nullptr;

        explicit ParticleHierarchyFixture(bool childAtStart = true)
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
                _createdResources = true;
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdModule = true;
            }

            auto &module = iEntitySystemModule::getInstance();
            _scene = module.createScene("particle_hierarchy_test", iEntitySceneID::getInvalid(), false);
            _scene->*getParticleHierarchyAccess(ParticleHierarchyEngineTag()) = &_engine;
            _scene->addSystem(iTransformSystem::getTypeName());
            _scene->addSystem(iParticleSimulationSystem::getTypeName());
            module.activateScene(_scene);

            _parentEntity = _scene->createEntity("parent");
            _parent = _parentEntity->addComponent(new iTransformComponent(iaVector3d(10.0, 2.0, -4.0), iaVector3d(0.2, 0.4, M_PI / 2.0)));

            _emitterEntity = _scene->createEntity("emitter");
            if (childAtStart)
            {
                _emitterEntity->setParent(_parentEntity);
            }
            _emitter = _emitterEntity->addComponent(new iTransformComponent(iaVector3d(1.0, 0.5, -0.5), iaVector3d(0.3, 0.0, 0.2)));
            _emitterComponent = _emitterEntity->addComponent(new iParticleEmitterComponent());
            _emitterComponent->setEmitterType(iEmitterType::Point);

            _systemEntity = _scene->createEntity("particles");
            _system = _systemEntity->addComponent(new iTransformComponent());
            _systemComponent = _systemEntity->addComponent(new iParticleSystemComponent());
            _systemComponent->setEmitter(_emitterEntity->getID());
            _systemComponent->setMaxParticleCount(32);

            iParticleSystem &particles = _systemComponent->getParticleSystem();
            iaKeyFrameGraphf emission;
            emission.setValue(0.0f, 1.0f);
            particles.setEmissionGradient(emission);
            iaKeyFrameGraphVector2f velocity;
            velocity.setValue(0.0f, iaVector2f(0.1f, 0.1f));
            particles.setStartVelocityGradient(velocity);
            velocity.setValue(0.0f, iaVector2f(100.0f, 100.0f));
            particles.setStartAgeGradient(velocity);
            _systemComponent->start();
        }

        ~ParticleHierarchyFixture()
        {
            _scene->*getParticleHierarchyAccess(ParticleHierarchyEngineTag()) = nullptr;
            iEntitySystemModule::getInstance().destroyScene(_scene);
            if (_createdModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdResources)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }

        std::vector<iParticle> &pool()
        {
            return _systemComponent->getParticleSystem().*getParticleHierarchyAccess(ParticleHierarchyPoolTag());
        }

        std::vector<iParticle> emit(bool runtime = true)
        {
            for (auto &particle : pool())
            {
                particle._lifeLeft = 0.0f;
            }

            iTimer::getInstance().*getParticleHierarchyAccess(ParticleHierarchyTimerTag()) += iaTime::fromMilliseconds(17);
            (_scene->*getParticleHierarchyAccess(ParticleHierarchyFlushTag()))();
            iEntitySystemModule::getInstance().onUpdate(runtime);

            std::vector<iParticle> result;
            const iaMatrixd &renderMatrix = _system->getWorldMatrix();
            for (const auto &particle : pool())
            {
                if (particle._lifeLeft > 0.0f)
                {
                    iParticle world = particle;
                    const iaVector3d position = renderMatrix * particle._position.convert<float64>();
                    const iaVector3d velocity = particleHierarchyDirection(renderMatrix, particle._velocity.convert<float64>());
                    world._position.set(position._x, position._y, position._z);
                    world._velocity.set(velocity._x, velocity._y, velocity._z);
                    result.push_back(world);
                }
            }
            return result;
        }

        iaMatrixd expected() const
        {
            iaMatrixd result = _emitter->getTransform().getMatrix();
            iEntityPtr parent = _emitterEntity->getParent();
            while (parent != nullptr)
            {
                auto transform = parent->getComponent<iTransformComponent>();
                if (transform != nullptr)
                {
                    result = transform->getTransform().getMatrix() * result;
                }
                parent = parent->getParent();
            }
            return result;
        }

        void checkPoints(bool &_ok, bool runtime = true)
        {
            const iaMatrixd matrix = expected();
            const auto particles = emit(runtime);
            IAUX_EXPECT_TRUE(!particles.empty());
            for (const auto &particle : particles)
            {
                IAUX_EXPECT_NEAR(particle._position.convert<float64>().distance(matrix._pos), 0.0, 1e-3);
            }
        }

        void checkDirectional(bool &_ok)
        {
            const iaMatrixd matrix = expected();
            const iaVector3d direction = particleHierarchyDirection(matrix, iaVector3d(0.0, 1.0, 0.0)) * 0.1;
            const iaVector3d normal = particleHierarchyDirection(matrix, iaVector3d(0.0, 1.0, 0.0));
            const auto particles = emit();
            IAUX_EXPECT_TRUE(!particles.empty());
            for (const auto &particle : particles)
            {
                const iaVector3d velocity = particle._velocity.convert<float64>();
                const iaVector3d offset = particle._position.convert<float64>() - matrix._pos;
                IAUX_EXPECT_NEAR(velocity.distance(direction), 0.0, 1e-3);
                IAUX_EXPECT_NEAR(offset.dot(normal), 0.0, 1e-3);
                IAUX_EXPECT_LESS_THEN(offset.length(), 10.0);
            }
        }
    };
}

IAUX_TEST(ParticleHierarchyTests, ChildEmitterSpawnsAtInheritedPosition)
{
    ParticleHierarchyFixture f;
    const auto particles = f.emit();
    const iaMatrixd expected = f._parent->getTransform().getMatrix() * f._emitter->getTransform().getMatrix();

    IAUX_EXPECT_TRUE(!particles.empty());
    IAUX_EXPECT_NEAR_MATRIX(f._emitterComponent->getWorldMatrix(), expected, 1e-6);
    for (const auto &particle : particles)
    {
        IAUX_EXPECT_NEAR(particle._position.convert<float64>().distance(expected._pos), 0.0, 1e-3);
    }

    for (int i = 0; i < 3; ++i)
    {
        f._parent->translate(iaVector3d(-3.0, 1.5, 2.0));
        f.checkPoints(_ok);
    }
}

IAUX_TEST(ParticleHierarchyTests, EmissionDirectionAndExtentFollowParentRotationAndScale)
{
    ParticleHierarchyFixture f;
    f._emitterComponent->setEmitterType(iEmitterType::Square);
    f._emitterComponent->setSize(1.0f);
    f.checkDirectional(_ok);

    f._parent->setOrientation(iaVector3d(-0.4, 1.2, 0.1));
    f._parent->setScale(iaVector3d(2.0, 2.0, 2.0));
    f.checkDirectional(_ok);

    f._parent->setPosition(iaVector3d(-8.0, 4.0, 3.0));
    f._emitterComponent->setEmitterType(iEmitterType::Disc);
    f.checkDirectional(_ok);
}

IAUX_TEST(ParticleHierarchyTests, VolumeEmitterVelocitiesFollowParentRotation)
{
    ParticleHierarchyFixture f;
    f._emitterComponent->setSize(1.0f);

    for (auto type : {iEmitterType::Cube, iEmitterType::Sphere})
    {
        f._emitterComponent->setEmitterType(type);
        const iaMatrixd matrix = f.expected();
        const auto particles = f.emit();
        IAUX_EXPECT_TRUE(!particles.empty());
        for (const auto &particle : particles)
        {
            iaVector3d offset = particle._position.convert<float64>() - matrix._pos;
            iaVector3d velocity = particle._velocity.convert<float64>();
            offset.normalize();
            velocity.normalize();
            IAUX_EXPECT_NEAR(offset.dot(velocity), 1.0, 1e-3);
        }
    }
}

IAUX_TEST(ParticleHierarchyTests, SpawnPositionIsIndependentOfParticleSystemTransform)
{
    ParticleHierarchyFixture f;
    f._emitterComponent->setEmitterType(iEmitterType::Square);
    f._emitterComponent->setSize(0.5f);

    f.checkDirectional(_ok);

    f._system->setPosition(iaVector3d(-5.0, 7.0, 1.0));
    f.checkDirectional(_ok);

    f._system->setOrientation(iaVector3d(0.1, -0.7, 0.8));
    f._system->setScale(iaVector3d(1.5, 1.5, 1.5));
    f.checkDirectional(_ok);

    f._systemEntity->setParent(f._parentEntity);
    f._system->setPosition(iaVector3d(0.0, 0.0, 0.0));
    f._system->setOrientation(iaVector3d(0.0, 0.0, 0.0));
    f._system->setScale(iaVector3d(1.0, 1.0, 1.0));
    f.checkDirectional(_ok);

    f._parent->setPosition(iaVector3d(3.0, -2.0, 6.0));
    f._parent->setOrientation(iaVector3d(0.0, 0.9, -0.3));
    f.checkDirectional(_ok);
}

IAUX_TEST(ParticleHierarchyTests, EmitterAndParticleSystemOnSameNestedEntity)
{
    ParticleHierarchyFixture f;
    iEntityPtr middle = f._scene->createEntity("middle");
    middle->setParent(f._parentEntity);
    middle->addComponent(new iTransformComponent(iaVector3d(0.0, 3.0, 1.0), iaVector3d(0.0, 0.5, 0.0)));
    f._emitterEntity->setParent(middle);
    f._systemComponent->setEmitter(f._emitterEntity->getID());
    f._systemEntity->setParent(f._emitterEntity);

    f._emitterComponent->setEmitterType(iEmitterType::Point);
    f.checkPoints(_ok);
    f._parent->rotate(iaVector3d(0.1, 0.2, 0.3));
    f.checkPoints(_ok);
}

IAUX_TEST(ParticleHierarchyTests, ReparentingAndEditModeUpdateChildEmitter)
{
    ParticleHierarchyFixture f(false);
    f.checkPoints(_ok);

    f._emitterEntity->setParent(f._parentEntity);
    f.checkPoints(_ok, false);

    f._parent->setPosition(iaVector3d(-4.0, -3.0, 8.0));
    f._parent->setOrientation(iaVector3d(0.6, 0.0, -0.8));
    f.checkPoints(_ok, false);

    iEntityPtr descendant = f._scene->createEntity("descendant");
    descendant->setParent(f._emitterEntity);
    auto descendantTransform = descendant->addComponent(new iTransformComponent(iaVector3d(2.0, 0.0, 0.0)));
    f.emit(false);

    f._emitterEntity->setParent(f._scene->getRootEntity());
    f.checkPoints(_ok, false);
    const iaVector3d expectedDescendant = (f._emitter->getTransform().getMatrix() * descendantTransform->getTransform().getMatrix())._pos;
    IAUX_EXPECT_NEAR(descendantTransform->getWorldPosition().distance(expectedDescendant), 0.0, 1e-6);
}

