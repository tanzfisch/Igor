#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaMatrix.h>
#include <iaux/math/iaQuaternion.h>
#include <iaux/math/iaTransform.h>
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

IAUX_TEST(MatrixTests, GrammSchmidtSingleArg)
{
    const iaVector3d dirs[] = {
        iaVector3d(0.0, 0.0, 1.0),
        iaVector3d(0.0, 0.0, -1.0),
        iaVector3d(0.2, 0.3, 0.9),
        iaVector3d(1.0, 0.0, 0.0),
        iaVector3d(0.0, 1.0, 0.0),
        iaVector3d(1.0, 2.0, 0.1),
    };

    for (iaVector3d dir : dirs)
    {
        iaVector3d expectedDepth = dir;
        expectedDepth.normalize();

        iaMatrixd m;
        m.grammSchmidt(dir);

        IAUX_EXPECT_NEAR(m.determinant3x3(), 1.0, 1e-12);
        IAUX_EXPECT_NEAR(m._right.length(), 1.0, 1e-12);
        IAUX_EXPECT_NEAR(m._top.length(), 1.0, 1e-12);
        IAUX_EXPECT_NEAR(m._depth.length(), 1.0, 1e-12);
        IAUX_EXPECT_NEAR(m._right.dot(m._top), 0.0, 1e-12);
        IAUX_EXPECT_NEAR(m._right.dot(m._depth), 0.0, 1e-12);
        IAUX_EXPECT_NEAR(m._top.dot(m._depth), 0.0, 1e-12);
        IAUX_EXPECT_NEAR(m._depth._x, expectedDepth._x, 1e-12);
        IAUX_EXPECT_NEAR(m._depth._y, expectedDepth._y, 1e-12);
        IAUX_EXPECT_NEAR(m._depth._z, expectedDepth._z, 1e-12);
    }
}

IAUX_TEST(MatrixTests, ShearOverloads)
{
    iaMatrixd m1;
    m1.shear(0.5, 1.5, 2.5);

    iaMatrixd m2;
    m2.shear(iaVector3d(2.5, 1.5, 0.5));

    IAUX_EXPECT_NEAR(m1._right._y, 0.5, 1e-12);
    IAUX_EXPECT_NEAR(m1._right._z, 1.5, 1e-12);
    IAUX_EXPECT_NEAR(m1._top._z, 2.5, 1e-12);

    for (int i = 0; i < 16; ++i)
    {
        IAUX_EXPECT_NEAR(m1[i], m2[i], 1e-12);
    }
}

