#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

IAUX_TEST(Vector3Tests, Initial)
{
	iaVector3d vec;

	IAUX_EXPECT_EQUAL(vec._x, 0);
	IAUX_EXPECT_EQUAL(vec._y, 0);
	IAUX_EXPECT_EQUAL(vec._z, 0);
}

IAUX_TEST(Vector3Tests, Convert)
{
	iaVector3d vec(1, 2, 3);
	iaVector3f vec2 = vec.convert<float32>();

	IAUX_EXPECT_EQUAL(vec2._x, 1.0f);
	IAUX_EXPECT_EQUAL(vec2._y, 2.0f);
	IAUX_EXPECT_EQUAL(vec2._z, 3.0f);
}

IAUX_TEST(Vector3Tests, Vector3dParamCtor)
{
	iaVector3d vec(1.0, -2.0, 3.0);

	IAUX_EXPECT_TRUE(vec._x == 1.0 && vec._y == -2.0 && vec._z == 3.0);
}

IAUX_TEST(Vector3Tests, Vector3dLenghtZero)
{
	iaVector3d vec;
	float64 length = vec.length();

	IAUX_EXPECT_EQUAL(length, 0.0);
}

IAUX_TEST(Vector3Tests, Vector3dLenght)
{
	iaVector3d vec(3.0, 0.0, 4.0);
	float64 length = vec.length();

	IAUX_EXPECT_EQUAL(length, 5.0);
}

IAUX_TEST(Vector3Tests, Vector3dLenght2)
{
	iaVector3d vec(0.0, 3.0, 4.0);
	float64 length = vec.length2();

	IAUX_EXPECT_EQUAL(length, 25.0);
}

IAUX_TEST(Vector3Tests, Vector3dDistance)
{
	iaVector3d vec1(4.0, 5.0, 3.0);
	iaVector3d vec2(1.0, 1.0, 3.0);
	float64 distance = vec1.distance(vec2);

	IAUX_EXPECT_EQUAL(distance, 5.0);
}

IAUX_TEST(Vector3Tests, Vector3dDistance2)
{
	iaVector3d vec1(4.0, 7.0, 5.0);
	iaVector3d vec2(1.0, 7.0, 1.0);
	float64 distance = vec1.distance2(vec2);

	IAUX_EXPECT_EQUAL(distance, 25.0);
}

IAUX_TEST(Vector3Tests, Vector3dAngle)
{
	iaVector3d vec1(1.0, 0.0, 0.0);
	iaVector3d vec2(0.0, 1.0, 0.0);
	float64 angle = vec1.angle(vec2);

	IAUX_EXPECT_EQUAL(angle, static_cast<float64>(M_PI) * 0.5);
}

IAUX_TEST(Vector3Tests, Vector3dSet)
{
	iaVector3d vec;
	vec.set(1, 2, 3);

	IAUX_EXPECT_TRUE(vec._x == 1.0 && vec._y == 2.0 && vec._z == 3.0);
}

IAUX_TEST(Vector3Tests, Vector3dGetData)
{
	float64 *data = 0;
	iaVector3d vec(2.0, 3.0, 17.5);
	data = vec.getData();

	IAUX_EXPECT_TRUE(data[0] == 2.0 && data[1] == 3.0 && data[2] == 17.5);
}

IAUX_TEST(Vector3Tests, Vector3dNormalize)
{
	iaVector3d vec(10.2, 0.0, 0.0);
	vec.normalize();

	IAUX_EXPECT_TRUE(fabs(vec._x) > 0.9999999999 && fabs(vec._x) <= 1.0 &&
					 vec._y == 0 && vec._z == 0);
}

IAUX_TEST(Vector3Tests, DotProduct)
{
	iaVector3d vecA(1.0, 0.0, 0.0);
	iaVector3d vecB(0.0, 1.0, 0.0);
	iaVector3d vecC(0.25, 0.1, 3.0);

	IAUX_EXPECT_EQUAL(vecA.dot(vecB), 0);
	IAUX_EXPECT_EQUAL(vecA.dot(vecA), 1);
	IAUX_EXPECT_EQUAL(vecA.dot(vecC), 0.25);
}

