#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaBSpline.h>
using namespace iaux;

IAUX_TEST(BSplineTests, DefaultRankAndSupportPoints)
{
    iaBSplinef spline;
    IAUX_EXPECT_EQUAL(spline.getRank(), 3u);
    IAUX_EXPECT_TRUE(spline.getSupportPoints().empty());

    spline.setRank(2);
    IAUX_EXPECT_EQUAL(spline.getRank(), 2u);

    spline.addSupportPoint(iaVector3f(0.0, 0.0, 0.0f));
    spline.addSupportPoint(iaVector3f(1.0, 2.0, 3.0));
    spline.addSupportPoint(iaVector3f(4.0, 5.0, 6.0));

    IAUX_EXPECT_EQUAL(spline.getSupportPoints().size(), static_cast<size_t>(3));
    IAUX_EXPECT_EQUAL(spline.getSupportPoint(1), iaVector3f(1.0, 2.0, 3.0));

    spline.setSupportPoint(iaVector3f(9.0, 8.0, 7.0), 1);
    IAUX_EXPECT_EQUAL(spline.getSupportPoint(1), iaVector3f(9.0, 8.0, 7.0));

    spline.clear();
    IAUX_EXPECT_TRUE(spline.getSupportPoints().empty());
}

IAUX_TEST(BSplineTests, EndpointsAndCollinearSpline)
{
    iaBSplinef spline;
    spline.setRank(3);
    spline.addSupportPoint(iaVector3f(0.0, 0.0, 0.0));
    spline.addSupportPoint(iaVector3f(1.0, 0.0, 0.0));
    spline.addSupportPoint(iaVector3f(2.0, 0.0, 0.0));
    spline.addSupportPoint(iaVector3f(3.0, 0.0, 0.0));

    iaVector3f start = spline.getPointOnSpline(0.0);
    iaVector3f mid = spline.getPointOnSpline(0.5f);
    iaVector3f end = spline.getPointOnSpline(1.0f);

    IAUX_EXPECT_NEAR(start._x, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(start._y, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(start._z, 0.0, 1e-6);

    IAUX_EXPECT_TRUE(mid._x > 0.0f && mid._x < 3.0f);
    IAUX_EXPECT_NEAR(mid._y, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(mid._z, 0.0, 1e-6);

    IAUX_EXPECT_NEAR(end._x, 3.0, 1e-6);
    IAUX_EXPECT_NEAR(end._y, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(end._z, 0.0, 1e-6);
}

IAUX_TEST(BSplineTests, GetPointsSampleCountAndFloatVariant)
{
    iaBSplinef spline;
    spline.setRank(3);
    spline.addSupportPoint(iaVector3f(0.0f, 0.0f, 0.0f));
    spline.addSupportPoint(iaVector3f(0.0f, 5.0f, 0.0f));
    spline.addSupportPoint(iaVector3f(5.0f, 5.0f, 0.0f));
    spline.addSupportPoint(iaVector3f(5.0f, 0.0f, 0.0f));

    std::vector<iaVector3f> points;
    spline.getPoints(points, 11);
    IAUX_EXPECT_EQUAL(points.size(), static_cast<size_t>(12));
    IAUX_EXPECT_NEAR(points.front()._x, 0.0f, 1e-5f);
    IAUX_EXPECT_NEAR(points.front()._y, 0.0f, 1e-5f);
    IAUX_EXPECT_NEAR(points.back()._x, 5.0f, 1e-5f);
    IAUX_EXPECT_NEAR(points.back()._y, 0.0f, 1e-5f);
}

IAUX_TEST(BSplineTests, DoublePrecision)
{
    iaBSplined spline;
    const iaVector3d expected(1.000000001, -2.000000003, 1000000.000001);
    for (int i = 0; i < 4; ++i)
    {
        spline.addSupportPoint(expected);
    }

    for (float64 t : {0.0, 0.25, 0.5, 0.75, 1.0})
    {
        const iaVector3d point = spline.getPointOnSpline(t);
        IAUX_EXPECT_NEAR(point._x, expected._x, 1e-12);
        IAUX_EXPECT_NEAR(point._y, expected._y, 1e-12);
        IAUX_EXPECT_NEAR(point._z, expected._z, 1e-9);
    }

    std::vector<iaVector3d> points;
    spline.getPoints(points, 2);
    IAUX_EXPECT_EQUAL(points.size(), static_cast<size_t>(3));
    for (const auto &point : points)
    {
        IAUX_EXPECT_NEAR(point._x, expected._x, 1e-12);
        IAUX_EXPECT_NEAR(point._y, expected._y, 1e-12);
        IAUX_EXPECT_NEAR(point._z, expected._z, 1e-9);
    }

    const iaVector3d outside = spline.getPointOnSpline(-1.0);
    IAUX_EXPECT_EQUAL(outside, iaVector3d());
}
