// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/renderer/iRenderer.h>
#include <igor/renderer/iView.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iCameraComponent.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/config/iConfig.h>
#include <igor/system/iTimer.h>

#include <cmath>

using namespace igor;

namespace
{
    struct ViewProjectionWindowRect
    {
        typedef void (iView::*type)(const iaRectanglei &);
        friend type getViewProjectionTestAccess(ViewProjectionWindowRect);
    };

    struct ViewProjectionFlushQueues
    {
        typedef void (iEntityScene::*type)();
        friend type getViewProjectionTestAccess(ViewProjectionFlushQueues);
    };

    template <typename Tag, typename Tag::type Member>
    struct ViewProjectionTestAccess
    {
        friend typename Tag::type getViewProjectionTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct ViewProjectionTestAccess<ViewProjectionWindowRect, &iView::updateWindowRect>;
    template struct ViewProjectionTestAccess<ViewProjectionFlushQueues, &iEntityScene::flushQueues>;

    struct ViewProjectionSceneUpdate
    {
        typedef void (iEntityScene::*type)(const iaTime &, iEntitySystemStage);
        friend type getViewProjectionTestAccess(ViewProjectionSceneUpdate);
    };

    template struct ViewProjectionTestAccess<ViewProjectionSceneUpdate, &iEntityScene::onUpdate>;

    struct ViewProjectionFixture
    {
        bool _createdConfig = false;
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;
        iEntityScenePtr _scene = nullptr;
        iEntityPtr _camera = nullptr;
        iView *_view = nullptr;

        ViewProjectionFixture()
        {
            if (!iRenderer::isInstantiated())
            {
                iRenderer::createInstance();
            }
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
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }

            _scene = iEntitySystemModule::getInstance().createScene("view_projection_test", iEntitySceneID::getInvalid(), true);
            _camera = createCamera(_scene, iaVector3d(4.0, -3.0, 20.0));

            _view = new iView();
            (_view->*getViewProjectionTestAccess(ViewProjectionWindowRect()))(iaRectanglei(0, 0, 1000, 800));
            _view->setPerspective(40.0f);
            _view->setClipPlanes(1.0f, 1000.0f);
        }

        ~ViewProjectionFixture()
        {
            iEntitySystemModule::getInstance().destroyScene(_scene->getID());
            delete _view;

            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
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

        iEntityPtr createCamera(iEntityScenePtr scene, const iaVector3d &position)
        {
            iEntityPtr camera = scene->createEntity("camera");
            camera->setParent(scene->getRootEntity());
            camera->addComponent(new iTransformComponent(position));
            camera->addComponent(new iCameraComponent());
            (scene->*getViewProjectionTestAccess(ViewProjectionFlushQueues()))();
            return camera;
        }

        void update()
        {
            (_scene->*getViewProjectionTestAccess(ViewProjectionFlushQueues()))();
            (_scene->*getViewProjectionTestAccess(ViewProjectionSceneUpdate()))(iaTime::fromSeconds(0.0), iEntitySystemStage::System);
        }

        iaMatrixd cameraMatrix() const
        {
            return _camera->getComponent<iTransformComponent>()->getWorldMatrix();
        }
    };

    iaVector3d toUnprojectScreenPos(const iaVector3d &projected)
    {
        return iaVector3d(projected._x, projected._y, (projected._z + 1.0) * 0.5);
    }

    iaVector3d expectedPerspective(const iaVector3d &local, float64 fov, float64 nearPlane, float64 farPlane)
    {
        const float64 distance = -local._z;
        const float64 halfHeight = distance * std::tan(fov * M_PI / 360.0);
        const float64 halfWidth = halfHeight * 1000.0 / 800.0;
        const float64 z = (farPlane + nearPlane) / (farPlane - nearPlane) - 2.0 * farPlane * nearPlane / ((farPlane - nearPlane) * distance);
        return iaVector3d(500.0 * (local._x / halfWidth + 1.0), 400.0 * (1.0 - local._y / halfHeight), z);
    }

