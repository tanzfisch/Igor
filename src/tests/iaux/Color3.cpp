#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaColor3.h>
using namespace iaux;

IAUX_TEST(Color3Tests, Initial1)
{
	iaColor3f color;

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 0);
	IAUX_EXPECT_EQUAL(color._b, 0);
}

IAUX_TEST(Color3Tests, Initial2)
{
	iaColor3c color;

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 0);
	IAUX_EXPECT_EQUAL(color._b, 0);
}

IAUX_TEST(Color3Tests, Initial1b)
{
	iaColor3f color(0.2, 0.7, 1.0);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.000001);
}

IAUX_TEST(Color3Tests, Initial2b)
{
	iaColor3c color(0, 128, 255);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
}

IAUX_TEST(Color3Tests, Set1)
{
	iaColor3f color;
	color.set(0.2, 0.7, 1.0);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.000001);
}

IAUX_TEST(Color3Tests, Set2)
{
	iaColor3c color;
	color.set(0, 128, 255);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
}

IAUX_TEST(Color3Tests, Assignment1)
{
	iaColor3f color;
	color = iaColor3f(0.2, 0.7, 1.0);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.000001);
}

IAUX_TEST(Color3Tests, Assignment2)
{
	iaColor3c color;
	color = iaColor3c(0, 128, 255);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
}

IAUX_TEST(Color3Tests, Add1)
{
	iaColor3f color(0.1, 0.3, 0);
	color += iaColor3f(0.2, 0.7, 1.0);

	IAUX_EXPECT_NEAR(color._r, 0.3, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 1.0, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.000001);
}

IAUX_TEST(Color3Tests, Add2)
{
	iaColor3c color(88, 128, 0);
	color += iaColor3c(0, 127, 255);

	IAUX_EXPECT_EQUAL(color._r, 88);
	IAUX_EXPECT_EQUAL(color._g, 255);
	IAUX_EXPECT_EQUAL(color._b, 255);
}

IAUX_TEST(Color3Tests, Sub1)
{
	iaColor3f color(0.1, 0.7, 0);
	color -= iaColor3f(0.1, 0.3, 0);

	IAUX_EXPECT_NEAR(color._r, 0.0, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 0.4, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 0, 0.000001);
}

IAUX_TEST(Color3Tests, Sub2)
{
	iaColor3c color(88, 128, 255);
	color -= iaColor3c(0, 127, 0);

	IAUX_EXPECT_EQUAL(color._r, 88);
	IAUX_EXPECT_EQUAL(color._g, 1);
	IAUX_EXPECT_EQUAL(color._b, 255);
}

IAUX_TEST(Color3Tests, Scale1)
{
	iaColor3f color(0.1, 0.7, 0);
	color *= 0.5;

	IAUX_EXPECT_NEAR(color._r, 0.05, 0.000001);
	IAUX_EXPECT_NEAR(color._g, 0.35, 0.000001);
	IAUX_EXPECT_NEAR(color._b, 0, 0.000001);
}

IAUX_TEST(Color3Tests, Scale2)
{
	iaColor3c color(88, 128, 255);
	color *= 0.5;

	IAUX_EXPECT_EQUAL(color._r, 44);
	IAUX_EXPECT_EQUAL(color._g, 64);
	IAUX_EXPECT_EQUAL(color._b, 127);
}
IAUX_TEST(Color3Tests, EqualityAndInequality)
{
    iaColor3f c1(0.2f, 0.5f, 0.8f);
    iaColor3f c2(0.2f, 0.5f, 0.8f);
    iaColor3f diffR(0.3f, 0.5f, 0.8f);
    iaColor3f diffG(0.2f, 0.6f, 0.8f);
    iaColor3f diffB(0.2f, 0.5f, 0.9f);

    IAUX_EXPECT_TRUE(c1 == c2);
    IAUX_EXPECT_FALSE(c1 != c2);
    IAUX_EXPECT_TRUE(c1 != diffR);
    IAUX_EXPECT_TRUE(c1 != diffG);
    IAUX_EXPECT_TRUE(c1 != diffB);

    iaColor3c b1(10, 20, 30);
    iaColor3c b2(10, 20, 30);
    iaColor3c b3(10, 20, 31);
    IAUX_EXPECT_TRUE(b1 == b2);
    IAUX_EXPECT_FALSE(b1 != b2);
    IAUX_EXPECT_TRUE(b1 != b3);
}

