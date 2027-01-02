// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/renderer/iRenderer.h>
#include <igor/entities/systems/iMeshRenderSystem.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/config/iConfig.h>
#include <igor/system/iTimer.h>
#include <thread>
#include <chrono>

using namespace igor;

namespace
{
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

IAUX_TEST(RenderEngineAndBoundsTests, TransformSetMatrix)
{
    iTransformComponent comp;
    iaTransformd expected(iaVector3d(5.0, -2.0, 9.0), iaQuaterniond::fromEuler(0.25, -0.5, 0.75), iaVector3d(1.5, 2.0, 0.5));
    iaMatrixd matrix = expected.getMatrix();

    comp.setMatrix(matrix);

    IAUX_EXPECT_NEAR(comp.getPosition()._x, 5.0, 1e-6);
    IAUX_EXPECT_NEAR(comp.getPosition()._y, -2.0, 1e-6);
    IAUX_EXPECT_NEAR(comp.getPosition()._z, 9.0, 1e-6);
    IAUX_EXPECT_NEAR(comp.getScale()._x, 1.5, 1e-6);
    IAUX_EXPECT_NEAR(comp.getScale()._y, 2.0, 1e-6);
    IAUX_EXPECT_NEAR(comp.getScale()._z, 0.5, 1e-6);
    IAUX_EXPECT_NEAR_MATRIX(comp.getTransform().getMatrix(), matrix, 1e-6);
}

IAUX_TEST(RenderEngineAndBoundsTests, MeshRenderBoundingBoxAndOctreeAutoBounds)
{
    iMeshBuilder builder;
    builder.addVertex(iaVector3f(-10.0f, -10.0f, -10.0f));
    builder.addVertex(iaVector3f(10.0f, -10.0f, -10.0f));
    builder.addVertex(iaVector3f(10.0f, 10.0f, 10.0f));
    builder.addTriangle(0, 1, 2);
    builder.calcNormals();
    iMeshPtr mesh = builder.createMesh();
    IAUX_EXPECT_TRUE(mesh != nullptr);

    iMaterialPtr mat1 = nullptr;
    iMaterialPtr mat2 = nullptr;

    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("octree_auto_bounds_test");
    scene->*getTestRenderEngine(TestRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    scene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), 1000.0));
    scene->addSystem(iTransformSystem::getTypeName());

    iEntityPtr entity = scene->createEntity("mesh_entity");
    auto transform = entity->addComponent(new iTransformComponent(iaVector3d(100.0, 0.0, 0.0)));
    auto meshComp = entity->addComponent(new iMeshRenderComponent());
    iaMatrixd offset;
    offset.translate(iaVector3d(5.0, 0.0, 0.0));
    meshComp->addMesh(mesh, mat1, offset);
    entity->addComponent(new iOctreeComponent());

    iAABoxd bbox = meshComp->getBoundingBox();
    IAUX_EXPECT_NEAR(bbox._center._x, 5.0, 1e-5);
    IAUX_EXPECT_NEAR(bbox._halfWidths._x, 10.0, 1e-5);

    meshComp->setMaterial(mat2);
    IAUX_EXPECT_TRUE(meshComp->getMeshReferences()[0]._material == mat2);

    tickScene();

    iOctreed::Objects hits;
    scene->getOctree().query(iaSphered(iaVector3d(114.0, 0.0, 0.0), 2.0), hits);
    IAUX_EXPECT_EQUAL(hits.size(), 1u);

    transform->setPosition(iaVector3d(-100.0, 0.0, 0.0));
    tickScene();

    hits.clear();
    scene->getOctree().query(iaSphered(iaVector3d(-86.0, 0.0, 0.0), 2.0), hits);
    IAUX_EXPECT_EQUAL(hits.size(), 1u);

    scene->*getTestRenderEngine(TestRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(RenderEngineAndBoundsTests, RenderEngineOctreeFlag)
{
    iRenderEngine engine;
    IAUX_EXPECT_FALSE(engine.isOctreeVisible());
    engine.setOctreeVisible(true);
    IAUX_EXPECT_TRUE(engine.isOctreeVisible());
    engine.setOctreeVisible(false);
    IAUX_EXPECT_FALSE(engine.isOctreeVisible());
}

namespace
{
    struct MeshTestShaderProgramTag
    {
        typedef iShaderProgramPtr igor::iShader::*type;
        friend type getMeshTestShaderProgram(MeshTestShaderProgramTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct MeshTestShaderProgramAccess
    {
        friend typename Tag::type getMeshTestShaderProgram(Tag)
        {
            return Member;
        }
    };

    template struct MeshTestShaderProgramAccess<MeshTestShaderProgramTag, &igor::iShader::_shaderProgram>;

    struct MeshTestFlushTag
    {
        typedef void (igor::iEntityScene::*type)();
        friend type getMeshTestFlush(MeshTestFlushTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct MeshTestFlushAccess
    {
        friend typename Tag::type getMeshTestFlush(Tag)
        {
            return Member;
        }
    };

    template struct MeshTestFlushAccess<MeshTestFlushTag, &igor::iEntityScene::flushQueues>;

    struct MeshTestQueue
    {
        static inline size_t (*_count)(iRenderEngine &, iMeshPtr) = nullptr;
        static inline void (*_clear)(iRenderEngine &) = nullptr;
    };

    template <auto Member>
    struct MeshTestQueueAccess
    {
        static size_t count(iRenderEngine &engine, iMeshPtr mesh)
        {
            size_t result = 0;
            for (const auto &group : engine.*Member)
            {
                for (const auto &package : group._regular)
                {
                    if (package._mesh == mesh)
                    {
                        ++result;
                    }
                }
            }
            return result;
        }

        static void clear(iRenderEngine &engine)
        {
            for (auto &group : engine.*Member)
            {
                group._regular.clear();
            }
        }

        static bool registerAccess()
        {
            MeshTestQueue::_count = &count;
            MeshTestQueue::_clear = &clear;
            return true;
        }

        static const bool _registered;
    };

    template <auto Member>
    const bool MeshTestQueueAccess<Member>::_registered = MeshTestQueueAccess<Member>::registerAccess();

    template struct MeshTestQueueAccess<&igor::iRenderEngine::_materialGroups>;

    struct MeshTestFactoriesTag
    {
        typedef std::map<iaString, iFactoryPtr> igor::iResourceManager::* type;
        friend type getMeshTestFactories(MeshTestFactoriesTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct MeshTestFactoriesTagAccess
    {
        friend typename Tag::type getMeshTestFactories(Tag)
        {
            return Member;
        }
    };

    template struct MeshTestFactoriesTagAccess<MeshTestFactoriesTag, &igor::iResourceManager::_factories>;

    struct MeshTestCreateResourceTag
    {
        typedef iResourcePtr (igor::iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getMeshTestCreateResource(MeshTestCreateResourceTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct MeshTestCreateResourceTagAccess
    {
        friend typename Tag::type getMeshTestCreateResource(Tag)
        {
            return Member;
        }
    };

    template struct MeshTestCreateResourceTagAccess<MeshTestCreateResourceTag, &igor::iResourceManager::createResource>;

    struct MeshTestFixture
    {
        bool _createdRenderer = false;
        bool _createdTimer = false;
        bool _createdResources = false;
        bool _createdModule = false;
        iRenderEngine _engine;
        iEntityScenePtr _scene = nullptr;
        iShaderPtr _shader;
        iMaterialPtr _material;

        explicit MeshTestFixture(bool withOctree = true)
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iRenderer::isInstantiated())
            {
                iRenderer::createInstance();
                _createdRenderer = true;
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

            auto &resources = iResourceManager::getInstance();
            _shader = std::dynamic_pointer_cast<iShader>((resources.*getMeshTestCreateResource(MeshTestCreateResourceTag()))((resources.*getMeshTestFactories(MeshTestFactoriesTag()))[IGOR_RESOURCE_SHADER], iParameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_SHADER}})));
            _shader.get()->*getMeshTestShaderProgram(MeshTestShaderProgramTag()) = std::make_shared<iShaderProgram>();
            _material = std::dynamic_pointer_cast<iMaterial>((resources.*getMeshTestCreateResource(MeshTestCreateResourceTag()))((resources.*getMeshTestFactories(MeshTestFactoriesTag()))[IGOR_RESOURCE_MATERIAL], iParameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL}})));
            _material->setShader(_shader);

            iaMatrixd projection;
            projection.ortho(-10.0, 10.0, -10.0, 10.0, -10.0, 10.0);
            _engine.setFrustum(projection);

            _scene = iEntitySystemModule::getInstance().createScene("mesh_without_octree_test", iEntitySceneID::getInvalid(), false);
            _scene->*getTestRenderEngine(TestRenderEngineTag()) = &_engine;
            iEntitySystemModule::getInstance().activateScene(_scene);
            if (withOctree)
            {
                _scene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), 1000.0));
            }
            _scene->addSystem(iTransformSystem::getTypeName());
            _scene->addSystem(iMeshRenderSystem::getTypeName());
        }

        ~MeshTestFixture()
        {
            _scene->*getTestRenderEngine(TestRenderEngineTag()) = nullptr;
            iEntitySystemModule::getInstance().destroyScene(_scene);
            MeshTestQueue::_clear(_engine);
            _material.reset();
            _shader.reset();

            if (_createdModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdResources)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdRenderer)
            {
                iRenderer::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }

        iMeshPtr createMesh()
        {
            iMeshBuilder builder;
            builder.addVertex(iaVector3f(-1.0f, -1.0f, 0.0f));
            builder.addVertex(iaVector3f(1.0f, -1.0f, 0.0f));
            builder.addVertex(iaVector3f(0.0f, 1.0f, 0.0f));
            builder.addTriangle(0, 1, 2);
            builder.calcNormals();
            return builder.createMesh();
        }

        iEntityPtr createEntity(const iaString &name, const iaVector3d &position, bool octree)
        {
            iEntityPtr entity = _scene->createEntity(name);
            entity->addComponent(new iTransformComponent(position));
            entity->addComponent(new iMeshRenderComponent())->addMesh(createMesh(), _material);
            if (octree)
            {
                entity->addComponent(new iOctreeComponent());
            }
            return entity;
        }

        void flush()
        {
            (_scene->*getMeshTestFlush(MeshTestFlushTag()))();
        }

        size_t submitted(iEntityPtr entity)
        {
            tickScene();
            MeshTestQueue::_clear(_engine);

            iEntitySceneUpdateContext context;
            context._stage = iEntitySystemStage::PreRender;
            context._scene = _scene;
            context._renderEngine = &_engine;
            _scene->getSystem(iMeshRenderSystem::getTypeName())->onUpdate(context);

            auto mesh = entity->getComponent<iMeshRenderComponent>();
            if (mesh == nullptr)
            {
                return 0;
            }
            return MeshTestQueue::_count(_engine, mesh->getMeshReferences()[0]._mesh);
        }
    };
}

