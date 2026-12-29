#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaColor4.h>
using namespace iaux;

IAUX_TEST(Color4Tests, Initial1)
{
	iaColor4f color;

	IAUX_EXPECT_EQUAL(color._r, 1.0);
	IAUX_EXPECT_EQUAL(color._g, 1.0);
	IAUX_EXPECT_EQUAL(color._b, 1.0);
	IAUX_EXPECT_EQUAL(color._a, 1.0);
}

IAUX_TEST(Color4Tests, Initial2)
{
	iaColor4c color;

	IAUX_EXPECT_EQUAL(color._r, 0xff);
	IAUX_EXPECT_EQUAL(color._g, 0xff);
	IAUX_EXPECT_EQUAL(color._b, 0xff);
	IAUX_EXPECT_EQUAL(color._a, 0xff);
}

IAUX_TEST(Color4Tests, Initial1b)
{
	iaColor4f color(0.2, 0.7, 1.0, 0.4);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Initial2b)
{
	iaColor4c color(0, 128, 255, 60);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, Set1)
{
	iaColor4f color;
	color.set(0.2, 0.7, 1.0, 0.4);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Set2)
{
	iaColor4c color;
	color.set(0, 128, 255, 60);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, Assignment1)
{
	iaColor4f color;
	color = iaColor4f(0.2, 0.7, 1.0, 0.4);

	IAUX_EXPECT_NEAR(color._r, 0.2, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 0.7, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Assignment2)
{
	iaColor4c color;
	color = iaColor4c(0, 128, 255, 60);

	IAUX_EXPECT_EQUAL(color._r, 0);
	IAUX_EXPECT_EQUAL(color._g, 128);
	IAUX_EXPECT_EQUAL(color._b, 255);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, Add1)
{
	iaColor4f color(0.1, 0.3, 0, 0.1);
	color += iaColor4f(0.2, 0.7, 1.0, 0.3);

	IAUX_EXPECT_NEAR(color._r, 0.3, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 1.0, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 1.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Add2)
{
	iaColor4c color(88, 128, 0, 30);
	color += iaColor4c(0, 127, 255, 30);

	IAUX_EXPECT_EQUAL(color._r, 88);
	IAUX_EXPECT_EQUAL(color._g, 255);
	IAUX_EXPECT_EQUAL(color._b, 255);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, Sub1)
{
	iaColor4f color(0.1, 0.7, 0, 0.6);
	color -= iaColor4f(0.1, 0.3, 0, 0.2);

	IAUX_EXPECT_NEAR(color._r, 0.0, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 0.4, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 0.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Sub2)
{
	iaColor4c color(88, 128, 255, 80);
	color -= iaColor4c(0, 127, 0, 20);

	IAUX_EXPECT_EQUAL(color._r, 88);
	IAUX_EXPECT_EQUAL(color._g, 1);
	IAUX_EXPECT_EQUAL(color._b, 255);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, Scale1)
{
	iaColor4f color(0.1, 0.7, 0, 0.8);
	color *= 0.5;

	IAUX_EXPECT_NEAR(color._r, 0.05, 0.0001);
	IAUX_EXPECT_NEAR(color._g, 0.35, 0.0001);
	IAUX_EXPECT_NEAR(color._b, 0.0, 0.0001);
	IAUX_EXPECT_NEAR(color._a, 0.4, 0.0001);
}

IAUX_TEST(Color4Tests, Scale2)
{
	iaColor4c color(88, 128, 255, 120);
	color *= 0.5;

	IAUX_EXPECT_EQUAL(color._r, 44);
	IAUX_EXPECT_EQUAL(color._g, 64);
	IAUX_EXPECT_EQUAL(color._b, 127);
	IAUX_EXPECT_EQUAL(color._a, 60);
}

IAUX_TEST(Color4Tests, BinaryOperators)
{
    iaColor4f a(0.1f, 0.2f, 0.3f, 0.4f);
    iaColor4f b(0.5f, 0.4f, 0.2f, 0.1f);

    iaColor4f sum = a + b;
    IAUX_EXPECT_NEAR(sum._r, 0.6f, 0.0001f);
    IAUX_EXPECT_NEAR(sum._g, 0.6f, 0.0001f);
    IAUX_EXPECT_NEAR(sum._b, 0.5f, 0.0001f);
    IAUX_EXPECT_NEAR(sum._a, 0.5f, 0.0001f);

    iaColor4f diff = b - a;
    IAUX_EXPECT_NEAR(diff._r, 0.4f, 0.0001f);
    IAUX_EXPECT_NEAR(diff._g, 0.2f, 0.0001f);
    IAUX_EXPECT_NEAR(diff._b, -0.1f, 0.0001f);
    IAUX_EXPECT_NEAR(diff._a, -0.3f, 0.0001f);

    iaColor4f scaled = a * 2.0f;
    IAUX_EXPECT_NEAR(scaled._r, 0.2f, 0.0001f);
    IAUX_EXPECT_NEAR(scaled._g, 0.4f, 0.0001f);
    IAUX_EXPECT_NEAR(scaled._b, 0.6f, 0.0001f);
    IAUX_EXPECT_NEAR(scaled._a, 0.8f, 0.0001f);

    iaColor4f zeroScaled = a * 0.0f;
    IAUX_EXPECT_EQUAL(zeroScaled, iaColor4f::transparent);
}

IAUX_TEST(Color4Tests, EqualityAndInequality)
{
    iaColor4f c1(0.1f, 0.2f, 0.3f, 0.4f);
    iaColor4f c2(0.1f, 0.2f, 0.3f, 0.4f);
    iaColor4f diffR(0.9f, 0.2f, 0.3f, 0.4f);
    iaColor4f diffG(0.1f, 0.9f, 0.3f, 0.4f);
    iaColor4f diffB(0.1f, 0.2f, 0.9f, 0.4f);
    iaColor4f diffA(0.1f, 0.2f, 0.3f, 0.9f);

    IAUX_EXPECT_TRUE(c1 == c2);
    IAUX_EXPECT_FALSE(c1 != c2);
    IAUX_EXPECT_TRUE(c1 != diffR);
    IAUX_EXPECT_TRUE(c1 != diffG);
    IAUX_EXPECT_TRUE(c1 != diffB);
    IAUX_EXPECT_TRUE(c1 != diffA);
}

IAUX_TEST(Color4Tests, IndexAndGetData)
{
    iaColor4f color(0.1f, 0.2f, 0.3f, 0.4f);
    IAUX_EXPECT_NEAR(color[0], 0.1f, 0.000001f);
    IAUX_EXPECT_NEAR(color[1], 0.2f, 0.000001f);
    IAUX_EXPECT_NEAR(color[2], 0.3f, 0.000001f);
    IAUX_EXPECT_NEAR(color[3], 0.4f, 0.000001f);

    color[3] = 0.9f;
    IAUX_EXPECT_NEAR(color._a, 0.9f, 0.000001f);

    const iaColor4c constColor(10, 20, 30, 40);
    IAUX_EXPECT_EQUAL(constColor[0], 10);
    IAUX_EXPECT_EQUAL(constColor[1], 20);
    IAUX_EXPECT_EQUAL(constColor[2], 30);
    IAUX_EXPECT_EQUAL(constColor[3], 40);

    float32 *data = color.getData();
    IAUX_EXPECT_NEAR(data[0], 0.1f, 0.000001f);
    IAUX_EXPECT_NEAR(data[3], 0.9f, 0.000001f);
}

IAUX_TEST(Color4Tests, StaticConstantsAndRandom)
{
    IAUX_EXPECT_EQUAL(iaColor4f::white, iaColor4f(1.0f, 1.0f, 1.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::black, iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::transparent, iaColor4f(0.0f, 0.0f, 0.0f, 0.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::red, iaColor4f(1.0f, 0.0f, 0.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::green, iaColor4f(0.0f, 1.0f, 0.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::blue, iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::yellow, iaColor4f(1.0f, 1.0f, 0.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::cyan, iaColor4f(0.0f, 1.0f, 1.0f, 1.0f));
    IAUX_EXPECT_EQUAL(iaColor4f::magenta, iaColor4f(1.0f, 0.0f, 1.0f, 1.0f));

    IAUX_EXPECT_EQUAL(iaColor4c::white, iaColor4c(255, 255, 255, 255));
    IAUX_EXPECT_EQUAL(iaColor4c::black, iaColor4c(0, 0, 0, 255));
    IAUX_EXPECT_EQUAL(iaColor4c::transparent, iaColor4c(0, 0, 0, 0));

    for (int i = 0; i < 100; ++i)
    {
        iaColor4f rf = iaColor4f::random();
        IAUX_EXPECT_TRUE(rf._r >= 0.0f && rf._r <= 1.0f);
        IAUX_EXPECT_TRUE(rf._g >= 0.0f && rf._g <= 1.0f);
        IAUX_EXPECT_TRUE(rf._b >= 0.0f && rf._b <= 1.0f);
        IAUX_EXPECT_TRUE(rf._a >= 0.0f && rf._a <= 1.0f);
    }
}
