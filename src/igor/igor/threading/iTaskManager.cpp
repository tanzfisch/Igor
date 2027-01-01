// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/threading/iTaskManager.h>

#include <igor/system/iApplication.h>
#include <igor/threading/iRenderContextThread.h>
#include <igor/threading/tasks/iTask.h>
#include <igor/system/iWindow.h>
#include <igor/resources/config/iConfig.h>

#include <iaux/system/iaConsole.h>

#include <thread>


namespace igor
{

    std::atomic<bool> iTaskManager::_running{false};

    static int64 getThreadCountFromConfig()
    {
        // by default use about a quarter of the available CPUs for regular worker threads,
        // the config values igor.minThreads / igor.maxThreads override this
        int64 minThreads = 1;
        int64 maxThreads = std::max<int64>(1, std::thread::hardware_concurrency() / 4);

        if (iConfig::getInstance().hasValue("igor.maxThreads"))
        {
            const iaString max = iConfig::getInstance().getValue("igor.maxThreads");

            if (max == "Max")
            {
                maxThreads = std::thread::hardware_concurrency();
            }
            else
            {
                maxThreads = iaString::toInt(max);
            }
        }

        if (iConfig::getInstance().hasValue("igor.minThreads"))
        {
            minThreads = iConfig::getInstance().getValueAsInt("igor.minThreads");
        }

        return std::max(minThreads, maxThreads);
    }

    iTaskManager::iTaskManager()
    {
        iTaskManager::_running = true;

        int32 numThreads = getThreadCountFromConfig();
        for (int i = 0; i < numThreads; ++i)
        {
            createThread();
        }

        if (numThreads != 0)
        {
            con_info("created " << numThreads << " non render context thread" << (numThreads > 1 ? "s" : ""));
        }
    }

    iTaskManager::~iTaskManager()
    {
        _mutexRegularThreads.lock();
        iTaskManager::_running = false;
        _mutexRegularThreads.unlock();

        _mutexRenderContextThreads.lock();
        for (auto &thread : _renderContextThreads)
        {
            thread.second._stopThread = true;
        }
        _mutexRenderContextThreads.unlock();

        flushIncomingTasks();

        // abort tasks that are already running so they finish quickly.
        // they must not be deleted here: finishTask() clears _isRunning before the worker
        // removes the task from the running list, so waiting on isRunning() could delete a
        // task the worker still uses. the workers retire their current task themselves,
        // so wait for them to join first and delete only what is left afterwards
        _mutexRenderContextTasks.lock();
        for (auto task : _renderContextTasksRunning)
        {
            task->abort();
        }
        _mutexRenderContextTasks.unlock();

        _mutexRegularTasks.lock();
        for (auto task : _regularTasksRunning)
        {
            task->abort();
        }
        _mutexRegularTasks.unlock();

        // stop and join all threads
        con_debug("waiting for " << _renderContextThreads.size() << " render context threads to join");

        // render context threads
        std::vector<iRenderContextThread *> renderContextThreads;
        _mutexRenderContextThreads.lock();
        for (auto &thread : _renderContextThreads)
        {
            thread.second._stopThread = true;
            renderContextThreads.push_back(thread.first);
        }
        _mutexRenderContextThreads.unlock();

        for (auto thread : renderContextThreads)
        {
            thread->join();
        }

        _mutexRenderContextThreads.lock();
        _renderContextThreads.clear();
        _mutexRenderContextThreads.unlock();

        for (auto thread : renderContextThreads)
        {
            delete thread;
        }

        con_debug("waiting for " << _regularThreads.size() << " regular threads to join");

        // and regular threads
        _mutexRegularThreads.lock();
        std::vector<iThread *> regularThreads = _regularThreads;
        _mutexRegularThreads.unlock();

        for (auto thread : regularThreads)
        {
            thread->join();
            delete thread;
        }

        _mutexRegularThreads.lock();
        _regularThreads.clear();
        _mutexRegularThreads.unlock();

        // no worker is running anymore, delete all tasks left
        flushIncomingTasks();

        _mutexRenderContextTasks.lock();
        for (auto task : _renderContextTasksQueued)
        {
            delete task;
        }
        _renderContextTasksQueued.clear();
        for (auto task : _renderContextTasksRunning)
        {
            delete task;
        }
        _renderContextTasksRunning.clear();
        _mutexRenderContextTasks.unlock();

        _mutexRegularTasks.lock();
        for (auto task : _regularTasksQueued)
        {
            delete task;
        }
        _regularTasksQueued.clear();
        for (auto task : _regularTasksRunning)
        {
            delete task;
        }
        _regularTasksRunning.clear();
        _mutexRegularTasks.unlock();

        con_debug("threading done");
    }

