#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaVector2.h>
using namespace iaux;

IAUX_TEST(Vector2Tests, Initial)
{
	iaVector2d vec;

	IAUX_EXPECT_EQUAL(vec._x, 0);
	IAUX_EXPECT_EQUAL(vec._y, 0);
}

IAUX_TEST(Vector2Tests, Convert)
{
	iaVector2d vec(1, 2);

	iaVector2f vec2 = vec.convert<float32>();

	IAUX_EXPECT_EQUAL(vec2._x, 1.0f);
	IAUX_EXPECT_EQUAL(vec2._y, 2.0f);
}

IAUX_TEST(Vector2Tests, Vector2dParamCtor)
{
	iaVector2d vec(1.0, 2.0);

	IAUX_EXPECT_EQUAL(vec._x, 1.0);
	IAUX_EXPECT_EQUAL(vec._y, 2.0);
}

IAUX_TEST(Vector2Tests, Vector2dLenghtZero)
{
	iaVector2d vec;
	float64 length = vec.length();

	IAUX_EXPECT_EQUAL(length, 0.0);
}

IAUX_TEST(Vector2Tests, Vector2dLenght)
{
	iaVector2d vec(3.0, 4.0);
	float64 length = vec.length();

	IAUX_EXPECT_EQUAL(length, 5.0);
}

IAUX_TEST(Vector2Tests, Vector2dLenght2)
{
	iaVector2d vec(3.0, 4.0);
	float64 length = vec.length2();

	IAUX_EXPECT_EQUAL(length, 25.0);
}

IAUX_TEST(Vector2Tests, Vector2dDistance)
{
	iaVector2d vec1(4.0, 5.0);
	iaVector2d vec2(1.0, 1.0);
	float64 distance = vec1.distance(vec2);

	IAUX_EXPECT_EQUAL(distance, 5.0);
}

IAUX_TEST(Vector2Tests, Vector2dDistance2)
{
	iaVector2d vec1(4.0, 5.0);
	iaVector2d vec2(1.0, 1.0);
	float64 distance = vec1.distance2(vec2);

	IAUX_EXPECT_EQUAL(distance, 25.0);
}

IAUX_TEST(Vector2Tests, Vector2dAngleX)
{
	iaVector2d vec1(0.0, 1.0);
	float64 angle1 = vec1.angle();

	IAUX_EXPECT_EQUAL(angle1, 90.0 * IGOR_GRAD2RAD);

	iaVector2d vec2(1.0, 0.0);
	float64 angle2 = vec2.angle();

	IAUX_EXPECT_EQUAL(angle2, 0.0 * IGOR_GRAD2RAD);

	iaVector2d vec3(0.0, -1.0);
	float64 angle3 = vec3.angle();

	IAUX_EXPECT_EQUAL(angle3, -90.0 * IGOR_GRAD2RAD);

	iaVector2d vec4(-1.0, 0.0);
	float64 angle4 = vec4.angle();

	IAUX_EXPECT_EQUAL(angle4, 180.0 * IGOR_GRAD2RAD);
}

IAUX_TEST(Vector2Tests, Vector2dAngle)
{
	iaVector2d vec1(1.0, 0.0);
	iaVector2d vec2(0.0, 1.0);
	float64 angle = vec1.angle(vec2);

	IAUX_EXPECT_EQUAL(angle, static_cast<float64>(M_PI) * 0.5);
}

IAUX_TEST(Vector2Tests, Vector2dSet)
{
	iaVector2d vec;
	vec.set(1, 2);

	IAUX_EXPECT_TRUE(vec._x == 1.0 &&
					 vec._y == 2.0);
}

IAUX_TEST(Vector2Tests, Vector2dGetData)
{
	float64 *data = 0;
	iaVector2d vec(2, 3);
	data = vec.getData();

	IAUX_EXPECT_TRUE(data[0] == 2.0 &&
					 data[1] == 3.0);
}

IAUX_TEST(Vector2Tests, Vector2dRotateXY)
{
	iaVector2d vec(1.0, 0.0);
	vec.rotateXY(0.5 * static_cast<float64>(M_PI));

	IAUX_EXPECT_TRUE(fabs(vec._x) < 0.0000000001 &&
					 fabs(vec._y) > 0.9999999999);
}

