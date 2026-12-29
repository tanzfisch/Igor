#include <iaux/test/iaTest.h>

#include <igor/generation/iPerlinNoise.h>

#include <cmath>
using namespace igor;

IAUX_TEST(PerlinNoiseTests, Range1D)
{
    // only non-negative coordinates here, see NegativeCoordinatesAreContinuous
    iPerlinNoise noise;

    bool inRange = true;
    for (int i = 0; i <= 500; ++i)
    {
        const float64 v = noise.getValue(i * 0.37);
        if (v < 0.0 || v > 1.0 || std::isnan(v))
        {
            inRange = false;
        }
    }
    IAUX_EXPECT_TRUE(inRange);

    bool octavesInRange = true;
    for (int i = 0; i <= 200; ++i)
    {
        const float64 v = noise.getValue(i * 0.13, 4, 0.5);
        if (v < 0.0 || v > 1.0 || std::isnan(v))
        {
            octavesInRange = false;
        }
    }
    IAUX_EXPECT_TRUE(octavesInRange);
}

IAUX_TEST(PerlinNoiseTests, Range3D)
{
    iPerlinNoise noise;

    bool inRange = true;
    for (int x = 0; x <= 10; ++x)
    {
        for (int y = 0; y <= 10; ++y)
        {
            const float64 v = noise.getValue(iaVector3d(x * 0.31, y * 0.27, 0.45));
            if (v < -1.0 || v > 1.0 || std::isnan(v))
            {
                inRange = false;
            }
        }
    }
    IAUX_EXPECT_TRUE(inRange);

    bool octavesInRange = true;
    for (int x = 0; x <= 10; ++x)
    {
        const float64 v = noise.getValue(iaVector3d(x * 0.31, 1.7, 2.3), 5, 0.5);
        if (v < -1.0 || v > 1.0 || std::isnan(v))
        {
            octavesInRange = false;
        }
    }
    IAUX_EXPECT_TRUE(octavesInRange);
}

IAUX_TEST(PerlinNoiseTests, DeterministicAndSeed)
{
    iPerlinNoise a;
    iPerlinNoise b;
    // default seed is 1337 for both
    IAUX_EXPECT_EQUAL(a.getValue(12.34), b.getValue(12.34));
    IAUX_EXPECT_EQUAL(a.getValue(iaVector3d(1.2, 3.4, 5.6)), b.getValue(iaVector3d(1.2, 3.4, 5.6)));

    // same position gives the same value
    IAUX_EXPECT_EQUAL(a.getValue(7.89), a.getValue(7.89));

    b.generateBase(42);
    bool different = false;
    for (int i = 0; i < 50; ++i)
    {
        if (a.getValue(i * 0.61 + 0.3) != b.getValue(i * 0.61 + 0.3))
        {
            different = true;
        }
    }
    IAUX_EXPECT_TRUE(different);

    iPerlinNoise c;
    c.generateBase(42);
    IAUX_EXPECT_EQUAL(b.getValue(3.21), c.getValue(3.21));

    // going back to the default seed restores the default sequence
    b.generateBase(1337);
    IAUX_EXPECT_EQUAL(a.getValue(3.21), b.getValue(3.21));
}

IAUX_TEST(PerlinNoiseTests, IntegerLatticeAndContinuity)
{
    iPerlinNoise noise;

    // 1D noise interpolates the permutation table, at integer positions the fade is 0
    // so the value is p[x] / 255
    bool latticeMatches = true;
    for (int i = 0; i < 20; ++i)
    {
        const float64 v = noise.getValue(static_cast<float64>(i));
        if (std::abs(v * 255.0 - std::round(v * 255.0)) > 1e-9)
        {
            latticeMatches = false;
        }
    }
    IAUX_EXPECT_TRUE(latticeMatches);

    // continuous: small steps give small changes
    bool continuous = true;
    float64 previous = noise.getValue(0.0);
    for (int i = 1; i <= 1000; ++i)
    {
        const float64 v = noise.getValue(i * 0.001);
        if (std::abs(v - previous) > 0.05)
        {
            continuous = false;
        }
        previous = v;
    }
    IAUX_EXPECT_TRUE(continuous);

    // periodic with period 256
    IAUX_EXPECT_NEAR(noise.getValue(5.3), noise.getValue(5.3 + 256.0), 1e-12);
    IAUX_EXPECT_NEAR(noise.getValue(iaVector3d(1.3, 2.3, 3.3)), noise.getValue(iaVector3d(1.3 + 256.0, 2.3, 3.3 + 256.0)), 1e-12);

    // one octave equals the plain value
    IAUX_EXPECT_NEAR(noise.getValue(2.7, 1), noise.getValue(2.7), 1e-12);
    IAUX_EXPECT_NEAR(noise.getValue(iaVector3d(2.7, 1.1, 0.4), 1), noise.getValue(iaVector3d(2.7, 1.1, 0.4)), 1e-12);
}