    void iTaskManager::abortTask(iTaskID taskID)
    {
        iTask *task = getTask(taskID);
        if (task != nullptr)
        {
            task->abort();
        }
    }

    bool iTaskManager::cancelQueuedTask(iTaskID taskID)
    {
        iTask *cancelled = nullptr;

        _mutexAllTasks.lock();
        auto iter = _allTasks.find(taskID);
        if (iter != _allTasks.end())
        {
            iTask *task = iter->second;

            _mutexIncomingTasks.lock();
            auto incomingIter = std::find(_tasksIncoming.begin(), _tasksIncoming.end(), task);
            if (incomingIter != _tasksIncoming.end())
            {
                _tasksIncoming.erase(incomingIter);
                cancelled = task;
            }
            _mutexIncomingTasks.unlock();

            if (cancelled == nullptr)
            {
                _mutexRegularTasks.lock();
                auto queuedIter = std::find(_regularTasksQueued.begin(), _regularTasksQueued.end(), task);
                if (queuedIter != _regularTasksQueued.end())
                {
                    _regularTasksQueued.erase(queuedIter);
                    cancelled = task;
                }
                _mutexRegularTasks.unlock();
            }

            if (cancelled == nullptr)
            {
                _mutexRenderContextTasks.lock();
                auto queuedIter = std::find(_renderContextTasksQueued.begin(), _renderContextTasksQueued.end(), task);
                if (queuedIter != _renderContextTasksQueued.end())
                {
                    _renderContextTasksQueued.erase(queuedIter);
                    cancelled = task;
                }
                _mutexRenderContextTasks.unlock();
            }

            if (cancelled != nullptr)
            {
                _allTasks.erase(iter);
            }
        }
        _mutexAllTasks.unlock();

        if (cancelled == nullptr)
        {
            return false;
        }

        delete cancelled;
        return true;
    }

    void iTaskManager::setTaskPriority(iTaskID taskID, uint32 priority)
    {
        _mutexAllTasks.lock();
        auto iter = _allTasks.find(taskID);
        if (iter != _allTasks.end())
        {
            if (iter->second->getPriority() != priority)
            {
                iter->second->setPriority(priority);
                _taskQueueOrderDirty = true;
            }
        }
        _mutexAllTasks.unlock();
    }

    uint32 iTaskManager::getRegularThreadCount() const
    {
        return static_cast<uint32>(_regularThreads.size());
    }

    uint32 iTaskManager::getRenderContextThreadCount() const
    {
        return static_cast<uint32>(_renderContextThreads.size());
    }

    uint32 iTaskManager::getQueuedRegularTaskCount() const
    {
        return static_cast<uint32>(_regularTasksQueued.size());
    }

    uint32 iTaskManager::getRunningRegularTaskCount() const
    {
        return static_cast<uint32>(_regularTasksRunning.size());
    }

    uint32 iTaskManager::getQueuedRenderContextTaskCount() const
    {
        return static_cast<uint32>(_renderContextTasksQueued.size());
    }

    uint32 iTaskManager::getRunningRenderContextTaskCount() const
    {
        return static_cast<uint32>(_renderContextTasksRunning.size());
    }

    bool iTaskManager::isRunning()
    {
        return _running;
    }

