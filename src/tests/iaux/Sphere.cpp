#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaSphere.h>
using namespace iaux;

IAUX_TEST(SphereTests, Initial)
{
    iaSphered sphere;

    IAUX_EXPECT_EQUAL(sphere._center, iaVector3d());
    IAUX_EXPECT_EQUAL(sphere._radius, 1.0);

    iaSpheref sphereF(iaVector3f(1.0f, 2.0f, 3.0f), 4.5f);
    IAUX_EXPECT_EQUAL(sphereF._center, iaVector3f(1.0f, 2.0f, 3.0f));
    IAUX_EXPECT_NEAR(sphereF._radius, 4.5f, 1e-6f);
}

IAUX_TEST(SphereTests, Compare)
{
    iaSphered a(iaVector3d(1.0, 2.0, 3.0), 5.0);
    iaSphered b(iaVector3d(1.0, 2.0, 3.0), 5.0);
    iaSphered diffCenter(iaVector3d(1.0, 2.0, 4.0), 5.0);
    iaSphered diffRadius(iaVector3d(1.0, 2.0, 3.0), 6.0);

    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);
    IAUX_EXPECT_FALSE(a == diffCenter);
    IAUX_EXPECT_TRUE(a != diffCenter);
    IAUX_EXPECT_FALSE(a == diffRadius);
    IAUX_EXPECT_TRUE(a != diffRadius);
}

IAUX_TEST(SphereTests, MergeContained)
{
    // Other sphere completely inside this sphere -> unchanged
    iaSphered outer(iaVector3d(0.0, 0.0, 0.0), 10.0);
    iaSphered inner(iaVector3d(2.0, 1.0, -1.0), 3.0);
    outer.merge(inner);
    IAUX_EXPECT_EQUAL(outer._center, iaVector3d(0.0, 0.0, 0.0));
    IAUX_EXPECT_NEAR(outer._radius, 10.0, 1e-9);

    // Self-merge -> unchanged
    outer.merge(outer);
    IAUX_EXPECT_EQUAL(outer._center, iaVector3d(0.0, 0.0, 0.0));
    IAUX_EXPECT_NEAR(outer._radius, 10.0, 1e-9);

    // This sphere completely inside other sphere -> adopts other
    iaSphered small(iaVector3d(2.0, 1.0, -1.0), 3.0);
    small.merge(outer);
    IAUX_EXPECT_EQUAL(small._center, iaVector3d(0.0, 0.0, 0.0));
    IAUX_EXPECT_NEAR(small._radius, 10.0, 1e-9);
}

IAUX_TEST(SphereTests, MergeDisjointAndOverlapping)
{
    // Disjoint equal radii: [-1, 1] and [3, 5] -> center 2, radius 3
    iaSphered a(iaVector3d(0.0, 0.0, 0.0), 1.0);
    a.merge(iaSphered(iaVector3d(4.0, 0.0, 0.0), 1.0));
    IAUX_EXPECT_NEAR(a._center._x, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(a._center._y, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(a._center._z, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(a._radius, 3.0, 1e-9);

    // Overlapping equal radii: [-2, 2] and [0, 4] -> center 1, radius 3
    iaSphered b(iaVector3d(0.0, 0.0, 0.0), 2.0);
    b.merge(iaSphered(iaVector3d(2.0, 0.0, 0.0), 2.0));
    IAUX_EXPECT_NEAR(b._center._x, 1.0, 1e-9);
    IAUX_EXPECT_NEAR(b._radius, 3.0, 1e-9);

    // Asymmetric radii: [-1, 1] and [3, 7] -> center 3, radius 4
    iaSphered c(iaVector3d(0.0, 0.0, 0.0), 1.0);
    c.merge(iaSphered(iaVector3d(5.0, 0.0, 0.0), 2.0));
    IAUX_EXPECT_NEAR(c._center._x, 3.0, 1e-9);
    IAUX_EXPECT_NEAR(c._radius, 4.0, 1e-9);

    // 3D diagonal merge: distance 5 along (3, 4, 0)
    iaSphered d(iaVector3d(0.0, 0.0, 0.0), 1.0);
    d.merge(iaSphered(iaVector3d(3.0, 4.0, 0.0), 1.0));
    IAUX_EXPECT_NEAR(d._center._x, 1.5, 1e-9);
    IAUX_EXPECT_NEAR(d._center._y, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(d._center._z, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(d._radius, 3.5, 1e-9);
}