    iaVector3d expectedOrthogonal(const iaVector3d &local)
    {
        return iaVector3d(1000.0 * (local._x + 8.0) / 20.0,
                          800.0 * (1.0 - (local._y + 3.0) / 14.0),
                          -1.0 + 2.0 * (-local._z - 2.0) / 98.0);
    }

}

IAUX_TEST(ViewProjectionTests, PerspectiveUsesCameraComponent)
{
    ViewProjectionFixture fixture;
    fixture._view->setScene(fixture._scene);
    fixture.update();

    auto *camera = fixture._camera->getComponent<iCameraComponent>();
    camera->setPerspective(90.0);
    camera->setClipPlanes(2.0f, 100.0f);

    const iaMatrixd matrix = fixture.cameraMatrix();
    IAUX_EXPECT_NEAR(matrix._pos._z, 20.0, 0.000001);

    for (const iaVector3d local : {iaVector3d(0.0, 0.0, -2.0), iaVector3d(0.0, 0.0, -100.0), iaVector3d(3.0, 2.0, -10.0), iaVector3d(-4.0, -1.0, -25.0)})
    {
        const iaVector3d world = matrix * local;
        const iaVector3d expected = expectedPerspective(local, 90.0, 2.0, 100.0);
        const iaVector3d projected = fixture._view->project(world);
        const iaVector3d projectedMatrix = fixture._view->project(world, matrix);

        {
            const iaVector3d actual = projected;
            const iaVector3d expectedValue = expected;
            IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
            IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
            IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
        }
        {
            const iaVector3d actual = projectedMatrix;
            const iaVector3d expectedValue = expected;
            IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
            IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
            IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
        }

        const iaVector3d screen = toUnprojectScreenPos(expected);
        {
            const iaVector3d actual = fixture._view->unProject(screen);
            const iaVector3d expectedValue = world;
            IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
            IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
            IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
        }
        {
            const iaVector3d actual = fixture._view->unProject(screen, fixture._camera);
            const iaVector3d expectedValue = world;
            IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
            IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
            IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
        }
        {
            const iaVector3d actual = matrix * fixture._view->unProject(screen, matrix);
            const iaVector3d expectedValue = world;
            IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
            IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
            IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
        }
    }

    const iaVector3d nearPoint = fixture._view->project(matrix * iaVector3d(0.0, 0.0, -2.0));
    const iaVector3d farPoint = fixture._view->project(matrix * iaVector3d(0.0, 0.0, -100.0));
    IAUX_EXPECT_NEAR(nearPoint._z, -1.0, 0.000001);
    IAUX_EXPECT_NEAR(farPoint._z, 1.0, 0.000001);

    camera->setPerspective(120.0);
    camera->setClipPlanes(3.0f, 200.0f);
    const iaVector3d local(3.0, 2.0, -10.0);
    {
        const iaVector3d actual = fixture._view->project(matrix * local);
        const iaVector3d expectedValue = expectedPerspective(local, 120.0, 3.0, 200.0);
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
}

IAUX_TEST(ViewProjectionTests, OrthogonalUsesCameraComponent)
{
    ViewProjectionFixture fixture;
    fixture._view->setScene(fixture._scene);

    auto *transform = fixture._camera->getComponent<iTransformComponent>();
    transform->setOrientation(iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), 0.6));
    fixture.update();

    auto *camera = fixture._camera->getComponent<iCameraComponent>();
    camera->setOrthogonal(-8.0f, 12.0f, -3.0f, 11.0f);
    camera->setClipPlanes(2.0f, 100.0f);

    const iaMatrixd matrix = fixture.cameraMatrix();
    const iaVector3d local(3.0, 2.0, -10.0);
    const iaVector3d world = matrix * local;
    const iaVector3d expected = expectedOrthogonal(local);

