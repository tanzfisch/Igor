#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaEvent.h>
using namespace iaux;

#include <sstream>

namespace
{
    int gFreeFuncSum = 0;

    void freeAdd(int v)
    {
        gFreeFuncSum += v;
    }

    int freeDouble(int v)
    {
        return v * 2;
    }

    struct EventReceiver
    {
        int total = 0;
        int pings = 0;

        void onValue(int v)
        {
            total += v;
        }

        void onPing()
        {
            pings++;
        }
    };

    IGOR_EVENT_DEFINITION(TestValue, int);
    IGOR_EVENT_DEFINITION_NO_ARGS(TestPing);
}

IAUX_TEST(EventTests, DelegateBasicsAndComparison)
{
    iaDelegate<int, int> empty;
    IAUX_EXPECT_FALSE(empty.isValid());

    iaDelegate<int, int> fn1(&freeDouble);
    iaDelegate<int, int> fn2(&freeDouble);
    IAUX_EXPECT_TRUE(fn1.isValid());
    IAUX_EXPECT_EQUAL(fn1(21), 42);
    IAUX_EXPECT_TRUE(fn1 == fn2);
    IAUX_EXPECT_FALSE(fn1 != fn2);

    iaDelegate<int, int> copy(fn1);
    IAUX_EXPECT_TRUE(copy == fn1);
    IAUX_EXPECT_EQUAL(copy(5), 10);

    std::wstringstream ss;
    fn1.getInfo(ss);
    IAUX_EXPECT_FALSE(ss.str().empty());

    fn1.clear();
    IAUX_EXPECT_FALSE(fn1.isValid());

    EventReceiver r1;
    EventReceiver r2;
    TestValueDelegate d1(&r1, &EventReceiver::onValue);
    TestValueDelegate d2(&r1, &EventReceiver::onValue);
    TestValueDelegate d3(&r2, &EventReceiver::onValue);
    IAUX_EXPECT_TRUE(d1 == d2);
    IAUX_EXPECT_TRUE(d1 != d3);
}

IAUX_TEST(EventTests, AddRemoveFireOnceBlockAndClear)
{
    gFreeFuncSum = 0;
    EventReceiver receiver;

    TestValueEvent ev;
    IAUX_EXPECT_FALSE(ev.hasDelegates());
    IAUX_EXPECT_FALSE(ev.isBlocked());

    TestValueDelegate dMember(&receiver, &EventReceiver::onValue);
    TestValueDelegate dFree(&freeAdd);

    ev.add(dMember);
    ev.add(dFree, true); // fireOnce
    IAUX_EXPECT_TRUE(ev.hasDelegates());

    ev(10);
    IAUX_EXPECT_EQUAL(receiver.total, 10);
    IAUX_EXPECT_EQUAL(gFreeFuncSum, 10);

    // Second fire: fireOnce delegate must not fire again
    ev(5);
    IAUX_EXPECT_EQUAL(receiver.total, 15);
    IAUX_EXPECT_EQUAL(gFreeFuncSum, 10);

    // Block suppresses event
    ev.block();
    IAUX_EXPECT_TRUE(ev.isBlocked());
    ev(100);
    IAUX_EXPECT_EQUAL(receiver.total, 15);

    ev.unblock();
    IAUX_EXPECT_FALSE(ev.isBlocked());
    ev(3);
    IAUX_EXPECT_EQUAL(receiver.total, 18);

    // Remove and clear
    ev.remove(dMember);
    IAUX_EXPECT_FALSE(ev.hasDelegates());
    ev(99);
    IAUX_EXPECT_EQUAL(receiver.total, 18);

    ev.add(dMember);
    ev.clear();
    IAUX_EXPECT_FALSE(ev.hasDelegates());
}

IAUX_TEST(EventTests, NoArgsAndMainThreadPool)
{
    EventReceiver receiver;
    TestPingEvent pingEvent;
    TestPingDelegate dPing(&receiver, &EventReceiver::onPing);

    pingEvent.add(dPing, false, iaExecuteType::NextFrameMainThread);
    pingEvent();
    // Not fired yet until pool executes
    IAUX_EXPECT_EQUAL(receiver.pings, 0);

    iaEventPool::getInstance().execute();
    IAUX_EXPECT_EQUAL(receiver.pings, 1);

    pingEvent.clear();
}
