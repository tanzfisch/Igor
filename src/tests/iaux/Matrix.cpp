#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaMatrix.h>
#include <iaux/math/iaRandomNumberGenerator.h>
using namespace iaux;

#include <cstring>

static const float64 identityMatrix[] =
{
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0,
	0, 0, 0, 1 
};

static const float32 identityMatrixFloat32[] =
{
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0,
	0, 0, 0, 1
};

IAUX_TEST(MatrixTests, Initial) 
{
	iaMatrixd matrix;

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), identityMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, Convert)
{
	iaMatrixd matrix;
	iaMatrixf matrix2 = matrix.convert<float32>();
	
	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix2.getData(), identityMatrixFloat32, sizeof(matrix2)));
}

IAUX_TEST(MatrixTests, Identity) 
{
	iaMatrixd matrix;
	matrix.translate(5, -3, 7);
	matrix.scale(2, 3, 4);
	matrix.identity();

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), identityMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, Translate)
{
	static const float64 translateMatrix[] =
	{
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		1, 2, 3, 1
	};

	iaMatrixd matrix;
	matrix.translate(1, 2, 3);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), translateMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, TranslateNegative)
{
	static const float64 translateNegativeMatrix[] =
	{
		1, 0, 0, 0,
		0, 1, 0, 0,
		0, 0, 1, 0,
		-1, -2, -3, 1
	};

	iaMatrixd matrix;
	matrix.translate(-1, -2, -3);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), translateNegativeMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, Scale)
{
	static const float64 scaleMatrix[] =
	{
		10, 0, 0, 0,
		0, 20, 0, 0,
		0, 0, 30, 0,
		0, 0, 0, 1
	};


	iaMatrixd matrix;
	matrix.scale(10, 20, 30);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), scaleMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, ScaleNegative)
{
	static const float64 scaleNegativeMatrix[] =
	{
		-10, 0, 0, 0,
		0, -20, 0, 0,
		0, 0, -30, 0,
		0, 0, 0, 1
	};

	iaMatrixd matrix;
	matrix.scale(-10, -20, -30);

	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), scaleNegativeMatrix, sizeof(matrix)));
}

IAUX_TEST(MatrixTests, Transpose)
{
	iaMatrixd matrix;

	matrix[1] = 10;
	matrix[2] = 20;
	matrix[3] = 30;

	matrix[4] = 40;
	matrix[8] = 80;
	matrix[12] = 120;

	matrix[10] = 5;


	matrix.transpose();

	static const float64 cmpMatrix[] =
	{
		1, 40, 80, 120,
		10, 1, 0, 0,
		20, 0, 5, 0,
		30, 0, 0, 1
	};
	
	IAUX_EXPECT_TRUE(0 == std::memcmp(matrix.getData(), cmpMatrix, sizeof(matrix)));
}

// tocalc determinants https://matrix.reshish.com/detCalculation.php
IAUX_TEST(MatrixTests, DeterminantOfID)
{
	iaMatrixd matrix;

	IAUX_EXPECT_NEAR(matrix.determinant(), 1, 0.00000001);
}

IAUX_TEST(MatrixTests, DeterminantOfTranslation)
{
	iaMatrixd matrix;
	matrix.translate(1,2,-3);

	IAUX_EXPECT_NEAR(matrix.determinant(), 1, 0.00000001);
}

IAUX_TEST(MatrixTests, DeterminantOfScale)
{
	iaMatrixd matrix;
	matrix.scale(2, -3, 5);

	IAUX_EXPECT_NEAR(matrix.determinant(), -30, 0.00000001);
}

IAUX_TEST(MatrixTests, DeterminantOfRotate)
{
	iaMatrixd matrix;
	matrix.rotate(0.1, -0.2, 0.6);

	IAUX_EXPECT_NEAR(matrix.determinant(), 1.0, 0.00000001);
}

IAUX_TEST(MatrixTests, DeterminantOfShear)
{
	iaMatrixd matrix;
	matrix.shear(0.1, -0.2, 0.6);

	IAUX_EXPECT_NEAR(matrix.determinant(), 1.0, 0.00000001);
}

IAUX_TEST(MatrixTests, DeterminantOfPerspective)
{
	iaMatrixd matrix;
	matrix.perspective(45, 0.25, 0.1, 1000);

	IAUX_EXPECT_NEAR(matrix.determinant(), -4.6632078945301687105, 0.00001);
}

IAUX_TEST(MatrixTests, DeterminantOfMixedMatrix)
{
	iaMatrixd matrix;
	matrix.translate(1, 2, -3);
	matrix.scale(2, -3, 5);
	matrix.rotate(0.1, -0.2, 0.6);
	matrix.shear(0.1, -0.2, 0.6);

	IAUX_EXPECT_NEAR(matrix.determinant(), -30, 0.000001);
}

IAUX_TEST(MatrixTests, RotateMatrix1)
{
	iaMatrixd matrix;
	matrix.rotate(0.0 * IGOR_GRAD2RAD, iaAxis::Z);

	IAUX_EXPECT_NEAR(matrix._right._x, 1.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._y, 0.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._z, 0.0, 0.000001);
}

IAUX_TEST(MatrixTests, RotateMatrix2)
{
	iaMatrixd matrix;
	matrix.rotate(90.0 * IGOR_GRAD2RAD, iaAxis::Z);

	IAUX_EXPECT_NEAR(matrix._right._x, 0.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._y, 1.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._z, 0.0, 0.000001);
}

IAUX_TEST(MatrixTests, RotateMatrix3)
{
	iaMatrixd matrix;
	matrix.rotate(180.0 * IGOR_GRAD2RAD, iaAxis::Z);

	IAUX_EXPECT_NEAR(matrix._right._x, -1.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._y, 0.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._z, 0.0, 0.000001);
}

