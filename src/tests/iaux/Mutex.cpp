#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaMutex.h>
using namespace iaux;

#include <thread>
#include <vector>

IAUX_TEST(MutexTests, LockUnlockAndScopedLock)
{
    iaMutex mutex;
    mutex.lock();
    mutex.unlock();

    {
        iaMutex::iaScopedLock lock(mutex);
    }

    // Re-acquiring after scoped lock exits must succeed
    mutex.lock();
    mutex.unlock();
}

IAUX_TEST(MutexTests, MultiThreadedContention)
{
    iaMutex mutex;
    int counter = 0;
    constexpr int threadCount = 4;
    constexpr int iterations = 10000;

    std::vector<std::thread> threads;
    for (int t = 0; t < threadCount; ++t)
    {
        threads.emplace_back([&mutex, &counter]() {
            for (int i = 0; i < iterations; ++i)
            {
                iaMutex::iaScopedLock lock(mutex);
                ++counter;
            }
        });
    }

    for (auto &th : threads)
    {
        th.join();
    }

    IAUX_EXPECT_EQUAL(counter, threadCount * iterations);
}
