#include <iaux/test/iaTest.h>

#include <igor/renderer/iRenderer.h>
#include <igor/renderer/iView.h>

#include <cmath>

#include "../../tools/mica/src/viewport/overlay/EntityOverlay.cpp"

using namespace igor;

namespace
{
    // setting the window rectangle is private, explicit instantiation lets us take its address
    struct RotateOverlayTestWindowRect
    {
        typedef void (iView::*type)(const iaRectanglei &);
        friend type getRotateOverlayTestAccess(RotateOverlayTestWindowRect);
    };

    template <typename Tag, typename Tag::type Member>
    struct RotateOverlayTestAccess
    {
        friend typename Tag::type getRotateOverlayTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct RotateOverlayTestAccess<RotateOverlayTestWindowRect, &iView::updateWindowRect>;

    float64 dragAngle(const iaVector3d &camera, const iaVector3d &center, const iaVector3d &axis,
        const iaVector3d &from, const iaVector3d &to)
    {
        return EntityOverlay::calcRotationAngle(center, axis, 2.0,
            camera, from - camera, camera, to - camera);
    }
}

IAUX_TEST(RotateOverlayTests, DragFollowsRingAroundDisplayedCenter)
{
    const iaVector3d center(0, 0, -10);
    const iaVector3d camera(0, 10, -10);
    const iaVector3d axis(0, 1, 0);

    const float64 angle = dragAngle(camera, center, axis,
        center + iaVector3d(0, 0, 2), center + iaVector3d(2, 0, 0));

    IAUX_EXPECT_NEAR(angle, M_PI * 0.5, 0.000001);
    IAUX_EXPECT_NEAR(dragAngle(camera, center, axis,
        center + iaVector3d(2, 0, 0), center + iaVector3d(0, 0, 2)), -M_PI * 0.5, 0.000001);
}

IAUX_TEST(RotateOverlayTests, DragFromBackSideUsesPlaneOrientation)
{
    const iaVector3d center(3, 4, 5);
    const iaVector3d axis = iaQuaterniond::fromEuler(0.3, 0.7, -0.2).rotate(iaVector3d(0, 1, 0));
    const iaQuaterniond orientation = iaQuaterniond::fromEuler(0.3, 0.7, -0.2);
    const iaVector3d camera = center - axis * 10.0;

    const iaVector3d from = center + orientation.rotate(iaVector3d(2, 0, 0));
    const iaVector3d to = center + orientation.rotate(iaQuaterniond::fromAxisAngle(iaVector3d(0, 1, 0), 0.4).rotate(iaVector3d(2, 0, 0)));

    IAUX_EXPECT_NEAR(dragAngle(camera, center, axis, from, to), 0.4, 0.000001);
}

IAUX_TEST(RotateOverlayTests, EdgeOnRingStillRotates)
{
    const iaVector3d center(0, 0, 0);
    const iaVector3d camera(0, 0, 10);
    const iaVector3d axis(0, 1, 0);

    const float64 angle = dragAngle(camera, center, axis,
        iaVector3d(0, 0, 0), iaVector3d(1, 0, 0));

    IAUX_EXPECT_TRUE(std::isfinite(angle));
    IAUX_EXPECT_GREATER_THEN(angle, 0.1);
    IAUX_EXPECT_LESS_THEN(angle, 1.5);

    const float64 reverse = dragAngle(camera, center, axis,
        iaVector3d(1, 0, 0), iaVector3d(0, 0, 0));
    IAUX_EXPECT_NEAR(reverse, -angle, 0.000001);
}

IAUX_TEST(RotateOverlayTests, NoMouseMovementDoesNotRotate)
{
    const iaVector3d center(0, 0, 0);
    const iaVector3d camera(0, 10, 0);
    const iaVector3d axis(0, 1, 0);

    IAUX_EXPECT_NEAR(dragAngle(camera, center, axis, iaVector3d(2, 0, 0), iaVector3d(2, 0, 0)), 0.0, 0.000001);
    IAUX_EXPECT_NEAR(dragAngle(camera, center, axis, center, center), 0.0, 0.000001);
}

IAUX_TEST(RotateOverlayTests, UnprojectUsesTopOfViewport)
{
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    {
        iView view;
        view.setPerspective(45.0f);
        view.setViewportRelative(iaRectanglef(0.1f, 0.3f, 0.8f, 0.6f));
        (view.*getRotateOverlayTestAccess(RotateOverlayTestWindowRect()))(iaRectanglei(0, 0, 1000, 1000));

        iaMatrixd camera;
        camera.identity();
        camera._pos = iaVector3d(0, 0, 10);

        const iaVector3d center = camera * view.unProject(iaVector3d(500, 400, 0), camera);
        const iaVector3d above = camera * view.unProject(iaVector3d(500, 250, 0), camera);

        IAUX_EXPECT_NEAR(center._x, 0.0, 0.00001);
        IAUX_EXPECT_NEAR(center._y, 0.0, 0.00001);
        IAUX_EXPECT_GREATER_THEN(above._y, 0.0);
    }
}

