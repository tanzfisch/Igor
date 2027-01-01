#include <iaux/test/iaTest.h>

#include <igor/resources/config/iConfig.h>
#include <igor/resources/script/iScriptEngine.h>
#include <igor/system/iTimer.h>
#include <igor/threading/iTaskManager.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <thread>

using namespace igor;
using namespace iaux;

namespace
{
    struct TaskManagerTestState
    {
        std::atomic<int32> _created{0};
        std::atomic<int32> _deleted{0};
        std::atomic<int32> _started{0};
        std::atomic<int32> _finishedDuringShutdown{0};
        std::atomic<bool> _release{false};
        std::promise<void> _shutdownDone;
    };

    class TaskManagerTestTask : public iTask
    {
    public:
        TaskManagerTestTask(std::shared_ptr<TaskManagerTestState> state, bool waitForShutdown = false, bool repeating = false, bool queueDuringShutdown = false)
            : iTask(nullptr, waitForShutdown ? TASK_PRIORITY_MAX : TASK_PRIORITY_DEFAULT, repeating),
              _state(state), _waitForShutdown(waitForShutdown), _queueDuringShutdown(queueDuringShutdown)
        {
            _state->_created++;
        }

        ~TaskManagerTestTask() override
        {
            _state->_deleted++;
        }

    protected:
        void run() override
        {
            if (_waitForShutdown)
            {
                _state->_started++;
                while (iTaskManager::isRunning() && !_state->_release)
                {
                    std::this_thread::yield();
                }

                if (_queueDuringShutdown)
                {
                    iTaskManager::getInstance().addTask(new TaskManagerTestTask(_state));
                }
                if (!iTaskManager::isRunning())
                {
                    _state->_finishedDuringShutdown++;
                }
            }
        }

    private:
        std::shared_ptr<TaskManagerTestState> _state;
        bool _waitForShutdown;
        bool _queueDuringShutdown;
    };

    /*! sets up the modules needed by the task manager with a fixed number of worker threads
    */
    struct TaskManagerTestFixture
    {
        bool _createdTimer = false;
        bool _createdConfig = false;
        bool _createdScript = false;
        bool _keep = false;
        iaString _previousMinThreads;
        iaString _previousMaxThreads;

        TaskManagerTestFixture(const char *threads)
        {
            _createdTimer = !iTimer::isInstantiated();
            if (_createdTimer)
            {
                iTimer::createInstance();
            }
            _createdConfig = !iConfig::isInstantiated();
            if (_createdConfig)
            {
                iConfig::createInstance();
            }
            _createdScript = !iScriptEngine::isInstantiated();
            if (_createdScript)
            {
                iScriptEngine::createInstance();
            }

            iConfig &config = iConfig::getInstance();
            _previousMinThreads = config.hasValue("igor.minThreads") ? config.getValue("igor.minThreads") : iaString("0");
            _previousMaxThreads = config.hasValue("igor.maxThreads") ? config.getValue("igor.maxThreads") : iaString::toString(std::max<int64>(1, std::thread::hardware_concurrency() / 4));
            config.setValue("igor.minThreads", threads);
            config.setValue("igor.maxThreads", threads);
        }

        ~TaskManagerTestFixture()
        {
            if (_keep)
            {
                return;
            }

            iConfig &config = iConfig::getInstance();
            config.setValue("igor.minThreads", _previousMinThreads);
            config.setValue("igor.maxThreads", _previousMaxThreads);

            if (_createdScript)
            {
                iScriptEngine::destroyInstance();
            }
            if (_createdConfig)
            {
                iConfig::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }
    };