IAUX_TEST(PerlinNoiseTests, NegativeCoordinatesAreContinuous)
{
    iPerlinNoise noise;

    // crossing zero and negative integers should be as smooth as anywhere else
    bool continuous = true;
    float64 previous = noise.getValue(-3.0);
    for (int i = 1; i <= 3000; ++i)
    {
        const float64 v = noise.getValue(-3.0 + i * 0.001);
        if (std::abs(v - previous) > 0.05)
        {
            continuous = false;
        }
        previous = v;
    }
    IAUX_EXPECT_TRUE(continuous);

    // same for the 3D variant, walking diagonally through negative space
    bool continuous3D = true;
    float64 previous3D = noise.getValue(iaVector3d(-3.0, -2.0, -1.0));
    for (int i = 1; i <= 3000; ++i)
    {
        const float64 t = i * 0.001;
        const float64 v = noise.getValue(iaVector3d(-3.0 + t, -2.0 + t, -1.0 + t));
        if (std::abs(v - previous3D) > 0.05)
        {
            continuous3D = false;
        }
        previous3D = v;
    }
    IAUX_EXPECT_TRUE(continuous3D);
}

IAUX_TEST(PerlinNoiseTests, Range2D)
{
    iPerlinNoise noise;

    bool inRange = true;
    bool varies = false;
    const float64 first = noise.getValue(iaVector2d(0.37, 0.71));
    for (int i = -100; i <= 100; ++i)
    {
        for (int j = -100; j <= 100; ++j)
        {
            const float64 v = noise.getValue(iaVector2d(i * 0.37, j * 0.71));
            if (v < 0.0 || v > 1.0 || std::isnan(v))
            {
                inRange = false;
            }
            if (std::abs(v - first) > 0.1)
            {
                varies = true;
            }
        }
    }
    IAUX_EXPECT_TRUE(inRange);
    IAUX_EXPECT_TRUE(varies);

    bool octavesInRange = true;
    for (int i = -100; i <= 100; ++i)
    {
        const float64 v = noise.getValue(iaVector2d(i * 0.13, i * -0.29), 4, 0.5);
        if (v < 0.0 || v > 1.0 || std::isnan(v))
        {
            octavesInRange = false;
        }
    }
    IAUX_EXPECT_TRUE(octavesInRange);
}

IAUX_TEST(PerlinNoiseTests, Range4D)
{
    iPerlinNoise noise;

    bool inRange = true;
    bool varies = false;
    const float64 first = noise.getValue(iaVector4d(0.37, 0.71, 0.13, 0.53));
    for (int i = -2000; i <= 2000; ++i)
    {
        const float64 v = noise.getValue(iaVector4d(i * 0.37, i * -0.71, i * 0.13, i * 0.53));
        if (v < 0.0 || v > 1.0 || std::isnan(v))
        {
            inRange = false;
        }
        if (std::abs(v - first) > 0.1)
        {
            varies = true;
        }
    }
    IAUX_EXPECT_TRUE(inRange);
    IAUX_EXPECT_TRUE(varies);

    bool octavesInRange = true;
    for (int i = -100; i <= 100; ++i)
    {
        const float64 v = noise.getValue(iaVector4d(i * 0.13, i * -0.29, i * 0.41, i * 0.07), 4, 0.5);
        if (v < 0.0 || v > 1.0 || std::isnan(v))
        {
            octavesInRange = false;
        }
    }
    IAUX_EXPECT_TRUE(octavesInRange);
}