IAUX_TEST(Vector3Tests, Product)
{
	IAUX_EXPECT_EQUAL(iaVector3d(0.5, 0, 1.0) * iaVector3d(10, 2, 0.2), iaVector3d(5, 0, 0.2));

	iaVector3d a(0.5, 0, 0.25);
	a *= iaVector3d(10, 2, 4);
	IAUX_EXPECT_EQUAL(a, iaVector3d(5, 0, 1));
}
IAUX_TEST(Vector3Tests, ArithmeticCrossAndCompoundOperators)
{
    iaVector3d a(1.0, 2.0, 3.0);
    iaVector3d b(4.0, -5.0, 6.0);

    IAUX_EXPECT_EQUAL(a + b, iaVector3d(5.0, -3.0, 9.0));
    IAUX_EXPECT_EQUAL(a - b, iaVector3d(-3.0, 7.0, -3.0));
    IAUX_EXPECT_EQUAL(a * 2.0, iaVector3d(2.0, 4.0, 6.0));
    IAUX_EXPECT_EQUAL(iaVector3d(2.0, 4.0, 6.0) / 2.0, a);

    iaVector3d acc = a;
    acc += b;
    IAUX_EXPECT_EQUAL(acc, a + b);
    acc -= b;
    IAUX_EXPECT_EQUAL(acc, a);
    acc *= 3.0;
    IAUX_EXPECT_EQUAL(acc, iaVector3d(3.0, 6.0, 9.0));
    acc /= 3.0;
    IAUX_EXPECT_EQUAL(acc, a);
    acc *= b;
    IAUX_EXPECT_EQUAL(acc, iaVector3d(4.0, -10.0, 18.0));

    // Cross product
    iaVector3d x(1.0, 0.0, 0.0);
    iaVector3d y(0.0, 1.0, 0.0);
    iaVector3d z = x % y;
    IAUX_EXPECT_EQUAL(z, iaVector3d(0.0, 0.0, 1.0));
    // Anticommutativity
    IAUX_EXPECT_EQUAL(y % x, iaVector3d(0.0, 0.0, -1.0));
    // Parallel vectors cross to zero
    IAUX_EXPECT_TRUE((x % (x * 5.0)).zero());
}

IAUX_TEST(Vector3Tests, ProjectRejectAngleXZNegateZeroLerp)
{
    iaVector3d zero;
    IAUX_EXPECT_TRUE(zero.zero());
    zero.normalize();
    IAUX_EXPECT_TRUE(zero.zero());

    iaVector3d v(3.0, 4.0, 0.0);
    iaVector3d axis(1.0, 0.0, 0.0);
    iaVector3d proj = v.project(axis);
    iaVector3d rej = v.reject(axis);
    IAUX_EXPECT_NEAR(proj._x, 3.0, 1e-9);
    IAUX_EXPECT_NEAR(proj._y, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(rej._x, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(rej._y, 4.0, 1e-9);
    // proj + rej == v
    IAUX_EXPECT_NEAR((proj + rej).distance(v), 0.0, 1e-9);

    IAUX_EXPECT_NEAR(iaVector3d(1.0, 0.0, 0.0).angleXZ(), 0.0, 1e-6);

    iaVector3d u(1.0, -2.0, 3.0);
    const iaVector3d &cu = u;
    IAUX_EXPECT_EQUAL(cu[0], 1.0);
    IAUX_EXPECT_EQUAL(cu[1], -2.0);
    IAUX_EXPECT_EQUAL(cu[2], 3.0);
    u[2] = 9.0;
    IAUX_EXPECT_EQUAL(u._z, 9.0);
    u.negate();
    IAUX_EXPECT_EQUAL(u, iaVector3d(-1.0, 2.0, -9.0));
    IAUX_EXPECT_TRUE(u != iaVector3d(1.0, 2.0, -9.0));

    iaVector3d l = lerp(iaVector3d(0.0, 0.0, 0.0), iaVector3d(4.0, 8.0, 12.0), 0.5);
    IAUX_EXPECT_EQUAL(l, iaVector3d(2.0, 4.0, 6.0));
}