    bool destroyTaskManagerWithinTime(std::shared_ptr<TaskManagerTestState> state)
    {
        std::future<void> done = state->_shutdownDone.get_future();
        std::thread shutdown([state]()
        {
            iTaskManager::destroyInstance();
            state->_shutdownDone.set_value();
        });

        if (done.wait_for(std::chrono::seconds(5)) != std::future_status::ready)
        {
            state->_release = true;
            shutdown.detach();
            return false;
        }
        shutdown.join();
        return true;
    }
}

IAUX_TEST(TaskManagerTests, ShutdownWithActiveTasks)
{
    IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
    if (iTaskManager::isInstantiated())
    {
        return;
    }

    TaskManagerTestFixture fixture("8");

    for (int32 iteration = 0; iteration < 1000; ++iteration)
    {
        auto state = std::make_shared<TaskManagerTestState>();
        iTaskManager::createInstance();
        iTaskManager &manager = iTaskManager::getInstance();
        IAUX_EXPECT_EQUAL(manager.getRegularThreadCount(), static_cast<uint32>(8));

        const int32 waitingTasks = (iteration % 4 == 0) ? 4 : 2;
        for (int32 i = 0; i < waitingTasks; ++i)
        {
            manager.addTask(new TaskManagerTestTask(state, true));
        }

        const auto startDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (state->_started < waitingTasks && std::chrono::steady_clock::now() < startDeadline)
        {
            std::this_thread::yield();
        }
        IAUX_EXPECT_EQUAL(state->_started.load(), waitingTasks);

        if (iteration % 2 == 0)
        {
            manager.addTask(new TaskManagerTestTask(state, false, true));
        }
        for (int32 i = 0; i < 8; ++i)
        {
            manager.addTask(new TaskManagerTestTask(state));
        }
        for (int32 i = 0; i < iteration % 10; ++i)
        {
            std::this_thread::yield();
        }

        const bool stopped = destroyTaskManagerWithinTime(state);
        IAUX_EXPECT_TRUE(stopped);
        if (!stopped)
        {
            fixture._keep = true;
            return;
        }

        IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
        IAUX_EXPECT_FALSE(iTaskManager::isRunning());
        IAUX_EXPECT_EQUAL(state->_finishedDuringShutdown.load(), waitingTasks);
        IAUX_EXPECT_EQUAL(state->_deleted.load(), state->_created.load());
    }
}

IAUX_TEST(TaskManagerTests, ShutdownDeletesTasksQueuedDuringShutdown)
{
    IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
    if (iTaskManager::isInstantiated())
    {
        return;
    }

    TaskManagerTestFixture fixture("2");

    auto state = std::make_shared<TaskManagerTestState>();
    iTaskManager::createInstance();
    for (int32 i = 0; i < 2; ++i)
    {
        iTaskManager::getInstance().addTask(new TaskManagerTestTask(state, true, false, true));
    }

    const auto startDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (state->_started < 2 && std::chrono::steady_clock::now() < startDeadline)
    {
        std::this_thread::yield();
    }
    IAUX_EXPECT_EQUAL(state->_started.load(), 2);

    const bool stopped = destroyTaskManagerWithinTime(state);
    IAUX_EXPECT_TRUE(stopped);
    if (!stopped)
    {
        fixture._keep = true;
        return;
    }

    IAUX_EXPECT_EQUAL(state->_created.load(), 4);
    IAUX_EXPECT_EQUAL(state->_deleted.load(), state->_created.load());
}

namespace
{
    struct QueuedTaskTestState
    {
        std::atomic<int32> _created{0};
        std::atomic<int32> _deleted{0};
        std::atomic<int32> _started{0};
        std::atomic<bool> _release{false};
        iaMutex _orderMutex;
        std::vector<int32> _order;
    };

    class QueuedTestTask : public iTask
    {
    public:
        QueuedTestTask(std::shared_ptr<QueuedTaskTestState> state, int32 label, uint32 priority, bool blocker)
            : iTask(nullptr, priority, false), _state(state), _label(label), _blocker(blocker)
        {
            _state->_created++;
        }

        ~QueuedTestTask() override
        {
            _state->_deleted++;
        }

        bool ran() const
        {
            return _ran;
        }

    protected:
        void run() override
        {
            _ran = true;
            if (_blocker)
            {
                _state->_started++;
                while (!_state->_release)
                {
                    std::this_thread::yield();
                }
                return;
            }

            _state->_orderMutex.lock();
            _state->_order.push_back(_label);
            _state->_orderMutex.unlock();
        }

    private:
        std::shared_ptr<QueuedTaskTestState> _state;
        int32 _label;
        bool _blocker;
        std::atomic<bool> _ran{false};
    };

    bool waitForStartedBlockers(const std::shared_ptr<QueuedTaskTestState> &state, int32 count)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (state->_started < count && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::yield();
        }
        return state->_started == count;
    }