    static int64 getRenderContextThreadCountFromConfig()
    {
        int64 minThreads = 1;
        int64 maxThreads = std::thread::hardware_concurrency();

        if (iConfig::getInstance().hasValue("igor.maxRenderContextThreads"))
        {
            const iaString max = iConfig::getInstance().getValue("igor.maxRenderContextThreads");

            if (max != "Max")
            {
                maxThreads = iaString::toInt(max);
            }
        }

        if (iConfig::getInstance().hasValue("igor.minRenderContextThreads"))
        {
            minThreads = iConfig::getInstance().getValueAsInt("igor.minRenderContextThreads");
        }

        return std::max(minThreads, maxThreads);
    }

    void iTaskManager::createRenderContextThreads(iWindowPtr window)
    {
        int32 numThreads = getRenderContextThreadCountFromConfig();

        for (uint32 i = 0; i < numThreads; ++i)
        {
            createRenderContextThread(window);
        }

        if (numThreads != 0)
        {
            con_info("created " << numThreads << " render context thread" << (numThreads > 1 ? "s" : ""));
        }
    }

    bool iTaskManager::createRenderContextThread(iWindowPtr window)
    {
        iRenderContextThread *workerThread = new iRenderContextThread(window);
        if (workerThread->isValid())
        {
            _mutexRenderContextThreads.lock();
            _renderContextThreads[workerThread]._window = window;
            _mutexRenderContextThreads.unlock();

            workerThread->run(iThreadCallbackDelegate(this, &iTaskManager::workWithRenderContextTasks));
            return true;
        }
        else
        {
            delete workerThread;
            return false;
        }
    }

    void iTaskManager::createThread()
    {
        iThread *workerThread = new iThread();
        workerThread->run(iThreadCallbackDelegate(this, &iTaskManager::workWithRegularTasks));

        _mutexRegularThreads.lock();
        _regularThreads.push_back(workerThread);
        _mutexRegularThreads.unlock();
    }

    void iTaskManager::killRenderContextThreads(iWindowPtr window)
    {
        _mutexRenderContextTasks.lock();
        for (auto task : _renderContextTasksQueued)
        {
            delete task;
        }
        _renderContextTasksQueued.clear();

        // abort running render context tasks of this window so they finish quickly.
        // do not wait for or delete them here: finishTask() clears _isRunning before the
        // worker removes the task from the running list, so the worker may still use it
        for (auto task : _renderContextTasksRunning)
        {
            if (task->_window == window)
            {
                task->abort();
            }
        }
        _mutexRenderContextTasks.unlock();

        // remove render context threads
        std::vector<iRenderContextThread *> threads;
        _mutexRenderContextThreads.lock();
        for (auto &thread : _renderContextThreads)
        {
            if (thread.second._window == window)
            {
                thread.second._stopThread = true;
                threads.push_back(thread.first);
            }
        }
        _mutexRenderContextThreads.unlock();

        for (auto thread : threads)
        {
            thread->join();
        }

        _mutexRenderContextThreads.lock();
        for (auto thread : threads)
        {
            _renderContextThreads.erase(thread);
        }
        _mutexRenderContextThreads.unlock();

        for (auto thread : threads)
        {
            delete thread;
        }

        // the workers of this window are joined, delete their running tasks that are left
        std::vector<iTaskID> removeFromAllTasks;
        _mutexRenderContextTasks.lock();
        auto taskIter = _renderContextTasksRunning.begin();
        while (taskIter != _renderContextTasksRunning.end())
        {
            if ((*taskIter)->_window == window)
            {
                removeFromAllTasks.push_back((*taskIter)->getID());
                taskIter = _renderContextTasksRunning.erase(taskIter);
            }
            else
            {
                taskIter++;
            }
        }
        _mutexRenderContextTasks.unlock();

        // remove stopped tasks from all task list
        for (auto id : removeFromAllTasks)
        {
            iTask *task = nullptr;

            _mutexAllTasks.lock();
            auto iter = _allTasks.find(id);
            if (iter != _allTasks.end())
            {
                task = (*iter).second;
                _allTasks.erase(iter);
            }
            else
            {
                con_err("inconsistent data");
            }
            _mutexAllTasks.unlock();

            delete task;
            _tasksDone++;
            _taskFinished(id);
        }
    }

