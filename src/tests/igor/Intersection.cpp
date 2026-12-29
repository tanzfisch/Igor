#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <igor/data/iIntersection.h>
using namespace igor;

IAUX_TEST(IntersectionTests, SphereSphereIntersect)
{
    iaSphered sphere1(iaVector3d(-13, 1, 0), 1);
    iaSphered sphere2(iaVector3d(10, -2, 0), 1);
    iaSphered sphere3(iaVector3d(5, 3, 0), 30);

    IAUX_EXPECT_FALSE(iIntersection::intersects(sphere1, sphere2));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere1, sphere3));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere3, sphere2));

    // symmetric
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere3, sphere1));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere2, sphere3));
    IAUX_EXPECT_FALSE(iIntersection::intersects(sphere2, sphere1));

    // touching spheres count as intersecting
    iaSphered a(iaVector3d(0, 0, 0), 2);
    iaSphered b(iaVector3d(5, 0, 0), 3);
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, b));

    // just barely separated
    iaSphered c(iaVector3d(5.001, 0, 0), 3);
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, c));

    // one sphere inside the other
    iaSphered inner(iaVector3d(0.5, 0, 0), 0.25);
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, inner));

    // identical spheres
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, a));
}

IAUX_TEST(IntersectionTests, SphereSphereContains)
{
    iaSphered sphere1(iaVector3d(-13, 1, 0), 1);
    iaSphered sphere2(iaVector3d(10, -2, 0), 1);
    iaSphered sphere3(iaVector3d(5, 3, 0), 30);

    IAUX_EXPECT_FALSE(iIntersection::contains(sphere1, sphere2));
    IAUX_EXPECT_FALSE(iIntersection::contains(sphere1, sphere3));
    IAUX_EXPECT_TRUE(iIntersection::contains(sphere3, sphere2));

    // a sphere contains itself
    IAUX_EXPECT_TRUE(iIntersection::contains(sphere1, sphere1));

    // overlapping but not contained (either way)
    iaSphered a(iaVector3d(0, 0, 0), 2);
    iaSphered b(iaVector3d(1.5, 0, 0), 1);
    IAUX_EXPECT_FALSE(iIntersection::contains(a, b));
    IAUX_EXPECT_FALSE(iIntersection::contains(b, a));

    // exactly touching from inside: center distance 1 + radius 1 == radius 2
    iaSphered c(iaVector3d(1, 0, 0), 1);
    IAUX_EXPECT_TRUE(iIntersection::contains(a, c));

    // contained, and the other way round is false because a is smaller
    iaSphered d(iaVector3d(0.5, 0.5, 0), 0.5);
    IAUX_EXPECT_TRUE(iIntersection::contains(a, d));
    IAUX_EXPECT_FALSE(iIntersection::contains(d, a));
}

IAUX_TEST(IntersectionTests, CircleRectangleContains)
{
    iaRectangled rectangle(-10, 30, 100, 100);

    iaCircled circle1(10, 10, 5);
    iaCircled circle2(-20, 10, 5);
    iaCircled circle3( 90, 50, 5);
    iaCircled circle4( 20, 130, 16);
    iaCircled circle5( 20, 50, 16);

    IAUX_EXPECT_FALSE(iIntersection::contains(rectangle, circle1));
    IAUX_EXPECT_FALSE(iIntersection::contains(rectangle, circle2));
    IAUX_EXPECT_FALSE(iIntersection::contains(rectangle, circle3));
    IAUX_EXPECT_FALSE(iIntersection::contains(rectangle, circle4));
    IAUX_EXPECT_TRUE(iIntersection::contains(rectangle, circle5));

    // circle touching all four edges from inside is contained
    iaRectangled square(0, 0, 10, 10);
    IAUX_EXPECT_TRUE(iIntersection::contains(square, iaCircled(5, 5, 5)));

    // circle slightly crossing one edge is not contained
    IAUX_EXPECT_FALSE(iIntersection::contains(square, iaCircled(4.9, 5, 5)));
    IAUX_EXPECT_FALSE(iIntersection::contains(square, iaCircled(5.1, 5, 5)));
    IAUX_EXPECT_FALSE(iIntersection::contains(square, iaCircled(5, 4.9, 5)));
    IAUX_EXPECT_FALSE(iIntersection::contains(square, iaCircled(5, 5.1, 5)));

    // circle completely outside
    IAUX_EXPECT_FALSE(iIntersection::contains(square, iaCircled(50, 50, 1)));
}

