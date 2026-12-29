#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaMatrix2D.h>
#include <sstream>
using namespace iaux;

#include <cstring>

#define COMP_MATRIX(m1, m2)                          \
	IAUX_EXPECT_NEAR(m1._m[0], m2._m[0], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[1], m2._m[1], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[2], m2._m[2], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[3], m2._m[3], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[4], m2._m[4], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[5], m2._m[5], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[6], m2._m[6], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[7], m2._m[7], 0.0000001); \
	IAUX_EXPECT_NEAR(m1._m[8], m2._m[8], 0.0000001)

static const float64 identityMatrix[] =
	{
		1.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		0.0, 0.0, 1.0};

IAUX_TEST(Matrix3x3Tests, Initial)
{
	iaMatrix3x3d matrix;

	IAUX_EXPECT_EQUAL(matrix[0], identityMatrix[0]);
	IAUX_EXPECT_EQUAL(matrix[1], identityMatrix[1]);
	IAUX_EXPECT_EQUAL(matrix[2], identityMatrix[2]);

	IAUX_EXPECT_EQUAL(matrix[3], identityMatrix[3]);
	IAUX_EXPECT_EQUAL(matrix[4], identityMatrix[4]);
	IAUX_EXPECT_EQUAL(matrix[5], identityMatrix[5]);

	IAUX_EXPECT_EQUAL(matrix[6], identityMatrix[6]);
	IAUX_EXPECT_EQUAL(matrix[7], identityMatrix[7]);
	IAUX_EXPECT_EQUAL(matrix[8], identityMatrix[8]);
}

IAUX_TEST(Matrix3x3Tests, Convert)
{
	iaMatrix3x3d matrix;
	iaMatrix3x3f matrix2 = matrix.convert<float32>();

	COMP_MATRIX(matrix, matrix2);
}

IAUX_TEST(Matrix3x3Tests, Identity)
{
	iaMatrix3x3d matrix;
	matrix.translate(5.0, -3.0);
	matrix.scale(2.0, 4.0);
	matrix.identity();

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), identityMatrix, sizeof(matrix)));
}

IAUX_TEST(Matrix3x3Tests, Translate)
{
	static const float64 translateMatrix[] =
		{
			1, 0, 0,
			0, 1, 0,
			1, 2, 1};

	iaMatrix3x3d matrix;
	matrix.translate(1, 2);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), translateMatrix, sizeof(matrix)));
}

IAUX_TEST(Matrix3x3Tests, TranslateNegative)
{
	static const float64 translateNegativeMatrix[] =
		{
			1, 0, 0,
			0, 1, 0,
			-1, -2, 1};

	iaMatrix3x3d matrix;
	matrix.translate(-1, -2);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), translateNegativeMatrix, sizeof(matrix)));
}

IAUX_TEST(Matrix3x3Tests, Scale)
{
	static const float64 scaleMatrix[] =
		{
			10, 0, 0,
			0, 20, 0,
			0, 0, 1};

	iaMatrix3x3d matrix;
	matrix.scale(10, 20);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), scaleMatrix, sizeof(matrix)));
}

IAUX_TEST(Matrix3x3Tests, ScaleNegative)
{
	static const float64 scaleNegativeMatrix[] =
		{
			-10, 0, 0,
			0, -20, 0,
			0, 0, 1};

	iaMatrix3x3d matrix;
	matrix.scale(-10, -20);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), scaleNegativeMatrix, sizeof(matrix)));
}
IAUX_TEST(Matrix3x3Tests, Transpose)
{
	iaMatrix3x3d matrix;

	matrix[1] = 10;
	matrix[2] = 30;

	matrix[3] = 40;
	matrix[6] = 80;

	matrix.transpose();

	static const float64 cmpMatrix[] =
		{
			1, 40, 80,
			10, 1, 0,
			30, 0, 1};

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), cmpMatrix, sizeof(matrix)));
}

// tocalc determinants https://matrix.reshish.com/detCalculation.php
IAUX_TEST(Matrix3x3Tests, DeterminantOfID)
{
	iaMatrix3x3d matrix;

	IAUX_EXPECT_NEAR(matrix.determinant(), 1, 0.00000001);
}

IAUX_TEST(Matrix3x3Tests, DeterminantOfTranslation)
{
	iaMatrix3x3d matrix;
	matrix.translate(1, 2);

	IAUX_EXPECT_NEAR(matrix.determinant(), 1, 0.00000001);
}

IAUX_TEST(Matrix3x3Tests, DeterminantOfMatrix)
{
	iaMatrix3x3d matrix;

	matrix._m[0] = 1;
	matrix._m[1] = 3;
	matrix._m[2] = 2;

	matrix._m[3] = -3;
	matrix._m[4] = -1;
	matrix._m[5] = -3;

	matrix._m[6] = 2;
	matrix._m[7] = 3;
	matrix._m[8] = 1;

	IAUX_EXPECT_NEAR(matrix.determinant(), -15, 0.00000001);
}

IAUX_TEST(Matrix3x3Tests, DeterminantOfScale)
{
	iaMatrix3x3d matrix;
	matrix.scale(2, -3);

	IAUX_EXPECT_NEAR(matrix.determinant(), -6, 0.00000001);
}