    void iTaskManager::workWithRenderContextTasks(iaThread *thread)
    {
        iTask *taskTodo = nullptr;
        ThreadContext *context = nullptr;

        // find the context we use in this thread
        _mutexRenderContextThreads.lock();
        auto threadIter = _renderContextThreads.begin();
        while (_renderContextThreads.end() != threadIter)
        {
            if ((*threadIter).first == thread)
            {
                context = &((*threadIter).second);
                break;
            }
            ++threadIter;
        }
        _mutexRenderContextThreads.unlock();

        while (iTaskManager::isRunning() && !context->_stopThread)
        {
            taskTodo = nullptr;

            flushIncomingTasks();

            _mutexRenderContextTasks.lock();
            if (_renderContextTasksQueued.size())
            {
                taskTodo = (*_renderContextTasksQueued.begin());
                _renderContextTasksQueued.pop_front();
                _renderContextTasksRunning.push_back(taskTodo);
            }
            _mutexRenderContextTasks.unlock();

            if (taskTodo)
            {
                taskTodo->setWorldID(static_cast<iThread *>(thread)->getWorld());
                taskTodo->run();
                taskTodo->finishTask();

                iTaskID idToDelete = iTask::INVALID_TASK_ID;

                _mutexRenderContextTasks.lock();
                std::list<iTask *>::iterator findIter = find(_renderContextTasksRunning.begin(), _renderContextTasksRunning.end(), taskTodo);
                if (findIter != _renderContextTasksRunning.end())
                {
                    _renderContextTasksRunning.erase(findIter);

                    if (taskTodo->isRepeating())
                    {
                        _renderContextTasksQueued.push_back(taskTodo);
                        _taskQueueOrderDirty = true;
                    }
                    else
                    {
                        idToDelete = taskTodo->getID();
                    }
                }
                _mutexRenderContextTasks.unlock();

                if (idToDelete != iTask::INVALID_TASK_ID)
                {
                    _mutexAllTasks.lock();
                    auto iter = _allTasks.find(idToDelete);
                    if (iter != _allTasks.end())
                    {
                        _allTasks.erase(iter);
                    }
                    else
                    {
                        con_err("inconsistent data");
                    }
                    _mutexAllTasks.unlock();

                    delete taskTodo;
                    _tasksDone++;
                    _taskFinished(idToDelete);
                }

                taskTodo = nullptr;
            }
            else
            {
                std::this_thread::yield();
            }
        }
    }

    uint64 iTaskManager::getTaskDoneCount() const
    {
        return _tasksDone;
    }

    void iTaskManager::workWithRegularTasks(iaThread *thread)
    {
        iTask *taskTodo = nullptr;

        while (iTaskManager::isRunning())
        {
            taskTodo = nullptr;

            flushIncomingTasks();

            _mutexRegularTasks.lock();
            if (_regularTasksQueued.size())
            {
                taskTodo = (*_regularTasksQueued.begin());
                _regularTasksQueued.pop_front();
                _regularTasksRunning.push_back(taskTodo);
            }
            _mutexRegularTasks.unlock();

            if (taskTodo != nullptr)
            {
                taskTodo->setWorldID(static_cast<iThread *>(thread)->getWorld());
                taskTodo->run();
                taskTodo->finishTask();

                iTaskID idToDelete = iTask::INVALID_TASK_ID;

                _mutexRegularTasks.lock();
                std::list<iTask *>::iterator findIter = find(_regularTasksRunning.begin(), _regularTasksRunning.end(), taskTodo);
                if (findIter != _regularTasksRunning.end())
                {
                    _regularTasksRunning.erase(findIter);

                    if (taskTodo->isRepeating())
                    {
                        _regularTasksQueued.push_back(taskTodo);
                        _taskQueueOrderDirty = true;
                    }
                    else
                    {
                        idToDelete = taskTodo->getID();
                    }
                }
                else
                {
                    con_err("inconsistent data");
                }
                _mutexRegularTasks.unlock();

                if (idToDelete != iTask::INVALID_TASK_ID)
                {
                    _mutexAllTasks.lock();
                    auto iter = _allTasks.find(idToDelete);
                    if (iter != _allTasks.end())
                    {
                        _allTasks.erase(iter);
                    }
                    else
                    {
                        con_err("inconsistent data");
                    }
                    _mutexAllTasks.unlock();

                    delete taskTodo;
                    _tasksDone++;
                    _taskFinished(idToDelete);
                }

                taskTodo = nullptr;
            }
            else
            {
                std::this_thread::yield();
            }
        }
    }