IAUX_TEST(IntersectionTests, SphereInFrontOfPlane)
{
    iaSphered sphere1(iaVector3d(-20, 0, 0), 1);
    iaSphered sphere2(iaVector3d(20, 0, 0), 1);
    iaSphered sphere3(iaVector3d(0, 0, 0), 1);
    iaSphered sphere4(iaVector3d(-11, 0, 0), 2);
    iaSphered sphere5(iaVector3d(11, 0, 0), 2);
    iaSphered sphere6(iaVector3d(-9, 0, 0), 2);
    iaSphered sphere7(iaVector3d(9, 0, 0), 2);

    iPlaned plane1(iaVector3d(1, 0, 0), -10);
    iPlaned plane2(iaVector3d(-1, 0, 0), -10);
    iPlaned plane3(iaVector3d(1, 0, 0), 10);
    iPlaned plane4(iaVector3d(-1, 0, 0), 10);

    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere1, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere2, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere3, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere4, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere5, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere6, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere7, plane1));

    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere1, plane2));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere2, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere3, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere4, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere5, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere6, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere7, plane2));

    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere1, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere2, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere3, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere4, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere5, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere6, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere7, plane3));

    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere1, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere2, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere3, plane4));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere4, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere5, plane4));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(sphere6, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(sphere7, plane4));
}

IAUX_TEST(IntersectionTests, SphereIntersectsFrustum)
{
    iaSphered sphere1(iaVector3d(0, 0, 0), 1);
    iaSphered sphere2(iaVector3d(0, 0, -20), 1);
    iaSphered sphere3(iaVector3d(0, 0, -9), 2);
    iaSphered sphere4(iaVector3d(0, 0, -11), 2);
    iaSphered sphere5(iaVector3d(0, 0, -200), 90);
    iaSphered sphere6(iaVector3d(0, 0, -99), 2);
    iaSphered sphere7(iaVector3d(0, 0, -101), 2);
    iaSphered sphere8(iaVector3d(-60, 0, -50), 2);

    iaMatrixd matrix;
    matrix.perspective(90, 1, 10, 100);

    iFrustumd frustum(matrix);

    IAUX_EXPECT_FALSE(iIntersection::intersects(sphere1, frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere2, frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere3, frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere4, frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(sphere5, frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere6, frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(sphere7, frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(sphere8, frustum));

    // behind the camera, far beyond the far plane, and far off to the side
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaSphered(iaVector3d(0, 0, 20), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaSphered(iaVector3d(0, 0, -150), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaSphered(iaVector3d(0, 80, -50), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaSphered(iaVector3d(0, -80, -50), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaSphered(iaVector3d(60, 0, -50), 1), frustum));

    // huge sphere enclosing the whole frustum
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaSphered(iaVector3d(0, 0, -50), 500), frustum));
}

IAUX_TEST(IntersectionTests, CubeInFrontOfPlane)
{
    iAACubed cube1(iaVector3d(-20, 0, 0), 1);
    iAACubed cube2(iaVector3d(20, 0, 0), 1);
    iAACubed cube3(iaVector3d(0, 0, 0), 1);
    iAACubed cube4(iaVector3d(-11, 0, 0), 2);
    iAACubed cube5(iaVector3d(11, 0, 0), 2);
    iAACubed cube6(iaVector3d(-9, 0, 0), 2);
    iAACubed cube7(iaVector3d(9, 0, 0), 2);

    iPlaned plane1(iaVector3d(1, 0, 0), -10);
    iPlaned plane2(iaVector3d(-1, 0, 0), -10);
    iPlaned plane3(iaVector3d(1, 0, 0), 10);
    iPlaned plane4(iaVector3d(-1, 0, 0), 10);

    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube1, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube2, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube3, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube4, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube5, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube6, plane1));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube7, plane1));

    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube1, plane2));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube2, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube3, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube4, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube5, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube6, plane2));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube7, plane2));

    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube1, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube2, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube3, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube4, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube5, plane3));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube6, plane3));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube7, plane3));

    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube1, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube2, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube3, plane4));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube4, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube5, plane4));
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(cube6, plane4));
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(cube7, plane4));

    // plane x = -10 with normal +x
    iPlaned planeX(iaVector3d(1, 0, 0), -10);

    // spans [-13.5, -11.5], completely behind the plane
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(iAACubed(iaVector3d(-12.5, 0, 0), 1), planeX));
    // spans [-11.2, -9.2], straddles the plane
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(iAACubed(iaVector3d(-10.2, 0, 0), 1), planeX));
    // spans [-8, -6], completely in front
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(iAACubed(iaVector3d(-7, 0, 0), 1), planeX));

    // diagonal plane through the origin, the cube reaches h * sqrt(3) along the normal
    const double invSqrt3 = 1.0 / std::sqrt(3.0);
    iPlaned planeDiag(iaVector3d(invSqrt3, invSqrt3, invSqrt3), 0);
    const double reach = std::sqrt(3.0); // half edge 1

    // center just beyond the corner reach behind the plane -> behind
    IAUX_EXPECT_FALSE(iIntersection::inFrontOf(iAACubed(iaVector3d(-1, -1, -1) * ((reach + 0.01) * invSqrt3), 1), planeDiag));
    // center just within the corner reach -> corner pokes through
    IAUX_EXPECT_TRUE(iIntersection::inFrontOf(iAACubed(iaVector3d(-1, -1, -1) * ((reach - 0.01) * invSqrt3), 1), planeDiag));
}

