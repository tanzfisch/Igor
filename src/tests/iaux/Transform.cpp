#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaTransform.h>
#include <sstream>
#include <type_traits>
using namespace iaux;

IAUX_TEST(TransformTests, Initial)
{
	iaTransformd trans;

	IAUX_EXPECT_EQUAL(trans._position, iaVector3d());
	IAUX_EXPECT_EQUAL(trans._scale, iaVector3d(1, 1, 1));
	IAUX_EXPECT_EQUAL(trans._orientation, iaQuaterniond(1, 0, 0, 0));

	IAUX_EXPECT_FALSE(trans.hasRotation());
	IAUX_EXPECT_FALSE(trans.hasScale());
	IAUX_EXPECT_FALSE(trans.hasTranslation());
}

IAUX_TEST(TransformTests, Compare)
{
	iaTransformd transA;
	iaTransformd transB;
	transB._orientation = iaQuaterniond::fromEuler(1, 2, 3);
	iaTransformd transC;
	transC._orientation = iaQuaterniond::fromEuler(1, 2, 3);

	IAUX_EXPECT_NOT_EQUAL(transA, transB);
	IAUX_EXPECT_EQUAL(transC, transB);
}

IAUX_TEST(TransformTests, getMatrix)
{
	iaVector3d translate(1, 2, 3);
	iaVector3d rotate(1.0, -0.4, 0.3);
	iaVector3d scale(1, 0.5, 1);
	iaTransformd transA(translate, iaQuaterniond::fromEuler(rotate), scale);

	iaMatrixd foo;
	foo.rotate(rotate);
	auto bar = iaQuaterniond::fromEuler(rotate).toMatrix();

	IAUX_EXPECT_NEAR_MATRIX(foo, bar, 0.00001);

	iaMatrixd matrixA = transA.getMatrix();

	iaMatrixd matrixB;
	matrixB.translate(translate);
	matrixB.rotate(rotate);
	matrixB.scale(scale);

 	IAUX_EXPECT_NEAR_MATRIX(matrixA, matrixB, 0.0000001);
}

IAUX_TEST(TransformTests, Multiply)
{
	iaVector3d translateA(1.0, 2.0, -3.0);
	iaVector3d rotateA(0.0, 0.2, 0.2);
	iaVector3d scaleA(1.0, 1.0, 0.1);
	iaTransformd transA(translateA, iaQuaterniond::fromEuler(rotateA), scaleA);
	iaMatrixd matrixA = transA.getMatrix();

	iaVector3d translateB(-5.0, 4.0, -10.0);
	iaVector3d rotateB(0.0, 0.0, 0.0);
	iaVector3d scaleB(1.0, 0.1, 1.0);
	iaTransformd transB(translateB, iaQuaterniond::fromEuler(rotateB), scaleB);
	iaMatrixd matrixB = transB.getMatrix();

	iaTransformd transC = transA * transB;
	iaMatrixd matrixC = matrixA * matrixB;

	IAUX_EXPECT_NEAR_MATRIX(matrixC, transC.getMatrix(), 0.00001);
}

IAUX_TEST(TransformTests, MultiplyVector)
{
	iaTransformd trans(iaVector3d(10,10,0), iaQuaterniond::fromEuler(0.1, -0.2, 0.4), iaVector3d(1,1,1));
	iaVector3d vec(-3,5,10);

	iaVector3d transformed = trans.applyTo(vec);

	iaTransformd inv = trans.inverse();

	iaVector3d untransformed = inv.applyTo(transformed);

	IAUX_EXPECT_NEAR(untransformed._x, vec._x, 0.00000001);
	IAUX_EXPECT_NEAR(untransformed._y, vec._y, 0.00000001);
	IAUX_EXPECT_NEAR(untransformed._z, vec._z, 0.00000001);
}
IAUX_TEST(TransformTests, FlagsSetIdentityAndCompoundMultiply)
{
    iaTransformd t;
    IAUX_EXPECT_FALSE(t.hasTranslation());
    IAUX_EXPECT_FALSE(t.hasRotation());
    IAUX_EXPECT_FALSE(t.hasScale());

    // Identity applyTo is no-op
    iaVector3d p(3.0, -4.0, 5.0);
    iaVector3d tp = t.applyTo(p);
    IAUX_EXPECT_NEAR(tp._x, p._x, 1e-9);
    IAUX_EXPECT_NEAR(tp._y, p._y, 1e-9);
    IAUX_EXPECT_NEAR(tp._z, p._z, 1e-9);

    t.set(iaVector3d(1.0, 2.0, 3.0), iaQuaterniond::fromEuler(0.1, 0.2, 0.3), iaVector3d(2.0, 2.0, 2.0));
    IAUX_EXPECT_TRUE(t.hasTranslation());
    IAUX_EXPECT_TRUE(t.hasRotation());
    IAUX_EXPECT_TRUE(t.hasScale());

    iaTransformd inv = t.inverse();
    iaTransformd combined = t;
    combined *= inv;
    iaMatrixd id;
    IAUX_EXPECT_NEAR_MATRIX(combined.getMatrix(), id, 1e-6);

    t.identity();
    IAUX_EXPECT_FALSE(t.hasTranslation());
    IAUX_EXPECT_FALSE(t.hasRotation());
    IAUX_EXPECT_FALSE(t.hasScale());

    std::wstringstream ss;
    ss << t;
    IAUX_EXPECT_FALSE(ss.str().empty());
}

