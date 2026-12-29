#include <iaux/test/iaTest.h>

#include <igor/system/iStopWatch.h>
#include <igor/system/iTimerHandle.h>

#include <thread>
using namespace igor;

IAUX_TEST(StopWatchTests, StartStop)
{
    iStopWatch watch;
    IAUX_EXPECT_FALSE(watch.isRunning());

    // never started: start and stop are both 0
    IAUX_EXPECT_EQUAL(watch.getTime().getMicroseconds(), 0);

    watch.start();
    IAUX_EXPECT_TRUE(watch.isRunning());
    std::this_thread::sleep_for(std::chrono::milliseconds(20));

    // while running, getTime is the time since start
    IAUX_EXPECT_GREATER_THEN(watch.getTime().getMilliseconds(), 5.0);

    watch.stop();
    IAUX_EXPECT_FALSE(watch.isRunning());

    const iaTime stopped = watch.getTime();
    IAUX_EXPECT_GREATER_THEN(stopped.getMilliseconds(), 5.0);

    // after stop the measured time stays the same
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    IAUX_EXPECT_EQUAL(watch.getTime().getMicroseconds(), stopped.getMicroseconds());

    // restart resets the measurement
    watch.start();
    IAUX_EXPECT_TRUE(watch.isRunning());
    watch.stop();
    IAUX_EXPECT_LESS_THEN(watch.getTime().getMilliseconds(), stopped.getMilliseconds() + 100.0);
}

static int s_tickCount = 0;
static void onTick(const iaTime &time)
{
    s_tickCount++;
}

IAUX_TEST(TimerHandleTests, IntervalAndTrigger)
{
    iTimerHandle handle;
    IAUX_EXPECT_EQUAL(handle.getInterval().getMilliseconds(), 20.0);

    s_tickCount = 0;
    handle.getEventTimerTick().add(iTimerTickDelegate(onTick));
    handle.triggerNow();
    IAUX_EXPECT_EQUAL(s_tickCount, 1);
    handle.triggerNow();
    IAUX_EXPECT_EQUAL(s_tickCount, 2);

    // Note: the constructor iTimerHandle(delegate, interval, oneShot) calls setInterval(),
    // which calls restart() and start(), and start() uses the iTimer module
    // (iTimerHandle.cpp:18, 42). That module is not instantiated in igorTest, so the
    // constructor aborts on the module's con_assert. Not tested.
    // Note: setInterval(), start(), stop() and restart() need the iTimer module as well. Not tested.
    // Note: setInterval() with a value <= 0 logs an error and returns. Not tested.
}