IAUX_TEST(Vector2Tests, Vector2dNormalize)
{
	iaVector2d vec(10.2, 0.0);
	vec.normalize();

	IAUX_EXPECT_TRUE(fabs(vec._x) > 0.9999999999 &&
					 fabs(vec._x) <= 1.0 &&
					 vec._y == 0);
}

IAUX_TEST(Vector2Tests, DotProduct)
{
	iaVector2d vecA(1.0, 0.0);
	iaVector2d vecB(0.0, 1.0);
	iaVector2d vecC(0.25, 0.1);

	IAUX_EXPECT_EQUAL(vecA.dot(vecB), 0);
	IAUX_EXPECT_EQUAL(vecA.dot(vecA), 1);
	IAUX_EXPECT_EQUAL(vecA.dot(vecC), 0.25);
}

IAUX_TEST(Vector2Tests, Product)
{
	IAUX_EXPECT_EQUAL(iaVector2d(0.5, 0) * iaVector2d(10, 2), iaVector2d(5, 0));

	iaVector2d a(0.5, 0);
	a *= iaVector2d(10, 2);
	IAUX_EXPECT_EQUAL(a, iaVector2d(5, 0));
}
IAUX_TEST(Vector2Tests, ArithmeticAndCompoundOperators)
{
    iaVector2d a(2.0, -3.0);
    iaVector2d b(4.0, 5.0);

    IAUX_EXPECT_EQUAL(a + b, iaVector2d(6.0, 2.0));
    IAUX_EXPECT_EQUAL(a - b, iaVector2d(-2.0, -8.0));
    IAUX_EXPECT_EQUAL(a * 3.0, iaVector2d(6.0, -9.0));
    IAUX_EXPECT_EQUAL(iaVector2d(6.0, -9.0) / 3.0, a);

    iaVector2d acc = a;
    acc += b;
    IAUX_EXPECT_EQUAL(acc, iaVector2d(6.0, 2.0));
    acc -= b;
    IAUX_EXPECT_EQUAL(acc, a);
    acc *= 2.0;
    IAUX_EXPECT_EQUAL(acc, iaVector2d(4.0, -6.0));
    acc /= 2.0;
    IAUX_EXPECT_EQUAL(acc, a);
    acc *= b;
    IAUX_EXPECT_EQUAL(acc, iaVector2d(8.0, -15.0));

    // Self-assignment
    acc = acc;
    IAUX_EXPECT_EQUAL(acc, iaVector2d(8.0, -15.0));
}

IAUX_TEST(Vector2Tests, IndexZeroNegateLerpAndEdgeCases)
{
    iaVector2d zero;
    IAUX_EXPECT_TRUE(zero.zero());
    IAUX_EXPECT_NEAR(zero.distance(zero), 0.0, 1e-9);
    // Normalizing zero vector must not produce NaN
    zero.normalize();
    IAUX_EXPECT_TRUE(zero.zero());

    iaVector2d v(3.0, -4.0);
    IAUX_EXPECT_FALSE(v.zero());
    IAUX_EXPECT_EQUAL(v[0], 3.0);
    IAUX_EXPECT_EQUAL(v[1], -4.0);
    v[0] = 5.0;
    IAUX_EXPECT_EQUAL(v._x, 5.0);
    const iaVector2d &cv = v;
    IAUX_EXPECT_EQUAL(cv[0], 5.0);
    IAUX_EXPECT_EQUAL(cv[1], -4.0);
    IAUX_EXPECT_EQUAL(cv.getData()[1], -4.0);

    v.negate();
    IAUX_EXPECT_EQUAL(v, iaVector2d(-5.0, 4.0));
    IAUX_EXPECT_TRUE(v != iaVector2d(5.0, 4.0));

    iaVector2d l = lerp(iaVector2d(0.0, 10.0), iaVector2d(10.0, 20.0), 0.25);
    IAUX_EXPECT_NEAR(l._x, 2.5, 1e-9);
    IAUX_EXPECT_NEAR(l._y, 12.5, 1e-9);
}