IAUX_TEST(Color3Tests, IndexAndGetData)
{
    iaColor3f color(0.1f, 0.2f, 0.3f);
    IAUX_EXPECT_NEAR(color[0], 0.1f, 0.000001f);
    IAUX_EXPECT_NEAR(color[1], 0.2f, 0.000001f);
    IAUX_EXPECT_NEAR(color[2], 0.3f, 0.000001f);

    color[0] = 0.4f;
    color[1] = 0.5f;
    color[2] = 0.6f;
    IAUX_EXPECT_NEAR(color._r, 0.4f, 0.000001f);
    IAUX_EXPECT_NEAR(color._g, 0.5f, 0.000001f);
    IAUX_EXPECT_NEAR(color._b, 0.6f, 0.000001f);

    const iaColor3f constColor(0.7f, 0.8f, 0.9f);
    IAUX_EXPECT_NEAR(constColor[0], 0.7f, 0.000001f);
    IAUX_EXPECT_NEAR(constColor[1], 0.8f, 0.000001f);
    IAUX_EXPECT_NEAR(constColor[2], 0.9f, 0.000001f);

    float32 *data = color.getData();
    IAUX_EXPECT_NEAR(data[0], 0.4f, 0.000001f);
    IAUX_EXPECT_NEAR(data[1], 0.5f, 0.000001f);
    IAUX_EXPECT_NEAR(data[2], 0.6f, 0.000001f);
}

IAUX_TEST(Color3Tests, StaticConstants)
{
    IAUX_EXPECT_EQUAL(iaColor3f::white, iaColor3f(1.0f, 1.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::black, iaColor3f(0.0f, 0.0f, 0.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::red, iaColor3f(1.0f, 0.0f, 0.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::green, iaColor3f(0.0f, 1.0f, 0.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::blue, iaColor3f(0.0f, 0.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::yellow, iaColor3f(1.0f, 1.0f, 0.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::cyan, iaColor3f(0.0f, 1.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor3f::magenta, iaColor3f(1.0f, 0.0f, 1.0f));
    IAUX_EXPECT_TRUE(iaColor3f::darkGray._r < iaColor3f::gray._r);
    IAUX_EXPECT_TRUE(iaColor3f::gray._r < iaColor3f::lightGray._r);

    IAUX_EXPECT_EQUAL(iaColor3c::white, iaColor3c(255, 255, 255));
    IAUX_EXPECT_EQUAL(iaColor3c::black, iaColor3c(0, 0, 0));
    IAUX_EXPECT_EQUAL(iaColor3c::red, iaColor3c(255, 0, 0));
    IAUX_EXPECT_EQUAL(iaColor3c::green, iaColor3c(0, 255, 0));
    IAUX_EXPECT_EQUAL(iaColor3c::blue, iaColor3c(0, 0, 255));
}

IAUX_TEST(Color3Tests, RandomAndEdgeCases)
{
    for (int i = 0; i < 100; ++i)
    {
        iaColor3f rf = iaColor3f::random();
        IAUX_EXPECT_TRUE(rf._r >= 0.0f && rf._r <= 1.0f);
        IAUX_EXPECT_TRUE(rf._g >= 0.0f && rf._g <= 1.0f);
        IAUX_EXPECT_TRUE(rf._b >= 0.0f && rf._b <= 1.0f);
    }

    iaColor3f c(0.5f, 0.6f, 0.7f);
    c = c; // self-assignment
    IAUX_EXPECT_NEAR(c._r, 0.5f, 0.000001f);
    c *= 0.0f;
    IAUX_EXPECT_EQUAL(c, iaColor3f::black);
}

IAUX_TEST(Color3Tests, MultiplyByScalar)
{
    const iaColor3f color(0.2f, 0.4f, 0.8f);
    const iaColor3f half = color * 0.5f;
    IAUX_EXPECT_NEAR(half._r, 0.1f, 0.000001f);
    IAUX_EXPECT_NEAR(half._g, 0.2f, 0.000001f);
    IAUX_EXPECT_NEAR(half._b, 0.4f, 0.000001f);

    // The original color is unchanged
    IAUX_EXPECT_EQUAL(color, iaColor3f(0.2f, 0.4f, 0.8f));

    iaColor3f compound = color;
    compound *= 0.5f;
    IAUX_EXPECT_EQUAL(half, compound);
    IAUX_EXPECT_EQUAL(color * 0.0f, iaColor3f(0.0f, 0.0f, 0.0f));

    const iaColor3c bytes(20, 40, 80);
    IAUX_EXPECT_EQUAL(bytes * 2.0f, iaColor3c(40, 80, 160));
}
