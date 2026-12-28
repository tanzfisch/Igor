#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaQuaternion.h>
using namespace iaux;

IAUX_TEST(QuaternionTests, Initial)
{
	iaQuaterniond quat;

	IAUX_EXPECT_EQUAL(quat._w, 1);
	IAUX_EXPECT_EQUAL(quat._x, 0);
	IAUX_EXPECT_EQUAL(quat._y, 0);
	IAUX_EXPECT_EQUAL(quat._z, 0);
}

IAUX_TEST(QuaternionTests, Initial2)
{
	iaQuaterniond quat(1, 0, 0, 0);

	IAUX_EXPECT_EQUAL(quat._w, 1);
	IAUX_EXPECT_EQUAL(quat._x, 0);
	IAUX_EXPECT_EQUAL(quat._y, 0);
	IAUX_EXPECT_EQUAL(quat._z, 0);
}

IAUX_TEST(QuaternionTests, InitialEulerX)
{
	iaQuaterniond quat = iaQuaterniond::fromEuler(M_PI * 0.5, 0.0, 0.0);

	IAUX_EXPECT_NEAR(quat._w, 0.7071, 0.00001);
	IAUX_EXPECT_NEAR(quat._x, 0.7071, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0.0, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0.0, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialEulerY)
{
	iaQuaterniond quat = iaQuaterniond::fromEuler(0.0, M_PI * 0.5, 0.0);

	IAUX_EXPECT_NEAR(quat._w, 0.7071, 0.00001);
	IAUX_EXPECT_NEAR(quat._x, 0.0, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0.7071, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0.0, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialEulerZ)
{
	iaQuaterniond quat = iaQuaterniond::fromEuler(0.0, 0.0, M_PI * 0.5);

	IAUX_EXPECT_NEAR(quat._w, 0.7071, 0.00001);
	IAUX_EXPECT_NEAR(quat._x, 0.0, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0.0, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0.7071, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialEuler)
{
	iaQuaterniond quat = iaQuaterniond::fromEuler(0.2, 0.3, -1.5);

	iaVector3d vec = quat.toEuler();

	IAUX_EXPECT_NEAR(vec._x, 0.2, 0.00001);
	IAUX_EXPECT_NEAR(vec._y, 0.3, 0.00001);
	IAUX_EXPECT_NEAR(vec._z, -1.5, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialEuler2)
{
	iaQuaterniond quat(iaQuaterniond::fromEuler(0.2, -0.9, -1.5));
	iaVector3d vec = quat.toEuler();

	IAUX_EXPECT_NEAR(vec._x, 0.2, 0.00001);
	IAUX_EXPECT_NEAR(vec._y, -0.9, 0.00001);
	IAUX_EXPECT_NEAR(vec._z, -1.5, 0.00001);
}


IAUX_TEST(QuaternionTests, InitialByAxisAngle2)
{
	iaQuaterniond quat = iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), 0.5 * M_PI);

	IAUX_EXPECT_NEAR(quat._x, 0.707107, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._w, 0.707107, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialByAxisAngle3)
{
	iaQuaterniond quat = iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), M_PI);

	IAUX_EXPECT_NEAR(quat._x, 1, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._w, 0, 0.00001);
}

IAUX_TEST(QuaternionTests, InitialByAxisAngle4)
{
	iaQuaterniond quat = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), 0.5 * M_PI);

	IAUX_EXPECT_NEAR(quat._x, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._y, 0.707107, 0.00001);
	IAUX_EXPECT_NEAR(quat._z, 0, 0.00001);
	IAUX_EXPECT_NEAR(quat._w, 0.707107, 0.00001);
}

IAUX_TEST(QuaternionTests, SetAxisAngle)
{
	iaQuaterniond quat = iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), 0.0);

	IAUX_EXPECT_EQUAL(quat._x, 0);
	IAUX_EXPECT_EQUAL(quat._y, 0);
	IAUX_EXPECT_EQUAL(quat._z, 0);
	IAUX_EXPECT_EQUAL(quat._w, 1);
}

