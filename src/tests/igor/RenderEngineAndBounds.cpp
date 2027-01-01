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
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/iResourceManager.h>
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
