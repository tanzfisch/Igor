#include <iaux/test/iaTest.h>

#include <igor/data/iPlane.h>
#include <igor/data/iRay.h>

using namespace igor;

IAUX_TEST(PlaneTests, Constructors)
{
    iPlaned plane;
    IAUX_EXPECT_EQUAL(plane._distance, 0.0);

    iPlaned plane2(iaVector3d(0.0, 1.0, 0.0), 5.0);
    IAUX_EXPECT_EQUAL(plane2._normal._x, 0.0);
    IAUX_EXPECT_EQUAL(plane2._normal._y, 1.0);
    IAUX_EXPECT_EQUAL(plane2._normal._z, 0.0);
    IAUX_EXPECT_EQUAL(plane2._distance, 5.0);

    iPlanef planef(iaVector3f(1.0f, 0.0f, 0.0f), -2.0f);
    IAUX_EXPECT_EQUAL(planef._distance, -2.0f);
}

IAUX_TEST(PlaneTests, Normalize)
{
    // already normalized: stays the same
    iPlaned plane(iaVector3d(0.0, 0.0, 1.0), 3.0);
    plane.normalize();
    IAUX_EXPECT_NEAR(plane._normal._z, 1.0, 1e-12);
    IAUX_EXPECT_NEAR(plane._distance, 3.0, 1e-12);

    // normal of length 2, distance 10 -> normal length 1, distance 5
    iPlaned plane2(iaVector3d(0.0, 2.0, 0.0), 10.0);
    plane2.normalize();
    IAUX_EXPECT_NEAR(plane2._normal.length(), 1.0, 1e-12);
    IAUX_EXPECT_NEAR(plane2._normal._y, 1.0, 1e-12);
    IAUX_EXPECT_NEAR(plane2._distance, 5.0, 1e-12);

    // negative distance keeps its sign
    iPlaned plane3(iaVector3d(3.0, 0.0, 4.0), -10.0);
    plane3.normalize();
    IAUX_EXPECT_NEAR(plane3._normal._x, 0.6, 1e-12);
    IAUX_EXPECT_NEAR(plane3._normal._z, 0.8, 1e-12);
    IAUX_EXPECT_NEAR(plane3._distance, -2.0, 1e-12);

    // opposite direction
    iPlaned plane4(iaVector3d(0.0, -4.0, 0.0), 8.0);
    plane4.normalize();
    IAUX_EXPECT_NEAR(plane4._normal._y, -1.0, 1e-12);
    IAUX_EXPECT_NEAR(plane4._distance, 2.0, 1e-12);

    // Note: normalize() with a zero normal is a degenerate plane and triggers con_assert
    // (iPlane.inl). Not tested.
}

IAUX_TEST(RayTests, Constructors)
{
    iRayd ray;
    // default constructor does nothing, members are uninitialized

    iRayd ray2(iaVector3d(1.0, 2.0, 3.0), iaVector3d(0.0, 0.0, -1.0));
    IAUX_EXPECT_EQUAL(ray2.m_pos._x, 1.0);
    IAUX_EXPECT_EQUAL(ray2.m_pos._y, 2.0);
    IAUX_EXPECT_EQUAL(ray2.m_pos._z, 3.0);
    IAUX_EXPECT_EQUAL(ray2.m_dir._x, 0.0);
    IAUX_EXPECT_EQUAL(ray2.m_dir._y, 0.0);
    IAUX_EXPECT_EQUAL(ray2.m_dir._z, -1.0);

    iRayf rayf(iaVector3f(4.0f, 5.0f, 6.0f), iaVector3f(1.0f, 0.0f, 0.0f));
    IAUX_EXPECT_EQUAL(rayf.m_pos._x, 4.0f);
    IAUX_EXPECT_EQUAL(rayf.m_dir._x, 1.0f);
}