    bool waitForOrderSize(const std::shared_ptr<QueuedTaskTestState> &state, size_t count)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (std::chrono::steady_clock::now() < deadline)
        {
            state->_orderMutex.lock();
            const size_t size = state->_order.size();
            state->_orderMutex.unlock();
            if (size >= count)
            {
                return true;
            }
            std::this_thread::yield();
        }
        return false;
    }
}

IAUX_TEST(TaskManagerTests, QueuedTasksRunInPriorityOrder)
{
    IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
    if (iTaskManager::isInstantiated())
    {
        return;
    }

    TaskManagerTestFixture fixture("1");
    auto state = std::make_shared<QueuedTaskTestState>();
    iTaskManager::createInstance();
    iTaskManager &manager = iTaskManager::getInstance();

    manager.addTask(new QueuedTestTask(state, 0, iTask::TASK_PRIORITY_MAX, true));
    IAUX_EXPECT_TRUE(waitForStartedBlockers(state, 1));

    manager.addTask(new QueuedTestTask(state, 30, 30, false));
    manager.addTask(new QueuedTestTask(state, 10, 10, false));
    manager.addTask(new QueuedTestTask(state, 20, 20, false));
    manager.addTask(new QueuedTestTask(state, 5, 5, false));

    state->_release = true;
    IAUX_EXPECT_TRUE(waitForOrderSize(state, 4));

    const std::vector<int32> expected{5, 10, 20, 30};
    IAUX_EXPECT_TRUE(state->_order == expected);

    iTaskManager::destroyInstance();
    IAUX_EXPECT_EQUAL(state->_deleted.load(), state->_created.load());
}

IAUX_TEST(TaskManagerTests, CancelledQueuedTaskIsDeletedWithoutRunning)
{
    IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
    if (iTaskManager::isInstantiated())
    {
        return;
    }

    TaskManagerTestFixture fixture("1");
    auto state = std::make_shared<QueuedTaskTestState>();
    iTaskManager::createInstance();
    iTaskManager &manager = iTaskManager::getInstance();

    manager.addTask(new QueuedTestTask(state, 0, iTask::TASK_PRIORITY_MAX, true));
    IAUX_EXPECT_TRUE(waitForStartedBlockers(state, 1));

    auto *cancelled = new QueuedTestTask(state, 1, 20, false);
    const iTaskID cancelledID = manager.addTask(cancelled);
    const iTaskID keptID = manager.addTask(new QueuedTestTask(state, 2, 20, false));
    const iTaskID incomingID = manager.addTask(new QueuedTestTask(state, 3, 20, false));

    IAUX_EXPECT_TRUE(manager.cancelQueuedTask(cancelledID));
    IAUX_EXPECT_TRUE(manager.getTask(cancelledID) == nullptr);
    IAUX_EXPECT_FALSE(manager.cancelQueuedTask(cancelledID));
    IAUX_EXPECT_TRUE(manager.getTask(keptID) != nullptr);
    IAUX_EXPECT_TRUE(manager.getTask(incomingID) != nullptr);

    state->_release = true;
    IAUX_EXPECT_TRUE(waitForOrderSize(state, 2));

    iTaskManager::destroyInstance();

    const std::vector<int32> expected{2, 3};
    IAUX_EXPECT_TRUE(state->_order == expected);
    IAUX_EXPECT_EQUAL(state->_deleted.load(), state->_created.load());
}

IAUX_TEST(TaskManagerTests, RunningTaskIsNotCancelled)
{
    IAUX_EXPECT_FALSE(iTaskManager::isInstantiated());
    if (iTaskManager::isInstantiated())
    {
        return;
    }

    TaskManagerTestFixture fixture("1");
    auto state = std::make_shared<QueuedTaskTestState>();
    iTaskManager::createInstance();
    iTaskManager &manager = iTaskManager::getInstance();

    auto *running = new QueuedTestTask(state, 0, iTask::TASK_PRIORITY_MAX, true);
    const iTaskID runningID = manager.addTask(running);
    IAUX_EXPECT_TRUE(waitForStartedBlockers(state, 1));

    IAUX_EXPECT_FALSE(manager.cancelQueuedTask(runningID));
    IAUX_EXPECT_TRUE(manager.getTask(runningID) == running);
    IAUX_EXPECT_TRUE(running->ran());

    state->_release = true;
    iTaskManager::destroyInstance();
    IAUX_EXPECT_EQUAL(state->_deleted.load(), state->_created.load());
}