IAUX_TEST(MatrixTests, ComposeAndDecompose)
{
    auto expectMatrixNear = [this](const iaMatrixd &a, const iaMatrixd &b, float64 eps)
    {
        for (int i = 0; i < 16; ++i)
        {
            IAUX_EXPECT_NEAR(a[i], b[i], eps);
        }
    };

    // Identity
    {
        iaMatrixd m;
        iaVector3d pos, scale;
        iaQuaterniond rot;
        IAUX_EXPECT_TRUE(m.decompose(pos, rot, scale));
        IAUX_EXPECT_NEAR(pos._x, 0.0, 1e-12);
        IAUX_EXPECT_NEAR(pos._y, 0.0, 1e-12);
        IAUX_EXPECT_NEAR(pos._z, 0.0, 1e-12);
        IAUX_EXPECT_NEAR(scale._x, 1.0, 1e-12);
        IAUX_EXPECT_NEAR(scale._y, 1.0, 1e-12);
        IAUX_EXPECT_NEAR(scale._z, 1.0, 1e-12);
        IAUX_EXPECT_NEAR(std::abs(dotProduct(rot, iaQuaterniond())), 1.0, 1e-12);
    }

    // Positive scales + diverse rotations (covering all 4 fromMatrix branches)
    const iaQuaterniond rotations[] = {
        iaQuaterniond(),
        iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), M_PI * 0.5),
        iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 0.0, 0.0), M_PI),
        iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 1.0, 0.0), M_PI),
        iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI),
        iaQuaterniond::fromAxisAngle(iaVector3d(1.0, 2.0, 3.0), 1.23),
        iaQuaterniond::fromEuler(0.4, -0.9, 1.7),
    };

    const iaVector3d scales[] = {
        iaVector3d(1.0, 1.0, 1.0),
        iaVector3d(2.5, 2.5, 2.5),
        iaVector3d(0.5, 3.0, 7.25),
    };

    const iaVector3d testPos(10.5, -22.25, 3.75);

    for (const auto &q : rotations)
    {
        for (const auto &s : scales)
        {
            iaMatrixd m;
            m.compose(testPos, q, s);

            // compose must match iaTransform::getMatrix()
            const iaMatrixd fromTransform = iaTransformd(testPos, q, s).getMatrix();
            expectMatrixNear(m, fromTransform, 1e-12);

            iaVector3d outPos, outScale;
            iaQuaterniond outRot;
            IAUX_EXPECT_TRUE(m.decompose(outPos, outRot, outScale));

            IAUX_EXPECT_NEAR(outPos._x, testPos._x, 1e-12);
            IAUX_EXPECT_NEAR(outPos._y, testPos._y, 1e-12);
            IAUX_EXPECT_NEAR(outPos._z, testPos._z, 1e-12);
            IAUX_EXPECT_NEAR(outScale._x, s._x, 1e-12);
            IAUX_EXPECT_NEAR(outScale._y, s._y, 1e-12);
            IAUX_EXPECT_NEAR(outScale._z, s._z, 1e-12);
            IAUX_EXPECT_NEAR(std::abs(dotProduct(outRot, q)), 1.0, 1e-12);

            iaMatrixd recomposed;
            recomposed.compose(outPos, outRot, outScale);
            expectMatrixNear(recomposed, m, 1e-12);
        }
    }

    // Negative scales / reflections must round-trip to the exact original matrix
    const iaVector3d negScales[] = {
        iaVector3d(-2.0, 3.0, 4.0),
        iaVector3d(2.0, -3.0, 4.0),
        iaVector3d(-2.0, -3.0, 4.0),
        iaVector3d(-2.0, -3.0, -4.0),
    };
    const iaQuaterniond refRot = iaQuaterniond::fromEuler(0.6, -0.4, 1.1);
    for (const auto &ns : negScales)
    {
        iaMatrixd m;
        m.compose(testPos, refRot, ns);

        iaVector3d outPos, outScale;
        iaQuaterniond outRot;
        IAUX_EXPECT_TRUE(m.decompose(outPos, outRot, outScale));
        IAUX_EXPECT_NEAR(outRot.norm(), 1.0, 1e-12);

        iaMatrixd recomposed;
        recomposed.compose(outPos, outRot, outScale);
        expectMatrixNear(recomposed, m, 1e-12);
    }

    // Singular / degenerate matrices return false
    {
        iaMatrixd zeroScale;
        zeroScale.scale(0.0, 1.0, 1.0);
        iaVector3d p, s;
        iaQuaterniond r;
        IAUX_EXPECT_FALSE(zeroScale.decompose(p, r, s));
    }
    {
        iaMatrixd collinear;
        collinear._right.set(1.0, 0.0, 0.0);
        collinear._top.set(2.0, 0.0, 0.0);
        collinear._depth.set(0.0, 0.0, 1.0);
        iaVector3d p, s;
        iaQuaterniond r;
        IAUX_EXPECT_FALSE(collinear.decompose(p, r, s));
    }
    {
        iaMatrixd zeroW3;
        zeroW3._w3 = 0.0;
        iaVector3d p, s;
        iaQuaterniond r;
        IAUX_EXPECT_FALSE(zeroW3.decompose(p, r, s));
    }

    // float32 instantiation
    {
        const iaVector3f posF(1.0f, -2.0f, 3.0f);
        const iaQuaternionf rotF = iaQuaternionf::fromAxisAngle(iaVector3f(0.0f, 1.0f, 0.0f), 0.8f);
        const iaVector3f scaleF(2.0f, 0.5f, 3.0f);
        iaMatrixf mF;
        mF.compose(posF, rotF, scaleF);
        iaVector3f outPosF, outScaleF;
        iaQuaternionf outRotF;
        IAUX_EXPECT_TRUE(mF.decompose(outPosF, outRotF, outScaleF));
        iaMatrixf recomposedF;
        recomposedF.compose(outPosF, outRotF, outScaleF);
        for (int i = 0; i < 16; ++i)
        {
            IAUX_EXPECT_NEAR(recomposedF[i], mF[i], 1e-5f);
        }
    }
}
