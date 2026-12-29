#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaRandomNumberGenerator.h>
#include <iaux/math/iaRandom.h>
using namespace iaux;

IAUX_TEST(RandomTests, GetNextFloat)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    for (int i = 0; i < 1000000; ++i)
    {
        float64 value = rand.getNextFloat();
        IAUX_EXPECT_TRUE(value >= 0.0 && value <= 1.0);
    }
}

IAUX_TEST(RandomTests, GetNextFloatRange)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    for (int i = 0; i < 1000000; ++i)
    {
        float64 value = rand.getNextFloatRange(-10.0, -5.0);
        IAUX_EXPECT_TRUE(value >= -10.0 && value <= -5.0);
    }

    for (int i = 0; i < 1000000; ++i)
    {
        float64 value = rand.getNextFloatRange(5.0, 10.0);
        IAUX_EXPECT_TRUE(value >= 5.0 && value <= 10.0);
    }

    for (int i = 0; i < 1000000; ++i)
    {
        float64 value = rand.getNextFloatRange(-5.0, 10.0);
        IAUX_EXPECT_TRUE(value >= -5.0 && value <= 10.0);
    }
}

IAUX_TEST(RandomTests, GetNextRange1)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    for (int i = 0; i < 1000000; ++i)
    {
        int64 value = rand.getNextRange(-10, -5);
        IAUX_EXPECT_TRUE(value >= -10 && value <= -5);
    }

    for (int i = 0; i < 1000000; ++i)
    {
        int64 value = rand.getNextRange(5, 10);
        IAUX_EXPECT_TRUE(value >= 5 && value <= 10);
    }

    for (int i = 0; i < 1000000; ++i)
    {
        int64 value = rand.getNextRange(-5, 10);
        IAUX_EXPECT_TRUE(value >= -5 && value <= 10);
    }
}

IAUX_TEST(RandomTests, GetNextRange2)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    for (int i = 0; i < 1000000; ++i)
    {
        int64 value = rand.getNextRange(10);
        IAUX_EXPECT_TRUE(value >= 0 && value <= 10);
    }
}

IAUX_TEST(RandomTests, GetNextRangeExponentialIncrease)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    int counters[6];
    for(int i=0;i<6;++i)
    {
        counters[i] = 0;
    }

    for (int i = 0; i < 1000000; ++i)
    {
        counters[rand.getNextRangeExponentialIncrease(5, 10, 0.6) - 5]++;
    }

    IAUX_EXPECT_GREATER_THEN(counters[5], counters[4]);
    IAUX_EXPECT_GREATER_THEN(counters[4], counters[3]);
    IAUX_EXPECT_GREATER_THEN(counters[3], counters[2]);
    IAUX_EXPECT_GREATER_THEN(counters[2], counters[1]);
    IAUX_EXPECT_GREATER_THEN(counters[1], counters[0]);
}

IAUX_TEST(RandomTests, getNextRangeExponentialDecrease)
{
    iaRandomNumberGenerator rand;
    rand.setSeed(1234);

    int counters[6];
    for(int i=0;i<6;++i)
    {
        counters[i] = 0;
    }

    for (int i = 0; i < 1000000; ++i)
    {
        counters[rand.getNextRangeExponentialDecrease(5, 10, 0.6) - 5]++;
    }

    IAUX_EXPECT_LESS_THEN(counters[5], counters[4]);
    IAUX_EXPECT_LESS_THEN(counters[4], counters[3]);
    IAUX_EXPECT_LESS_THEN(counters[3], counters[2]);
    IAUX_EXPECT_LESS_THEN(counters[2], counters[1]);
    IAUX_EXPECT_LESS_THEN(counters[1], counters[0]);
}
IAUX_TEST(RandomTests, DeterminismAndDegenerateRanges)
{
    iaRandomNumberGenerator r1(42);
    iaRandomNumberGenerator r2(42);

    for (int i = 0; i < 100; ++i)
    {
        IAUX_EXPECT_EQUAL(r1.getNext(), r2.getNext());
    }

    // Re-seeding resets sequence
    r1.setSeed(999);
    r2.setSeed(999);
    for (int i = 0; i < 50; ++i)
    {
        IAUX_EXPECT_NEAR(r1.getNextFloat(), r2.getNextFloat(), 1e-12);
    }

    // Degenerate min == max ranges
    IAUX_EXPECT_EQUAL(r1.getNextRange(7, 7), 7);
    IAUX_EXPECT_EQUAL(r1.getNextRange(-3, -3), -3);
    float64 tiny = r1.getNextFloatRange(2.5, 2.500001);
    IAUX_EXPECT_TRUE(tiny >= 2.5 && tiny <= 2.500001);
}

IAUX_TEST(RandomTests, StaticIaRandom)
{
    iaRandom::setSeed(2026);
    uint64 first = iaRandom::getNext();
    iaRandom::setSeed(2026);
    IAUX_EXPECT_EQUAL(iaRandom::getNext(), first);

    for (int i = 0; i < 1000; ++i)
    {
        float64 f = iaRandom::getNextFloat();
        IAUX_EXPECT_TRUE(f >= 0.0 && f <= 1.0);

        float64 fr = iaRandom::getNextFloatRange(-2.0, 3.0);
        IAUX_EXPECT_TRUE(fr >= -2.0 && fr <= 3.0);

        int64 ir = iaRandom::getNextRange(-5, 5);
        IAUX_EXPECT_TRUE(ir >= -5 && ir <= 5);

        int64 ir2 = iaRandom::getNextRange(10);
        IAUX_EXPECT_TRUE(ir2 >= 0 && ir2 <= 10);

        int64 ie = iaRandom::getNextRangeExponentialIncrease(1, 5);
        IAUX_EXPECT_TRUE(ie >= 1 && ie <= 5);

        int64 id = iaRandom::getNextRangeExponentialDecrease(1, 5);
        IAUX_EXPECT_TRUE(id >= 1 && id <= 5);
    }
}