IAUX_TEST(IntersectionTests, CubeSphereIntersect)
{
    iAACubed cube(iaVector3d(0, 0, 0), 1);

    // sphere inside the cube
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(0, 0, 0), 0.1)));

    // sphere overlapping a face
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.5, 0, 0), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(0, -1.5, 0), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(0, 0, 1.5), 1)));

    // sphere clearly separated along one axis
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(3, 0, 0), 1)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(0, 3, 0), 1)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(0, 0, -3), 1)));

    // near an edge: closest cube point (1, 1, 0) is ~1.27 away -> no intersection
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.9, 1.9, 0), 1)));
    // near an edge but within reach: closest point (1, 1, 0) is ~0.71 away
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.5, 1.5, 0), 1)));

    // near a corner: closest cube point (1, 1, 1) is sqrt(3) * 0.8 ~ 1.39 away
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.8, 1.8, 1.8), 1)));
    // near a corner but within reach: ~0.87 away
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.5, 1.5, 1.5), 1)));

    // fractional distances must not be truncated
    IAUX_EXPECT_FALSE(iIntersection::intersects(cube, iaSphered(iaVector3d(2.05, 0, 0), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(1.95, 0, 0), 1)));

    // large sphere enclosing the cube
    IAUX_EXPECT_TRUE(iIntersection::intersects(cube, iaSphered(iaVector3d(0.5, -0.5, 0.2), 10)));
}

IAUX_TEST(IntersectionTests, CubeCubeIntersect)
{
    iAACubed a(iaVector3d(0, 0, 0), 1);

    IAUX_EXPECT_TRUE(iIntersection::intersects(a, a));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAACubed(iaVector3d(1, 0.5, -0.5), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iAACubed(iaVector3d(1, 0.5, -0.5), 1), a));

    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAACubed(iaVector3d(3, 0, 0), 1)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAACubed(iaVector3d(0, -3, 0), 1)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAACubed(iaVector3d(0, 0, 3), 1)));

    // fractional distances must not be truncated: gap of 0.4 on every axis
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAACubed(iaVector3d(1.9, 1.9, 1.9), 0.5)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAACubed(iaVector3d(2.05, 0, 0), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAACubed(iaVector3d(1.95, 0, 0), 1)));

    // touching faces count as intersecting
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAACubed(iaVector3d(2, 0, 0), 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAACubed(iaVector3d(0, -2, 0), 1)));
    // touching only at a corner
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAACubed(iaVector3d(2, 2, 2), 1)));
}