IAUX_TEST(Matrix3x3Tests, DeterminantOfRotate)
{
	iaMatrix3x3d matrix;
	matrix.rotate(0.1);

	IAUX_EXPECT_NEAR(matrix.determinant(), 1.0, 0.00000001);
}

IAUX_TEST(Matrix3x3Tests, DeterminantOfMixedMatrix)
{
	iaMatrix3x3d matrix;
	matrix.translate(1, 2);
	matrix.scale(2, -1);
	matrix.rotate(0.1);

	IAUX_EXPECT_NEAR(matrix.determinant(), -2, 0.00000001);
}
IAUX_TEST(Matrix3x3Tests, EqualityAddSubSetData)
{
    iaMatrix3x3d a;
    iaMatrix3x3d b;
    COMP_MATRIX(a, b);

    float64 raw[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    a.setData(raw);
    IAUX_EXPECT_NOT_EQUAL(a[1], b[1]);
    for (int i = 0; i < 9; ++i)
    {
        IAUX_EXPECT_EQUAL(a[i], raw[i]);
    }

    iaMatrix3x3d c;
    c.setData(raw);
    a += c;
    for (int i = 0; i < 9; ++i)
    {
        IAUX_EXPECT_EQUAL(a[i], raw[i] * 2.0);
    }

    a -= c;
    COMP_MATRIX(a, c);
}

IAUX_TEST(Matrix3x3Tests, MultiplyAndTransformVectors)
{
    iaMatrix3x3d m1;
    m1.translate(iaVector2d(3.0, 4.0));
    iaMatrix3x3d m2;
    iaVector2d sc(2.0, 3.0);
    m2.scale(sc);

    iaMatrix3x3d prod = m1 * m2;
    iaMatrix3x3d m1Copy = m1;
    m1Copy *= m2;
    COMP_MATRIX(prod, m1Copy);

    // Multiply by identity leaves matrix unchanged
    iaMatrix3x3d id;
    iaMatrix3x3d prodId = prod * id;
    COMP_MATRIX(prodId, prod);

    // Transform 2D & 3D vectors
    iaVector2d v2(1.0, 2.0);
    iaVector2d tv2 = m1 * v2;
    IAUX_EXPECT_NEAR(tv2._x, 4.0, 1e-9);
    IAUX_EXPECT_NEAR(tv2._y, 6.0, 1e-9);

    iaVector3d v3(1.0, 2.0, 1.0);
    iaVector3d tv3 = m1 * v3;
    IAUX_EXPECT_NEAR(tv3._x, 4.0, 1e-9);
    IAUX_EXPECT_NEAR(tv3._y, 6.0, 1e-9);
    IAUX_EXPECT_NEAR(tv3._z, 1.0, 1e-9);

    // Rotate 90 degrees
    iaMatrix3x3d rot;
    rot.rotate(M_PI * 0.5);
    iaVector2d unitX(1.0, 0.0);
    iaVector2d r = rot * unitX;
    IAUX_EXPECT_NEAR(r._x, 0.0, 1e-6);
    IAUX_EXPECT_NEAR(r._y, 1.0, 1e-6);

    // Singular matrix determinant is 0
    iaMatrix3x3d singular;
    singular.scale(0.0, 1.0);
    IAUX_EXPECT_NEAR(singular.determinant(), 0.0, 1e-9);
}

IAUX_TEST(Matrix2DTests, EqualityAndInequality)
{
    const iaMatrix3x3d a;
    const iaMatrix3x3d same;
    IAUX_EXPECT_TRUE(a == same);
    IAUX_EXPECT_FALSE(a != same);
    IAUX_EXPECT_TRUE(a == a);

    for (int i = 0; i < 9; ++i)
    {
        iaMatrix3x3d changed;
        changed[i] += 1.0;
        const iaMatrix3x3d &b = changed;

        IAUX_EXPECT_EQUAL(b[i], a[i] + 1.0);
        IAUX_EXPECT_FALSE(a == b);
        IAUX_EXPECT_FALSE(b == a);
        IAUX_EXPECT_TRUE(a != b);
        IAUX_EXPECT_TRUE(b != a);
    }

    const iaMatrix3x3f f1;
    iaMatrix3x3f f2;
    IAUX_EXPECT_TRUE(f1 == f2);
    f2.translate(1.0f, 2.0f);
    IAUX_EXPECT_TRUE(f1 != f2);
}

IAUX_TEST(Matrix2DTests, StreamOperator)
{
    iaMatrix2D<float64> m;
    for (int i = 0; i < 9; ++i)
    {
        m[i] = static_cast<float64>(i + 10);
    }

    std::wostringstream oss;
    oss << m;
    const std::wstring out = oss.str();

    // _m[6] = 16.00 (appears once), _m[7] = 17.00 (must appear, not duplicated _m[6])
    const auto pos16 = out.find(L"16.00");
    IAUX_EXPECT_TRUE(pos16 != std::wstring::npos);
    IAUX_EXPECT_TRUE(out.find(L"16.00", pos16 + 1) == std::wstring::npos);
    IAUX_EXPECT_TRUE(out.find(L"17.00") != std::wstring::npos);
}
