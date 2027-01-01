#include <iaux/test/iaTest.h>

#include <igor/generation/iNoise.h>

#include <cmath>

using namespace igor;

IAUX_TEST(NoiseTests, HashDeterminismAndSeedSensitivity)
{
    const uint64 h1 = iNoise::hash2D(10, -20, 1337);
    const uint64 h2 = iNoise::hash2D(10, -20, 1337);
    const uint64 h3 = iNoise::hash2D(10, -20, 1338);
    const uint64 h4 = iNoise::hash2D(-10, 20, 1337);

    IAUX_EXPECT_EQUAL(h1, h2);
    IAUX_EXPECT_NOT_EQUAL(h1, h3);
    IAUX_EXPECT_NOT_EQUAL(h1, h4);

    const float64 u = iNoise::hashToUnit(h1);
    IAUX_EXPECT_TRUE(u >= 0.0 && u < 1.0);

    const uint64 h3d1 = iNoise::hash3D(-5, 3, 12, 42);
    const uint64 h3d2 = iNoise::hash3D(-5, 3, 12, 42);
    const uint64 h3d3 = iNoise::hash3D(-5, 4, 12, 42);
    IAUX_EXPECT_EQUAL(h3d1, h3d2);
    IAUX_EXPECT_NOT_EQUAL(h3d1, h3d3);
}

IAUX_TEST(NoiseTests, Gradient2DAnalyticDerivativesMatchFiniteDifference)
{
    const uint64 seed = 98765;
    const float64 eps = 1e-5;
    const float64 coords[][2] = {
        {1.37, 2.81},
        {-4.23, 0.61},
        {-12.75, -8.19},
        {0.15, -3.44}};

    for (const auto &pt : coords)
    {
        const float64 x = pt[0];
        const float64 z = pt[1];
        const iNoiseSample2 s = iNoise::gradient2D(x, z, seed);
        const float64 dxNum = (iNoise::gradient2D(x + eps, z, seed)._value -
                               iNoise::gradient2D(x - eps, z, seed)._value) /
                              (2.0 * eps);
        const float64 dzNum = (iNoise::gradient2D(x, z + eps, seed)._value -
                               iNoise::gradient2D(x, z - eps, seed)._value) /
                              (2.0 * eps);

        IAUX_EXPECT_NEAR(s._dx, dxNum, 1e-4);
        IAUX_EXPECT_NEAR(s._dz, dzNum, 1e-4);
    }
}

IAUX_TEST(NoiseTests, Gradient3DAndWorley2D)
{
    const float64 v1 = iNoise::gradient3D(1.25, -2.5, 3.75, 1337);
    const float64 v2 = iNoise::gradient3D(1.25, -2.5, 3.75, 1337);
    const float64 v3 = iNoise::gradient3D(1.25, -2.5, 3.75, 42);
    IAUX_EXPECT_NEAR(v1, v2, 1e-12);
    IAUX_EXPECT_TRUE(std::abs(v1 - v3) > 1e-6);

    const float64 fbm = iNoise::fbm3D(0.4, 0.8, -0.3, 3, 1337);
    IAUX_EXPECT_TRUE(std::isfinite(fbm));

    const iWorleySample2 w = iNoise::worley2D(-3.2, 5.7, 0.75, 1337);
    IAUX_EXPECT_TRUE(w._f1 >= 0.0);
    IAUX_EXPECT_TRUE(w._f2 >= w._f1);
    IAUX_EXPECT_TRUE(w._cellHash >= 0.0 && w._cellHash < 1.0);
    IAUX_EXPECT_TRUE(w._cellHash2 >= 0.0 && w._cellHash2 < 1.0);
    IAUX_EXPECT_TRUE(w._cellHash3 >= 0.0 && w._cellHash3 < 1.0);
}