IAUX_TEST(MatrixTests, RotateMatrix4)
{
	iaMatrixd matrix;
	matrix.rotate(-90.0 * IGOR_GRAD2RAD, iaAxis::Z);

	IAUX_EXPECT_NEAR(matrix._right._x, 0.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._y, -1.0, 0.000001);
	IAUX_EXPECT_NEAR(matrix._right._z, 0.0, 0.000001);
}
IAUX_TEST(MatrixTests, EqualitySetDataAndConstIndex)
{
    iaMatrixd a;
    iaMatrixd b;
    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);

    float64 raw[16];
    for (int i = 0; i < 16; ++i)
    {
        raw[i] = static_cast<float64>(i + 1);
    }
    a.setData(raw);
    IAUX_EXPECT_TRUE(a != b);

    const iaMatrixd &ca = a;
    for (int i = 0; i < 16; ++i)
    {
        IAUX_EXPECT_EQUAL(ca[i], static_cast<float64>(i + 1));
    }
}

IAUX_TEST(MatrixTests, InvertAndSingular)
{
    iaMatrixd m;
    m.translate(3.0, -4.0, 5.0);
    m.rotate(0.3, -0.5, 0.7);
    m.scale(2.0, 0.5, 3.0);

    iaMatrixd inv = m;
    IAUX_EXPECT_TRUE(inv.invert());

    iaMatrixd prod = m * inv;
    iaMatrixd id;
    IAUX_EXPECT_NEAR_MATRIX(prod, id, 1e-6);

    // Determinant3x3 ignores translation
    iaMatrixd tOnly;
    tOnly.translate(10.0, 20.0, 30.0);
    tOnly.scale(2.0, 3.0, 4.0);
    IAUX_EXPECT_NEAR(tOnly.determinant3x3(), 24.0, 1e-9);

    // Singular matrix cannot be inverted
    iaMatrixd singular;
    singular.scale(0.0, 1.0, 1.0);
    IAUX_EXPECT_FALSE(singular.invert());
}

IAUX_TEST(MatrixTests, MultiplyAndVectorsAndMove)
{
    iaMatrixd t;
    t.translate(iaVector3d(1.0, 2.0, 3.0));
    iaMatrixd s;
    s.scale(iaVector3d(2.0, 3.0, 4.0));

    iaMatrixd ts = t * s;
    iaMatrixd tCopy = t;
    tCopy *= s;
    IAUX_EXPECT_TRUE(ts == tCopy);

    iaVector3d v3(1.0, 1.0, 1.0);
    iaVector3d r3 = ts * v3;
    IAUX_EXPECT_NEAR(r3._x, 3.0, 1e-9);
    IAUX_EXPECT_NEAR(r3._y, 5.0, 1e-9);
    IAUX_EXPECT_NEAR(r3._z, 7.0, 1e-9);

    iaVector4d v4(1.0, 1.0, 1.0, 1.0);
    iaVector4d r4 = ts * v4;
    IAUX_EXPECT_NEAR(r4._x, 3.0, 1e-9);
    IAUX_EXPECT_NEAR(r4._y, 5.0, 1e-9);
    IAUX_EXPECT_NEAR(r4._z, 7.0, 1e-9);
    IAUX_EXPECT_NEAR(r4._w, 1.0, 1e-9);

    // Move along axis and vector
    iaMatrixd mv;
    mv.move(5.0, iaAxis::X);
    IAUX_EXPECT_NEAR(mv._pos._x, 5.0, 1e-9);
    mv.move(iaVector3d(0.0, 2.0, -3.0));
    IAUX_EXPECT_NEAR(mv._pos._y, 2.0, 1e-9);
    IAUX_EXPECT_NEAR(mv._pos._z, -3.0, 1e-9);
}

IAUX_TEST(MatrixTests, ProjectionsLookAtAndGrammSchmidt)
{
    iaMatrixd orthoMat;
    orthoMat.ortho(-10.0, 10.0, -5.0, 5.0, 0.1, 100.0);
    IAUX_EXPECT_NOT_EQUAL(orthoMat.determinant(), 0.0);

    iaMatrixd frustumMat;
    frustumMat.frustum(-1.0, 1.0, -1.0, 1.0, 1.0, 100.0);
    IAUX_EXPECT_NOT_EQUAL(frustumMat.determinant(), 0.0);

    iaMatrixd look;
    look.lookAt(iaVector3d(0.0, 0.0, 10.0), iaVector3d(0.0, 0.0, 0.0), iaVector3d(0.0, 1.0, 0.0));
    IAUX_EXPECT_NEAR(look.determinant(), 1.0, 1e-6);

    iaMatrixd gs1;
    iaVector3d depth(1.0, 1.0, 1.0);
    gs1.grammSchmidt(depth);
    IAUX_EXPECT_NEAR(gs1._right.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs1._top.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs1._depth.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs1._right.dot(gs1._top), 0.0, 1e-6);
    IAUX_EXPECT_NEAR(gs1._right.dot(gs1._depth), 0.0, 1e-6);

    iaMatrixd gs2;
    iaVector3d d2(0.0, 0.0, 5.0);
    iaVector3d t2(0.0, 3.0, 1.0);
    gs2.grammSchmidt(d2, t2);
    IAUX_EXPECT_NEAR(gs2._right.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs2._top.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs2._depth.length(), 1.0, 1e-6);
    IAUX_EXPECT_NEAR(gs2._right.dot(gs2._depth), 0.0, 1e-6);
}