IAUX_TEST(TransformTests, Lerp)
{
    iaTransformd a(iaVector3d(0.0, 0.0, 0.0), iaQuaterniond(), iaVector3d(1.0, 1.0, 1.0));
    iaTransformd b(iaVector3d(10.0, 20.0, 30.0), iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), M_PI * 0.5), iaVector3d(3.0, 5.0, 7.0));

    iaTransformd l0 = lerp(a, b, 0.0);
    IAUX_EXPECT_EQUAL(l0._position, a._position);
    IAUX_EXPECT_EQUAL(l0._scale, a._scale);
    IAUX_EXPECT_NEAR(l0._orientation._w, a._orientation._w, 1e-6);

    iaTransformd l1 = lerp(a, b, 1.0);
    IAUX_EXPECT_NEAR(l1._position._x, 10.0, 1e-6);
    IAUX_EXPECT_NEAR(l1._scale._z, 7.0, 1e-6);
    IAUX_EXPECT_NEAR(l1._orientation._w, b._orientation._w, 1e-6);
    IAUX_EXPECT_NEAR(l1._orientation._y, b._orientation._y, 1e-6);

    iaTransformd lMid = lerp(a, b, 0.5);
    IAUX_EXPECT_NEAR(lMid._position._x, 5.0, 1e-6);
    IAUX_EXPECT_NEAR(lMid._position._y, 10.0, 1e-6);
    IAUX_EXPECT_NEAR(lMid._position._z, 15.0, 1e-6);
    IAUX_EXPECT_NEAR(lMid._scale._x, 2.0, 1e-6);
    IAUX_EXPECT_NEAR(lMid._scale._y, 3.0, 1e-6);
    IAUX_EXPECT_NEAR(lMid._scale._z, 4.0, 1e-6);

    iaQuaterniond expectedMid = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), M_PI * 0.25);
    IAUX_EXPECT_NEAR(lMid._orientation._w, expectedMid._w, 1e-6);
    IAUX_EXPECT_NEAR(lMid._orientation._x, expectedMid._x, 1e-6);
    IAUX_EXPECT_NEAR(lMid._orientation._y, expectedMid._y, 1e-6);
    IAUX_EXPECT_NEAR(lMid._orientation._z, expectedMid._z, 1e-6);
}

IAUX_TEST(TransformTests, FloatTransform)
{
    static_assert(std::is_same<iaTransformf, iaTransform<float32>>::value, "iaTransformf must use float32");
    static_assert(std::is_same<iaTransformd, iaTransform<float64>>::value, "iaTransformd must use float64");

    const iaTransformf identity;
    IAUX_EXPECT_FALSE(identity.hasTranslation());
    IAUX_EXPECT_FALSE(identity.hasRotation());
    IAUX_EXPECT_FALSE(identity.hasScale());

    iaTransformf t;
    t._position = iaVector3f(1.0f, 2.0f, 3.0f);
    IAUX_EXPECT_TRUE(t.hasTranslation());
    IAUX_EXPECT_FALSE(t.hasRotation());
    IAUX_EXPECT_FALSE(t.hasScale());

    t.identity();
    t._orientation = iaQuaternionf::fromAxisAngle(iaVector3f(0.0f, 1.0f, 0.0f), static_cast<float32>(M_PI * 0.5));
    IAUX_EXPECT_FALSE(t.hasTranslation());
    IAUX_EXPECT_TRUE(t.hasRotation());
    IAUX_EXPECT_FALSE(t.hasScale());

    t.identity();
    t._scale = iaVector3f(2.0f, 3.0f, 4.0f);
    IAUX_EXPECT_FALSE(t.hasTranslation());
    IAUX_EXPECT_FALSE(t.hasRotation());
    IAUX_EXPECT_TRUE(t.hasScale());

    t._position = iaVector3f(1.0f, 2.0f, 3.0f);
    const iaVector3f applied = t.applyTo(iaVector3f(1.0f, 1.0f, 1.0f));
    IAUX_EXPECT_NEAR(applied._x, 3.0f, 1e-5f);
    IAUX_EXPECT_NEAR(applied._y, 5.0f, 1e-5f);
    IAUX_EXPECT_NEAR(applied._z, 7.0f, 1e-5f);

    const iaTransformf mid = lerp(identity, t, 0.5f);
    IAUX_EXPECT_NEAR(mid._position._x, 0.5f, 1e-5f);
    IAUX_EXPECT_NEAR(mid._scale._z, 2.5f, 1e-5f);
    IAUX_EXPECT_NEAR(mid._orientation.norm(), 1.0f, 1e-5f);
}