IAUX_TEST(IntersectionTests, CubeIntersectsFrustum)
{
    iaMatrixd matrix;
    matrix.perspective(90, 1, 10, 100);
    iFrustumd frustum(matrix);

    IAUX_EXPECT_TRUE(iIntersection::intersects(iAACubed(iaVector3d(0, 0, -50), 1), frustum));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iAACubed(iaVector3d(0, 0, -50), 500), frustum));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iAACubed(iaVector3d(0, 0, 5), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iAACubed(iaVector3d(0, 0, -150), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iAACubed(iaVector3d(100, 0, -50), 1), frustum));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iAACubed(iaVector3d(0, -100, -50), 1), frustum));
}

IAUX_TEST(IntersectionTests, PointCubeIntersect)
{
    iAACubed cube(iaVector3d(10, 20, 30), 5);

    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(10, 20, 30), cube));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(14.9, 24.9, 25.1), cube));

    // points on the surface count as inside
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(15, 20, 30), cube));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(10, 25, 30), cube));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(10, 20, 35), cube));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(4.9, 20, 30), cube));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(15.1, 20, 30), cube));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(10, 20, 35.5), cube));
}

IAUX_TEST(IntersectionTests, BoxBoxIntersect)
{
    iAABoxd a(iaVector3d(0, 0, 0), iaVector3d(1, 2, 3));

    IAUX_EXPECT_TRUE(iIntersection::intersects(a, a));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAABoxd(iaVector3d(1.5, 0, 0), iaVector3d(1, 1, 1))));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAABoxd(iaVector3d(0, 3.5, 0), iaVector3d(1, 2, 1))));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iAABoxd(iaVector3d(0, 0, -5), iaVector3d(0.5, 0.5, 2.5))));

    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAABoxd(iaVector3d(2.5, 0, 0), iaVector3d(1, 1, 1))));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAABoxd(iaVector3d(0, 4.5, 0), iaVector3d(1, 2, 1))));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iAABoxd(iaVector3d(0, 0, 7), iaVector3d(0.5, 0.5, 2.5))));
}

IAUX_TEST(IntersectionTests, PointBoxIntersect)
{
    iAABoxd box(iaVector3d(0, 0, 0), iaVector3d(1, 2, 3));

    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(0, 0, 0), box));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(0.9, -1.9, 2.9), box));

    // points on the surface count as inside
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(1, 0, 0), box));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector3d(0, -2, 0), box));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(1.1, 0, 0), box));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(0, -2.1, 0), box));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector3d(0, 0, 3.5), box));
}

IAUX_TEST(IntersectionTests, PointRectangleIntersect)
{
    iaRectangled rectangle(10, 20, 30, 40);

    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(20, 30), rectangle));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(10, 20), rectangle));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(40, 60), rectangle));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(9.9, 30), rectangle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(20, 19.9), rectangle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(40.1, 30), rectangle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(20, 60.1), rectangle));
}

IAUX_TEST(IntersectionTests, CircleRectangleIntersect)
{
    iaRectangled rectangle(0, 0, 10, 10);

    // center inside
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(5, 5, 1), rectangle));

    // overlapping an edge
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(-1, 5, 2), rectangle));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(5, 11, 2), rectangle));

    // touching an edge
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(12, 5, 2), rectangle));

    // near a corner: closest point is the corner (10, 10), distance sqrt(2) ~ 1.41
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(11, 11, 1.5), rectangle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(11, 11, 1.4), rectangle));

    // separated
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(-3, 5, 2), rectangle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(5, 13, 2), rectangle));
}