IAUX_TEST(RenderEngineAndBoundsTests, MeshWithoutOctreeComponentIsSubmittedForRendering)
{
    MeshTestFixture fixture;
    iEntityPtr plain = fixture.createEntity("plain", iaVector3d(0.0, 0.0, 0.0), false);
    iEntityPtr indexed = fixture.createEntity("indexed", iaVector3d(1.0, 0.0, 0.0), true);
    iEntityPtr culled = fixture.createEntity("culled", iaVector3d(100.0, 0.0, 0.0), true);
    fixture.flush();

    IAUX_EXPECT_EQUAL(fixture.submitted(plain), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(fixture.submitted(indexed), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(fixture.submitted(culled), static_cast<size_t>(0));
}

IAUX_TEST(RenderEngineAndBoundsTests, MeshWithoutOctreeRespectsActiveState)
{
    MeshTestFixture fixture(false);
    iEntityPtr plain = fixture.createEntity("plain", iaVector3d(0.0, 0.0, 0.0), false);
    fixture.flush();

    IAUX_EXPECT_EQUAL(fixture.submitted(plain), static_cast<size_t>(1));

    plain->setActive(false);
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(plain), static_cast<size_t>(0));

    plain->setActive(true);
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(plain), static_cast<size_t>(1));
}

IAUX_TEST(RenderEngineAndBoundsTests, MeshRenderingFollowsOctreeComponentChanges)
{
    MeshTestFixture fixture;
    iEntityPtr entity = fixture.createEntity("changing", iaVector3d(0.0, 0.0, 0.0), false);
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(entity), static_cast<size_t>(1));

    entity->addComponent(new iOctreeComponent());
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(entity), static_cast<size_t>(1));

    entity->destroyComponent<iOctreeComponent>();
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(entity), static_cast<size_t>(1));

    entity->destroyComponent<iMeshRenderComponent>();
    fixture.flush();
    IAUX_EXPECT_EQUAL(fixture.submitted(entity), static_cast<size_t>(0));
}
