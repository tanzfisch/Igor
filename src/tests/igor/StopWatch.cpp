#include <iaux/test/iaTest.h>

#include <igor/system/iStopWatch.h>
#include <igor/system/iTimerHandle.h>
#include <igor/system/iTimer.h>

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

    // Note: setInterval() with a value <= 0 logs an error and returns. Not tested.
}

IAUX_TEST(TimerHandleTests, StartStopAndInterval)
{
    // start(), stop() and setInterval() need the timer module
    const bool createdTimer = !iTimer::isInstantiated();
    if (createdTimer)
    {
        iTimer::createInstance();
    }

    // the constructor with a delegate sets the interval and starts the handle
    iTimerHandle handle(iTimerTickDelegate(onTick), iaTime::fromMilliseconds(50.0));
    IAUX_EXPECT_EQUAL(handle.getInterval().getMilliseconds(), 50.0);

    handle.setInterval(iaTime::fromMilliseconds(100.0));
    IAUX_EXPECT_EQUAL(handle.getInterval().getMilliseconds(), 100.0);

    // start and stop can be called repeatedly
    handle.stop();
    handle.stop();
    handle.start();
    handle.start();
    handle.restart();
    IAUX_EXPECT_EQUAL(handle.getInterval().getMilliseconds(), 100.0);

    // one shot handle
    iTimerHandle oneShot(iTimerTickDelegate(onTick), iaTime::fromMilliseconds(10.0), true);
    IAUX_EXPECT_EQUAL(oneShot.getInterval().getMilliseconds(), 10.0);
    oneShot.stop();

    handle.stop();

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}
