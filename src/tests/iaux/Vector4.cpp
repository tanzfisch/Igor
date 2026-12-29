#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaVector4.h>
using namespace iaux;

IAUX_TEST(Vector4Tests, Initial)
{
	iaVector4d vec;

	IAUX_EXPECT_EQUAL(vec._x, 0);
	IAUX_EXPECT_EQUAL(vec._y, 0);
	IAUX_EXPECT_EQUAL(vec._z, 0);
	IAUX_EXPECT_EQUAL(vec._w, 1);
}

IAUX_TEST(Vector4Tests, Convert)
{
	iaVector4d vec(1, 2, 3, 4);
	iaVector4f vec2 = vec.convert<float32>();

	IAUX_EXPECT_EQUAL(vec2._x, 1.0f);
	IAUX_EXPECT_EQUAL(vec2._y, 2.0f);
	IAUX_EXPECT_EQUAL(vec2._z, 3.0f);
	IAUX_EXPECT_EQUAL(vec2._w, 4.0f);
}
IAUX_TEST(Vector4Tests, ConstructorsAndSet)
{
    iaVector4d v4(1.0, 2.0, 3.0, 4.0);
    IAUX_EXPECT_EQUAL(v4._x, 1.0);
    IAUX_EXPECT_EQUAL(v4._y, 2.0);
    IAUX_EXPECT_EQUAL(v4._z, 3.0);
    IAUX_EXPECT_EQUAL(v4._w, 4.0);

    iaVector4d v3Param(5.0, 6.0, 7.0);
    IAUX_EXPECT_EQUAL(v3Param._x, 5.0);
    IAUX_EXPECT_EQUAL(v3Param._y, 6.0);
    IAUX_EXPECT_EQUAL(v3Param._z, 7.0);
    IAUX_EXPECT_EQUAL(v3Param._w, 1.0);

    iaVector4d fromVec3(iaVector3d(-1.0, -2.0, -3.0));
    IAUX_EXPECT_EQUAL(fromVec3._x, -1.0);
    IAUX_EXPECT_EQUAL(fromVec3._y, -2.0);
    IAUX_EXPECT_EQUAL(fromVec3._z, -3.0);
    IAUX_EXPECT_EQUAL(fromVec3._w, 1.0);

    iaVector4d copy(v4);
    IAUX_EXPECT_EQUAL(copy, v4);

    copy.set(-5.0, -6.0, -7.0, 0.0);
    IAUX_EXPECT_EQUAL(copy._x, -5.0);
    IAUX_EXPECT_EQUAL(copy._y, -6.0);
    IAUX_EXPECT_EQUAL(copy._z, -7.0);
    IAUX_EXPECT_EQUAL(copy._w, 0.0);
}

IAUX_TEST(Vector4Tests, AssignmentEqualityIndexGetDataLerp)
{
    iaVector4d a(1.0, 2.0, 3.0, 9.0);
    iaVector4d b;
    b = a;
    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);

    // Assigning iaVector3 leaves _w unchanged
    b = iaVector3d(10.0, 20.0, 30.0);
    IAUX_EXPECT_EQUAL(b._x, 10.0);
    IAUX_EXPECT_EQUAL(b._y, 20.0);
    IAUX_EXPECT_EQUAL(b._z, 30.0);
    IAUX_EXPECT_EQUAL(b._w, 9.0);
    IAUX_EXPECT_TRUE(a != b);

    // Self-assignment
    b = b;
    IAUX_EXPECT_EQUAL(b._w, 9.0);

    // Index & getData (const and non-const)
    const iaVector4d &cb = b;
    IAUX_EXPECT_EQUAL(cb[0], 10.0);
    IAUX_EXPECT_EQUAL(cb[3], 9.0);
    IAUX_EXPECT_EQUAL(cb.getData()[2], 30.0);
    b[1] = -99.0;
    IAUX_EXPECT_EQUAL(b.getData()[1], -99.0);

    iaVector4d l = lerp(iaVector4d(0.0, 0.0, 0.0, 0.0), iaVector4d(2.0, 4.0, 6.0, 8.0), 0.5);
    IAUX_EXPECT_EQUAL(l, iaVector4d(1.0, 2.0, 3.0, 4.0));
}