IAUX_TEST(QuaternionTests, SetEuler)
{
	iaQuaterniond quat = iaQuaterniond::fromEuler(0.1, 0.2, 0.3);

	auto euler = quat.toEuler();
	IAUX_EXPECT_NEAR(euler._x, 0.1, 0.00001);
	IAUX_EXPECT_NEAR(euler._y, 0.2, 0.00001);
	IAUX_EXPECT_NEAR(euler._z, 0.3, 0.00001);
}

IAUX_TEST(QuaternionTests, SetEulerVec)
{
	iaVector3d rotation(0.1, -0.2, 0.3);

	iaQuaterniond quat = iaQuaterniond::fromEuler(rotation);

	auto euler = quat.toEuler();
	IAUX_EXPECT_NEAR(euler._x, 0.1, 0.00001);
	IAUX_EXPECT_NEAR(euler._y, -0.2, 0.00001);
	IAUX_EXPECT_NEAR(euler._z, 0.3, 0.00001);
}

IAUX_TEST(QuaternionTests, GetEulerVec)
{
	iaVector3d rotation(0.1, -0.2, 0.3);

	iaQuaterniond quat = iaQuaterniond::fromEuler(rotation);
	rotation = quat.toEuler();

	IAUX_EXPECT_NEAR(rotation._x, 0.1, 0.00001);
	IAUX_EXPECT_NEAR(rotation._y, -0.2, 0.00001);
	IAUX_EXPECT_NEAR(rotation._z, 0.3, 0.00001);
}

IAUX_TEST(QuaternionTests, SetDirect)
{
	iaQuaterniond quat;
	quat.set(0.5, 1.0, -2.0, 3.0);

	IAUX_EXPECT_EQUAL(quat._w, 0.5);
	IAUX_EXPECT_EQUAL(quat._x, 1.0);
	IAUX_EXPECT_EQUAL(quat._y, -2.0);
	IAUX_EXPECT_EQUAL(quat._z, 3.0);
}

IAUX_TEST(QuaternionTests, Identity)
{
	iaQuaterniond quat(2.0, 3.0, 4.0, 5.0);
	quat.identity();

	IAUX_EXPECT_EQUAL(quat._w, 1);
	IAUX_EXPECT_EQUAL(quat._x, 0);
	IAUX_EXPECT_EQUAL(quat._y, 0);
	IAUX_EXPECT_EQUAL(quat._z, 0);
}

IAUX_TEST(QuaternionTests, Euqal)
{
	iaQuaterniond a = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), 0.5 * M_PI);
	iaQuaterniond b = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), 0.5 * M_PI);

	IAUX_EXPECT_EQUAL(a, b);
}

IAUX_TEST(QuaternionTests, NotEuqal)
{
	iaQuaterniond a = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), 0.5 * M_PI);
	iaQuaterniond b = iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), 0.5 * M_PI);

	IAUX_EXPECT_NOT_EQUAL(a, b);
}

IAUX_TEST(QuaternionTests, Multiplication)
{
	iaQuaterniond q1 = {1, 2, 3, 4};
	iaQuaterniond q2 = {5, 6, 7, 8};

	iaQuaterniond result = q1 * q2;

	// Expected result from manual multiplication
	iaQuaterniond expected = {
		-60, // w
		12,	 // x
		30,	 // y
		24	 // z
	};

	IAUX_EXPECT_EQUAL(result, expected);
}