IAUX_TEST(PerlinNoiseTests, Lattice2DAnd4D)
{
    iPerlinNoise noise;

    // at integer positions the vector to the corner is zero so the raw value is 0, mapped to 0.5
    for (int i = -3; i <= 3; ++i)
    {
        IAUX_EXPECT_NEAR(noise.getValue(iaVector2d(i, i * 2)), 0.5, 1e-12);
        IAUX_EXPECT_NEAR(noise.getValue(iaVector4d(i, -i, i * 2, 3)), 0.5, 1e-12);
    }

    // periodic with period 256
    IAUX_EXPECT_NEAR(noise.getValue(iaVector2d(1.3, 2.3)), noise.getValue(iaVector2d(1.3 + 256.0, 2.3 - 256.0)), 1e-12);
    IAUX_EXPECT_NEAR(noise.getValue(iaVector4d(1.3, 2.3, 3.3, 4.3)), noise.getValue(iaVector4d(1.3 + 256.0, 2.3, 3.3 - 256.0, 4.3 + 512.0)), 1e-12);

    // one octave equals the plain value
    IAUX_EXPECT_NEAR(noise.getValue(iaVector2d(2.7, 1.1), 1), noise.getValue(iaVector2d(2.7, 1.1)), 1e-12);
    IAUX_EXPECT_NEAR(noise.getValue(iaVector4d(2.7, 1.1, 0.4, 5.9), 1), noise.getValue(iaVector4d(2.7, 1.1, 0.4, 5.9)), 1e-12);
}

IAUX_TEST(PerlinNoiseTests, Continuous2DAnd4D)
{
    iPerlinNoise noise;

    // walk diagonally through negative and positive space, including integer crossings
    bool continuous2D = true;
    bool continuous4D = true;
    float64 previous2D = noise.getValue(iaVector2d(-3.0, -2.0));
    float64 previous4D = noise.getValue(iaVector4d(-3.0, -2.0, -1.0, -4.0));
    for (int i = 1; i <= 6000; ++i)
    {
        const float64 t = i * 0.001;
        const float64 v2 = noise.getValue(iaVector2d(-3.0 + t, -2.0 + t));
        const float64 v4 = noise.getValue(iaVector4d(-3.0 + t, -2.0 + t, -1.0 + t, -4.0 + t));
        if (std::abs(v2 - previous2D) > 0.05)
        {
            continuous2D = false;
        }
        if (std::abs(v4 - previous4D) > 0.05)
        {
            continuous4D = false;
        }
        previous2D = v2;
        previous4D = v4;
    }
    IAUX_EXPECT_TRUE(continuous2D);
    IAUX_EXPECT_TRUE(continuous4D);
}

IAUX_TEST(PerlinNoiseTests, Seed2DAnd4D)
{
    iPerlinNoise a;
    iPerlinNoise b;
    IAUX_EXPECT_NEAR(a.getValue(iaVector2d(3.3, 4.7)), b.getValue(iaVector2d(3.3, 4.7)), 1e-15);
    IAUX_EXPECT_NEAR(a.getValue(iaVector4d(3.3, 4.7, 1.1, 0.2)), b.getValue(iaVector4d(3.3, 4.7, 1.1, 0.2)), 1e-15);

    b.generateBase(42);
    bool differs2D = false;
    bool differs4D = false;
    for (int i = 0; i < 50; ++i)
    {
        const iaVector2d p2(i * 0.37 + 0.1, i * 0.21 + 0.3);
        const iaVector4d p4(i * 0.37 + 0.1, i * 0.21 + 0.3, i * 0.11 + 0.7, i * 0.53 + 0.2);
        if (std::abs(a.getValue(p2) - b.getValue(p2)) > 1e-6)
        {
            differs2D = true;
        }
        if (std::abs(a.getValue(p4) - b.getValue(p4)) > 1e-6)
        {
            differs4D = true;
        }
    }
    IAUX_EXPECT_TRUE(differs2D);
    IAUX_EXPECT_TRUE(differs4D);
}