    {
        const iaVector3d actual = fixture._view->project(world);
        const iaVector3d expectedValue = expected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = fixture._view->project(world, matrix);
        const iaVector3d expectedValue = expected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    const iaVector3d screen = toUnprojectScreenPos(expected);
    {
        const iaVector3d actual = fixture._view->unProject(screen);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = fixture._view->unProject(screen, fixture._camera);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = matrix * fixture._view->unProject(screen, matrix);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    fixture._view->setOrthogonal(-1.0f, 1.0f, -1.0f, 1.0f);
    camera->setPerspective(90.0);
    {
        const iaVector3d actual = fixture._view->project(world);
        const iaVector3d expectedValue = expectedPerspective(local, 90.0, 2.0, 100.0);
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = matrix * fixture._view->unProject(toUnprojectScreenPos(expectedPerspective(local, 90.0, 2.0, 100.0)), matrix);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
}

IAUX_TEST(ViewProjectionTests, UsesOverrideCameraAndExplicitUnprojectCamera)
{
    ViewProjectionFixture fixture;
    fixture._view->setScene(fixture._scene);

    auto *camera = fixture._camera->getComponent<iCameraComponent>();
    camera->setPerspective(60.0);
    camera->setClipPlanes(1.0f, 500.0f);

    iEntityPtr other = fixture.createCamera(fixture._scene, iaVector3d(-5.0, 2.0, 8.0));
    auto *otherCamera = other->getComponent<iCameraComponent>();
    otherCamera->setPerspective(100.0);
    otherCamera->setClipPlanes(2.0f, 80.0f);
    fixture.update();

    IAUX_EXPECT_TRUE(fixture._view->getCamera() == fixture._camera);
    fixture._view->setOverrideCamera(other);
    IAUX_EXPECT_TRUE(fixture._view->getCamera() == other);

    const iaMatrixd otherMatrix = other->getComponent<iTransformComponent>()->getWorldMatrix();
    const iaVector3d local(2.0, -1.0, -10.0);
    const iaVector3d otherWorld = otherMatrix * local;
    const iaVector3d expected = expectedPerspective(local, 100.0, 2.0, 80.0);

    {
        const iaVector3d actual = fixture._view->project(otherWorld);
        const iaVector3d expectedValue = expected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = fixture._view->project(otherWorld, otherMatrix);
        const iaVector3d expectedValue = expected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = fixture._view->unProject(toUnprojectScreenPos(expected));
        const iaVector3d expectedValue = otherWorld;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = otherMatrix * fixture._view->unProject(toUnprojectScreenPos(expected), otherMatrix);
        const iaVector3d expectedValue = otherWorld;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    const iaMatrixd matrix = fixture.cameraMatrix();
    {
        const iaVector3d actual = fixture._view->unProject(toUnprojectScreenPos(expectedPerspective(local, 60.0, 1.0, 500.0)), fixture._camera);
        const iaVector3d expectedValue = matrix * local;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    fixture._view->setOverrideCamera(nullptr);
    {
        const iaVector3d actual = fixture._view->project(matrix * local);
        const iaVector3d expectedValue = expectedPerspective(local, 60.0, 1.0, 500.0);
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
}

IAUX_TEST(ViewProjectionTests, WithoutCameraUsesViewSettings)
{
    ViewProjectionFixture fixture;

    iaMatrixd matrix;
    matrix.identity();
    matrix._pos = iaVector3d(1.0, 2.0, 3.0);
    const iaVector3d local(2.0, 1.0, -10.0);
    const iaVector3d world = matrix * local;
    const iaVector3d expected = expectedPerspective(local, 40.0, 1.0, 1000.0);

    {
        const iaVector3d actual = fixture._view->project(world, matrix);
        const iaVector3d expectedValue = expected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = matrix * fixture._view->unProject(toUnprojectScreenPos(expected), matrix);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    iEntityScenePtr emptyScene = iEntitySystemModule::getInstance().createScene("view_projection_empty_test", iEntitySceneID::getInvalid(), true);
    fixture._view->setScene(emptyScene);
    IAUX_EXPECT_TRUE(fixture._view->getCamera() == nullptr);

    fixture._view->setOrthogonal(-8.0f, 12.0f, -3.0f, 11.0f);
    fixture._view->setClipPlanes(2.0f, 100.0f);
    const iaVector3d orthoExpected = expectedOrthogonal(local);
    {
        const iaVector3d actual = fixture._view->project(world, matrix);
        const iaVector3d expectedValue = orthoExpected;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }
    {
        const iaVector3d actual = matrix * fixture._view->unProject(toUnprojectScreenPos(orthoExpected), matrix);
        const iaVector3d expectedValue = world;
        IAUX_EXPECT_NEAR(actual._x, expectedValue._x, 0.001);
        IAUX_EXPECT_NEAR(actual._y, expectedValue._y, 0.001);
        IAUX_EXPECT_NEAR(actual._z, expectedValue._z, 0.0001);
    }

    iEntitySystemModule::getInstance().destroyScene(emptyScene->getID());
}