IAUX_TEST(IntersectionTests, RectangleRectangleIntersect)
{
    iaRectangled a(0, 0, 10, 10);

    IAUX_EXPECT_TRUE(iIntersection::intersects(a, a));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iaRectangled(5, 5, 10, 10)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaRectangled(5, 5, 10, 10), a));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iaRectangled(2, 2, 3, 3)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iaRectangled(-5, -5, 20, 20)));

    // touching edges
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iaRectangled(10, 0, 10, 10)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(a, iaRectangled(0, 10, 10, 10)));

    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iaRectangled(10.1, 0, 10, 10)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iaRectangled(-10.1, 0, 10, 10)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iaRectangled(0, 10.1, 10, 10)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(a, iaRectangled(0, -10.1, 10, 10)));
}

IAUX_TEST(IntersectionTests, CircleCircleIntersect)
{
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(1, 0, 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(0, 0, 1)));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(0, 0, 5), iaCircled(1, 1, 0.5)));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(3, 0, 1)));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(0, -5, 2)));

    // overlapping, but rA^2 + rB^2 = 2 < 1.5^2 = 2.25 would have said no
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(1.5, 0, 1)));
    // just touching: distance 3 == 1 + 2
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(3, 0, 2)));
    // just apart
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaCircled(0, 0, 1), iaCircled(3.01, 0, 2)));
    // symmetric
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaCircled(1.5, 0, 1), iaCircled(0, 0, 1)));
}

IAUX_TEST(IntersectionTests, PointCircleIntersect)
{
    iaCircled circle(2, 3, 2);

    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(2, 3), circle));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(4, 3), circle));
    IAUX_EXPECT_TRUE(iIntersection::intersects(iaVector2d(2, 1), circle));

    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(4.1, 3), circle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(2, 5.1), circle));
    IAUX_EXPECT_FALSE(iIntersection::intersects(iaVector2d(4, 5), circle));
}

IAUX_TEST(IntersectionTests, PlaneRayIntersect)
{
    // plane z = 5
    iPlaned plane(iaVector3d(0, 0, 1), 5);
    iaVector3d hit;

    // straight up
    IAUX_EXPECT_TRUE(iIntersection::intersects(plane, iRayd(iaVector3d(1, 2, 0), iaVector3d(0, 0, 1)), hit));
    IAUX_EXPECT_NEAR(hit._x, 1.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._y, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._z, 5.0, 1e-9);

    // diagonal, direction not normalized
    IAUX_EXPECT_TRUE(iIntersection::intersects(plane, iRayd(iaVector3d(1, 2, 0), iaVector3d(2, 0, 2)), hit));
    IAUX_EXPECT_NEAR(hit._x, 6.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._y, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._z, 5.0, 1e-9);

    // coming from above
    IAUX_EXPECT_TRUE(iIntersection::intersects(plane, iRayd(iaVector3d(-3, 4, 10), iaVector3d(0, 0, -1)), hit));
    IAUX_EXPECT_NEAR(hit._x, -3.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._y, 4.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._z, 5.0, 1e-9);

    // tilted plane through (1, 1, 0) with normal (1, 1, 0) / sqrt(2)
    const double invSqrt2 = 1.0 / std::sqrt(2.0);
    iPlaned tilted(iaVector3d(invSqrt2, invSqrt2, 0), std::sqrt(2.0));
    IAUX_EXPECT_TRUE(iIntersection::intersects(tilted, iRayd(iaVector3d(0, 0, 3), iaVector3d(1, 0, 0)), hit));
    IAUX_EXPECT_NEAR(hit._x, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._y, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(hit._z, 3.0, 1e-9);

    // parallel to the plane
    IAUX_EXPECT_FALSE(iIntersection::intersects(plane, iRayd(iaVector3d(0, 0, 0), iaVector3d(1, 1, 0)), hit));

    // float precision instantiates too
    iaVector3f hitf;
    IAUX_EXPECT_TRUE(iIntersection::intersects(iPlanef(iaVector3f(0, 1, 0), -2), iRayf(iaVector3f(0, 3, 0), iaVector3f(0, -1, 0)), hitf));
    IAUX_EXPECT_NEAR(hitf._y, -2.0f, 1e-5f);
}
