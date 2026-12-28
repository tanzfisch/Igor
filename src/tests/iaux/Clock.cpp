#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaClock.h>
using namespace iaux;

#include <cmath>

IAUX_TEST(ClockTests, MonotonicAndUnitConsistency)
{
    int64 us1 = iaClock::getTimeMicroseconds();
    float64 ms1 = iaClock::getTimeMilliseconds();
    float64 s1 = iaClock::getTimeSeconds();
    int64 us2 = iaClock::getTimeMicroseconds();

    IAUX_EXPECT_TRUE(us1 >= 0);
    IAUX_EXPECT_TRUE(us2 >= us1);
    IAUX_EXPECT_TRUE(ms1 >= 0.0);
    IAUX_EXPECT_TRUE(s1 >= 0.0);

    // ms and s should be consistent with us (within 100ms even under load)
    IAUX_EXPECT_TRUE(std::abs(ms1 - (static_cast<float64>(us1) / 1000.0)) < 100.0);
    IAUX_EXPECT_TRUE(std::abs(s1 - (ms1 / 1000.0)) < 0.1);
}
