#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaThread.h>
using namespace iaux;

#include <atomic>
#include <thread>

namespace
{
    struct ThreadWorker
    {
        std::atomic<bool> ran{false};
        std::atomic<bool> sawMainThread{true};
        std::atomic<iaID32> workerThreadID{IGOR_INVALID_ID};
        iaThread *passedPtr = nullptr;

        void run(iaThread *thread)
        {
            passedPtr = thread;
            sawMainThread.store(iaThread::isMainThread());
            workerThreadID.store(iaThread::getThisThreadID());
            ran.store(true);
        }
    };
}

IAUX_TEST(ThreadTests, MainThreadAndRunJoin)
{
    IAUX_EXPECT_TRUE(iaThread::isMainThread());
    iaID32 mainID = iaThread::getThisThreadID();
    IAUX_EXPECT_NOT_EQUAL(mainID, IGOR_INVALID_ID);

    iaThread thread(L"TestWorker");
    IAUX_EXPECT_EQUAL(thread.getType(), L"TestWorker");
    IAUX_EXPECT_TRUE(thread.getState() == iaThreadState::Init);
    IAUX_EXPECT_NOT_EQUAL(thread.getID(), IGOR_INVALID_ID);

    ThreadWorker worker;
    thread.run(iThreadCallbackDelegate(&worker, &ThreadWorker::run));
    thread.join();

    IAUX_EXPECT_TRUE(worker.ran.load());
    IAUX_EXPECT_FALSE(worker.sawMainThread.load());
    IAUX_EXPECT_EQUAL(worker.passedPtr, &thread);
    IAUX_EXPECT_EQUAL(worker.workerThreadID.load(), thread.getID());
    IAUX_EXPECT_NOT_EQUAL(worker.workerThreadID.load(), mainID);
    IAUX_EXPECT_TRUE(thread.getState() == iaThreadState::Done);

    iaThread thread2;
    IAUX_EXPECT_NOT_EQUAL(thread.getID(), thread2.getID());
    IAUX_EXPECT_NOT_EQUAL(thread2.getID(), mainID);

    // Non-iaThread std::thread should also get a unique, stable ID distinct from mainID
    std::atomic<iaID32> externalID1{IGOR_INVALID_ID};
    std::atomic<iaID32> externalID2{IGOR_INVALID_ID};
    std::thread rawThread([&]() {
        externalID1.store(iaThread::getThisThreadID());
        externalID2.store(iaThread::getThisThreadID());
    });
    rawThread.join();

    IAUX_EXPECT_NOT_EQUAL(externalID1.load(), IGOR_INVALID_ID);
    IAUX_EXPECT_NOT_EQUAL(externalID1.load(), mainID);
    IAUX_EXPECT_NOT_EQUAL(externalID1.load(), thread.getID());
    IAUX_EXPECT_EQUAL(externalID1.load(), externalID2.load());
}