    void iTaskManager::flushIncomingTasks()
    {
        _mutexIncomingTasks.lock();
        std::list<iTask *> incoming = _tasksIncoming;
        _tasksIncoming.clear();
        _mutexIncomingTasks.unlock();

        _mutexRegularThreads.lock();
        const bool hasRegularThreads = !_regularThreads.empty();
        _mutexRegularThreads.unlock();

        bool sortRegularTasks = _taskQueueOrderDirty.exchange(false);
        bool sortRenderContextTasks = sortRegularTasks;

        for (auto incomingTask : incoming)
        {
            if (hasRegularThreads &&
                incomingTask->getContext() == iTaskContext::Default)
            {
                _mutexRegularTasks.lock();
                _regularTasksQueued.push_back(incomingTask);
                _mutexRegularTasks.unlock();
                sortRegularTasks = true;
            }
            else
            {
                _mutexRenderContextTasks.lock();
                _renderContextTasksQueued.push_back(incomingTask);
                _mutexRenderContextTasks.unlock();
                sortRenderContextTasks = true;
            }
        }

        if (sortRegularTasks)
        {
            _mutexRegularTasks.lock();
            _regularTasksQueued.sort([](const iTask *a, const iTask *b)
                                     { return a->_priority < b->_priority; });
            _mutexRegularTasks.unlock();
        }

        if (sortRenderContextTasks)
        {
            _mutexRenderContextTasks.lock();
            _renderContextTasksQueued.sort([](const iTask *a, const iTask *b)
                                           { return a->_priority < b->_priority; });
            _mutexRenderContextTasks.unlock();
        }
    }

    iTask *iTaskManager::getTask(iTaskID taskID)
    {
        iTask *result = nullptr;

        _mutexAllTasks.lock();
        auto iterTasks = _allTasks.find(taskID);
        if (iterTasks != _allTasks.end())
        {
            result = (*iterTasks).second;
        }
        _mutexAllTasks.unlock();

        return result;
    }

    iTaskID iTaskManager::addTask(iTask *task)
    {
        iTaskID result = iTask::INVALID_TASK_ID;
        con_assert(task != nullptr, "zero pointer");

        if (task != nullptr)
        {
            result = task->getID();
            bool alreadyInserted = false;

            _mutexAllTasks.lock();
            auto iter = _allTasks.find(task->getID());
            if (iter == _allTasks.end())
            {
                _allTasks[task->getID()] = task;
            }
            else
            {
                alreadyInserted = true;
            }
            _mutexAllTasks.unlock();

            if (alreadyInserted)
            {
                con_warn("task already managed by task manager (id:" << task->getID() << ")");
            }
            else
            {
                _mutexIncomingTasks.lock();
                _tasksIncoming.push_back(task);
                _mutexIncomingTasks.unlock();
                _taskQueueOrderDirty = true;
            }
        }
        else
        {
            con_err("can't add invalid task");
        }

        return result;
    }

    void iTaskManager::registerTaskFinishedDelegate(iTaskFinishedDelegate taskFinishedDelegate)
    {
        _taskFinished.add(taskFinishedDelegate);
    }

    void iTaskManager::unregisterTaskFinishedDelegate(iTaskFinishedDelegate taskFinishedDelegate)
    {
        _taskFinished.remove(taskFinishedDelegate);
    }
}; // namespace igor