IAUX_TEST(QuaternionTests, RotateVector90DegreesAroundY) {
    iaVector3d original = {1.0f, 0.0f, 0.0f};

    float angle = M_PI / 2.0f; // 90 degrees in radians
    iaQuaterniond q = {
        std::cos(angle / 2.0f), // w
        0.0f,                   // x
        std::sin(angle / 2.0f), // y (rotation axis)
        0.0f                    // z
    };

    iaVector3d rotated = q.rotate(original);

    iaVector3d expected = {0.0f, 0.0f, -1.0f};

    IAUX_EXPECT_NEAR(rotated._x, expected._x, 0.00001);
	IAUX_EXPECT_NEAR(rotated._y, expected._y, 0.00001);
	IAUX_EXPECT_NEAR(rotated._z, expected._z, 0.00001);
}
IAUX_TEST(QuaternionTests, ArithmeticAndScalarOps)
{
    iaQuaterniond q1(1.0, 2.0, 3.0, 4.0);
    iaQuaterniond q2(5.0, 6.0, 7.0, 8.0);

    iaQuaterniond sum = q1 + q2;
    IAUX_EXPECT_EQUAL(sum, iaQuaterniond(6.0, 8.0, 10.0, 12.0));

    iaQuaterniond diff = q2 - q1;
    IAUX_EXPECT_EQUAL(diff, iaQuaterniond(4.0, 4.0, 4.0, 4.0));

    iaQuaterniond acc = q1;
    acc += q2;
    IAUX_EXPECT_EQUAL(acc, sum);
    acc -= q2;
    IAUX_EXPECT_EQUAL(acc, q1);

    iaQuaterniond scaled = q1 * 2.0;
    IAUX_EXPECT_EQUAL(scaled, iaQuaterniond(2.0, 4.0, 6.0, 8.0));
    acc *= 2.0;
    IAUX_EXPECT_EQUAL(acc, scaled);

    iaQuaterniond mulAcc = q1;
    mulAcc *= q2;
    IAUX_EXPECT_EQUAL(mulAcc, q1 * q2);

    iaQuaterniond neg = q1;
    neg.negate();
    IAUX_EXPECT_EQUAL(neg, iaQuaterniond(1.0, -2.0, -3.0, -4.0));

    // Self-assignment
    q1 = q1;
    IAUX_EXPECT_EQUAL(q1, iaQuaterniond(1.0, 2.0, 3.0, 4.0));

    // getData()
    const iaQuaterniond &cq1 = q1;
    IAUX_EXPECT_EQUAL(cq1.getData()[0], 1.0);
    IAUX_EXPECT_EQUAL(cq1.getData()[1], 2.0);
    IAUX_EXPECT_EQUAL(cq1.getData()[2], 3.0);
    IAUX_EXPECT_EQUAL(cq1.getData()[3], 4.0);
    q1.getData()[0] = 5.0;
    IAUX_EXPECT_EQUAL(q1._w, 5.0);
}

