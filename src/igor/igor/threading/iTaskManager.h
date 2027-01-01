//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef __IGOR_TASKMANAGER__
#define __IGOR_TASKMANAGER__

#include <igor/iDefines.h>
#include <igor/threading/iThread.h>
#include <igor/resources/module/iModule.h>
#include <igor/threading/tasks/iTask.h>

#include <iaux/system/iaEvent.h>
using namespace iaux;

#include <atomic>
#include <list>
#include <map>
#include <vector>

namespace igor
{

    class iRenderContextThread;
    class iThread;
    class iWindow;

    /*! event triggered when task was finished
    */
    IGOR_EVENT_DEFINITION(iTaskFinished, iTaskID);

    /*! manages tasks to be done in parallel

    \todo there should be IDs for tasks so we can sefely kill tasks later by ID
    */
    class IGOR_API iTaskManager : public iModule<iTaskManager>
    {

        friend class iModule<iTaskManager>;
        friend class iWindow;

        /*! some extra data we give the render context threads with

        \todo can this be moved to iRenderContextThread?
        */
        struct ThreadContext
        {
        public:
            /*! window connected to render context
            */
            iWindowPtr _window = nullptr;

            /*! flag to control the render context thread
            */
            std::atomic<bool> _stopThread{false};
        };

    public:
        /*! adds a task to be processed

        !!! ATTENTION task get's consumed and later deleted by task manager

        \param task the task to be added
        \returns the task's id
        */
        iTaskID addTask(iTask *task);

        /*! \returns task by id

        \param taskID the task ID to search for
        */
        iTask *getTask(iTaskID taskID);

        /*! aborts a task by id

        \param taskID the task id to abort
        */
        void abortTask(iTaskID taskID);

        /*! removes a task that has not started yet from the task queues and deletes it

        a task that is already running, already finished or unknown is left unchanged.
        the task finished event is not raised for a cancelled task

        \param taskID the task id to cancel
        \returns true if the task was queued and has been removed and deleted, false otherwise
        */
        bool cancelQueuedTask(iTaskID taskID);

        /*! changes the priority of a task that is still managed by the task manager

        the new priority is used the next time the task queues are sorted

        \param taskID the task id
        \param priority new priority, zero is highest
        */
        void setTaskPriority(iTaskID taskID, uint32 priority);

        /*! \returns regular thread count
        */
        uint32 getRegularThreadCount() const;

        /*! \returns render context thread count
        */
        uint32 getRenderContextThreadCount() const;

        /*! \returns tasks in queue count
        */
        uint32 getQueuedRegularTaskCount() const;

        /*! \returns running tasks count
        */
        uint32 getRunningRegularTaskCount() const;

        /*! \returns render context tasks in queue count
        */
        uint32 getQueuedRenderContextTaskCount() const;

        /*! \returns running render context tasks count
        */
        uint32 getRunningRenderContextTaskCount() const;

        /*! \returns true if the task manager is running
        */
        static bool isRunning();

        /*! \returns how many tasks where done since program start 
        */
        uint64 getTaskDoneCount() const;

        /*! registers delegate to task finished event

        \param taskFinishedDelegate the delegate to register
        */
        void registerTaskFinishedDelegate(iTaskFinishedDelegate taskFinishedDelegate);

        /*! unregisters delegate from task finished event

        \param taskFinishedDelegate the delegate to unregister
        */
        void unregisterTaskFinishedDelegate(iTaskFinishedDelegate taskFinishedDelegate);

    private:
        /*! counts how many tasks where done
        */
        std::atomic<uint64> _tasksDone{0};

        /*! task finished event
        */
        iTaskFinishedEvent _taskFinished;

        /*! if true the task manager is running
        */
        static std::atomic<bool> _running;

        /*! incoming tasks
        */
        std::list<iTask *> _tasksIncoming;

        /*! true when a task priority changed and the queued tasks have to be sorted again
        */
        std::atomic<bool> _taskQueueOrderDirty{false};

        /*! mutex for incoming tasks
        */
        iaMutex _mutexIncomingTasks;

        /*! list of all tasks
        */
        std::map<iTaskID, iTask *> _allTasks;

        /*! mutex for all tasks list
        */
        iaMutex _mutexAllTasks;

        /*! list of regular threads
        */
        std::vector<iThread *> _regularThreads;

        /*! mutex for regular threads
        */
        iaMutex _mutexRegularThreads;

        /*! list of render context threads

        \todo check if we realy need the extra data. because the thread it self has that data too
        */
        std::map<iRenderContextThread *, ThreadContext> _renderContextThreads;

        /*! mutex for render context threads
        */
        iaMutex _mutexRenderContextThreads;

        /*! list of queued tasks
        */
        std::list<iTask *> _regularTasksQueued;

        /*! list of running tasks
        */
        std::list<iTask *> _regularTasksRunning;

        /*! mutex for regular tasks
        */
        iaMutex _mutexRegularTasks;

        /*! list of queued tasks that need render context
        */
        std::list<iTask *> _renderContextTasksQueued;

        /*! list of running tasks that need render context
        */
        std::list<iTask *> _renderContextTasksRunning;

        /*! mutex for render context tasks
        */
        iaMutex _mutexRenderContextTasks;

        /*! the method a regular thread is launched with

        \param thread the thread this method is launched with
        */
        void workWithRegularTasks(iaThread *thread);

        /*! the method a thread with render context is launched with

        \param thread the thread this method is launched with
        */
        void workWithRenderContextTasks(iaThread *thread);

        /*! creates a number of render context threads for a specified window

        \param window the window the render contexts are connected with
        */
        void createRenderContextThreads(iWindowPtr window);

        /*! creates a render context thread

        \param window the window this render context is connected to
        \returns true if success
        */
        bool createRenderContextThread(iWindowPtr window);

        /*! kills all render context tasks and threads that are associated with a specified window

        signals the window's threads to stop and waits for them without holding the thread list mutex

        \param window the window these tasks and threads are associated with 
        */
        void killRenderContextThreads(iWindowPtr window);

        /*! creates a regular thread
        */
        void createThread();

        /*! flush incoming tasks queue to task list
		*/
        void flushIncomingTasks();

        /*! creates some regular threads and starts them
        */
        iTaskManager();

        /*! stops all threads and cleans up

        signals all worker threads to stop, waits for them without holding the thread list mutexes
        and deletes all remaining tasks, including tasks added while the workers were stopping
        */
        virtual ~iTaskManager();
    };

}; // namespace igor

#endif // __IGOR_TASKMANAGER__