IAUX_TEST(QuaternionTests, NormConjugateInverseNormalize)
{
    iaQuaterniond q(1.0, 2.0, 3.0, 4.0);
    IAUX_EXPECT_NEAR(q.normSquared(), 30.0, 1e-9);
    IAUX_EXPECT_NEAR(q.magnitude2(), 30.0, 1e-9);
    IAUX_EXPECT_NEAR(q.norm(), std::sqrt(30.0), 1e-9);
    IAUX_EXPECT_NEAR(q.dot(q), 30.0, 1e-9);
    IAUX_EXPECT_NEAR(dotProduct(q, q), 30.0, 1e-9);

    iaQuaterniond conj = q.conjugate();
    IAUX_EXPECT_EQUAL(conj, iaQuaterniond(1.0, -2.0, -3.0, -4.0));

    iaQuaterniond unit = q.normalize();
    IAUX_EXPECT_NEAR(unit.norm(), 1.0, 1e-9);

    iaQuaterniond inv = unit.inverse();
    iaQuaterniond id = unit * inv;
    IAUX_EXPECT_NEAR(id._w, 1.0, 1e-9);
    IAUX_EXPECT_NEAR(id._x, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(id._y, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(id._z, 0.0, 1e-9);
}

IAUX_TEST(QuaternionTests, AxisAngleSlerpAndMatrix)
{
    iaVector3d axisIn(0.0, 1.0, 0.0);
    const float64 angleIn = 0.75;
    iaQuaterniond q = iaQuaterniond::fromAxisAngle(axisIn, angleIn);

    iaVector3d axisOut;
    float64 angleOut = 0.0;
    q.toAxisAngle(axisOut, angleOut);
    IAUX_EXPECT_NEAR(angleOut, angleIn, 1e-9);
    IAUX_EXPECT_NEAR(axisOut._x, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(axisOut._y, 1.0, 1e-9);
    IAUX_EXPECT_NEAR(axisOut._z, 0.0, 1e-9);

    iaQuaterniond q180 = iaQuaterniond::fromAxisAngle(axisIn, M_PI);
    q180.toAxisAngle(axisOut, angleOut);
    IAUX_EXPECT_NEAR(angleOut, M_PI, 1e-9);
    IAUX_EXPECT_NEAR(axisOut._y, 1.0, 1e-9);

    // Zero-angle axis-angle -> identity
    iaQuaterniond zeroRot = iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), 0.0);
    IAUX_EXPECT_NEAR(zeroRot._w, 1.0, 1e-9);

    // Slerp at t=0, t=0.5, t=1
    iaQuaterniond qa = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), 0.0);
    iaQuaterniond qb = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI * 0.5);
    iaQuaterniond s0 = slerp(qa, qb, 0.0);
    iaQuaterniond sMid = slerp(qa, qb, 0.5);
    iaQuaterniond s1 = slerp(qa, qb, 1.0);

    IAUX_EXPECT_NEAR(s0._w, qa._w, 1e-6);
    IAUX_EXPECT_NEAR(s1._w, qb._w, 1e-6);
    IAUX_EXPECT_NEAR(s1._z, qb._z, 1e-6);

    iaQuaterniond expectedMid = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI * 0.25);
    IAUX_EXPECT_NEAR(sMid._w, expectedMid._w, 1e-6);
    IAUX_EXPECT_NEAR(sMid._z, expectedMid._z, 1e-6);

    // Rotate matches toMatrix() * vec
    iaVector3d v(1.0, 2.0, 3.0);
    iaVector3d rQuat = q.rotate(v);
    iaVector3d rMat = q.toMatrix() * v;
    IAUX_EXPECT_NEAR(rQuat._x, rMat._x, 1e-6);
    IAUX_EXPECT_NEAR(rQuat._y, rMat._y, 1e-6);
    IAUX_EXPECT_NEAR(rQuat._z, rMat._z, 1e-6);
}

IAUX_TEST(QuaternionTests, SlerpNonUnitQuaternions)
{
    const iaQuaterniond a(1.0, 0.0, 0.0, 0.0);
    const iaQuaterniond b = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI * 0.5);
    const iaQuaterniond scaledA = a * 3.0;
    const iaQuaterniond scaledB = b * 0.25;

    for (float64 t : {0.0, 0.25, 0.5, 1.0})
    {
        const iaQuaterniond result = slerp(scaledA, scaledB, t);
        const iaQuaterniond expected = slerp(a, b, t);
        IAUX_EXPECT_NEAR(result.norm(), 1.0, 1e-9);
        IAUX_EXPECT_NEAR(result._w, expected._w, 1e-9);
        IAUX_EXPECT_NEAR(result._x, expected._x, 1e-9);
        IAUX_EXPECT_NEAR(result._y, expected._y, 1e-9);
        IAUX_EXPECT_NEAR(result._z, expected._z, 1e-9);
    }

    // Nearly identical quaternions use the linear interpolation branch
    const iaQuaterniond close = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), 0.01);
    const iaQuaterniond linear = slerp(scaledA, close * 2.0, 0.5);
    const iaQuaterniond expectedLinear = slerp(a, close, 0.5);
    IAUX_EXPECT_NEAR(linear.norm(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(linear._w, expectedLinear._w, 1e-9);
    IAUX_EXPECT_NEAR(linear._z, expectedLinear._z, 1e-9);

    const iaQuaterniond opposite = slerp(scaledA, a * -4.0, 0.5);
    IAUX_EXPECT_NEAR(opposite.norm(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(opposite._w, 1.0, 1e-9);

    // The input quaternions remain unchanged
    IAUX_EXPECT_NEAR(scaledA.norm(), 3.0, 1e-9);
    IAUX_EXPECT_NEAR(scaledB.norm(), 0.25, 1e-9);
}
