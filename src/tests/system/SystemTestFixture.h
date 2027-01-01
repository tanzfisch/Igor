// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#ifndef IGOR_SYSTEM_TEST_FIXTURE_H
#define IGOR_SYSTEM_TEST_FIXTURE_H

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/systems/iVoxelTerrainSystem.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/script/iScriptEngine.h>
#include <igor/system/iTimer.h>
#include <igor/threading/iTaskManager.h>

#include <chrono>
#include <functional>
#include <thread>
#include <type_traits>
#include <vector>

namespace
{
    /*! private access to engine internals for tests
    */
    template <typename Tag, typename Tag::type M>
    struct SystemTestAccess
    {
        friend typename Tag::type get(Tag)
        {
            return M;
        }
    };

    struct SceneFlushTag
    {
        typedef void (igor::iEntityScene::*type)();
        friend type get(SceneFlushTag);
    };

    template struct SystemTestAccess<SceneFlushTag, &igor::iEntityScene::flushQueues>;

    /*! headless fixture for system tests

    sets up the engine modules and an active scene with an octree, and drives the frame
    */
    struct SystemTestFixture
    {
        bool _started = false;
        bool _createdTimer = false;
        bool _createdConfig = false;
        bool _createdScript = false;
        bool _createdTasks = false;
        bool _createdModule = false;

        igor::iEntityScenePtr _scene = nullptr;

        struct DrivenSystem
        {
            igor::iEntitySystem *_system = nullptr;
            std::function<void(const igor::iEntitySceneUpdateContext &)> _update;
        };

        std::vector<DrivenSystem> _systems;

        SystemTestFixture() = default;
        SystemTestFixture(const SystemTestFixture &) = delete;
        SystemTestFixture &operator=(const SystemTestFixture &) = delete;

        /*! creates the engine modules and starts a scene

        \param sceneName name of the scene
        \param octreeSize size of the scene's octree
        */
        void start(const iaux::iaString &sceneName = "system_test", float64 octreeSize = igor::iEntityScene::DEFAULT_OCTREE_HALF_EDGE)
        {
            _started = true;

            _createdTimer = !igor::iTimer::isInstantiated();
            if (_createdTimer)
            {
                igor::iTimer::createInstance();
            }
            _createdConfig = !igor::iConfig::isInstantiated();
            if (_createdConfig)
            {
                igor::iConfig::createInstance();
            }
            igor::iConfig::getInstance().setValue("igor.minThreads", "2");
            igor::iConfig::getInstance().setValue("igor.maxThreads", "2");
            // worker threads register with the script engine, so it has to exist before the task manager
            _createdScript = !igor::iScriptEngine::isInstantiated();
            if (_createdScript)
            {
                igor::iScriptEngine::createInstance();
            }
            _createdTasks = !igor::iTaskManager::isInstantiated();
            if (_createdTasks)
            {
                igor::iTaskManager::createInstance();
            }
            _createdModule = !igor::iEntitySystemModule::isInstantiated();
            if (_createdModule)
            {
                igor::iEntitySystemModule::createInstance();
            }

            _scene = igor::iEntitySystemModule::getInstance().createScene(sceneName, igor::iEntitySceneID::getInvalid(), false);
            _scene->initializeOctree(igor::iAACubed(iaux::iaVector3d(0.0, 0.0, 0.0), octreeSize), 8, igor::iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
            igor::iEntitySystemModule::getInstance().activateScene(_scene);
        }

        /*! creates a system that frame() drives according to the system's stage

        the scene skips its own systems when there is no render engine, so the fixture drives separate instances.
        the fixture owns the created system

        \returns the created system
        */
        template <typename T>
        T *createSystem()
        {
            T *system = new T();
            DrivenSystem driven;
            driven._system = system;
            driven._update = [system](const igor::iEntitySceneUpdateContext &context)
            {
                if constexpr (std::is_same_v<T, igor::iVoxelTerrainSystem>)
                {
                    // the terrain system's own update only sees entities registered with the scene's system instance
                    system->updateScene(context);
                }
                else
                {
                    system->onUpdate(context);
                }
            };
            _systems.push_back(driven);
            return system;
        }

        /*! loads and removes components and entities queued by previous updates
        */
        void flush()
        {
            (_scene->*get(SceneFlushTag()))();
        }

        /*! runs one frame: System stage with component loading, then the Update stage

        \param sleep if true, waits 3 ms afterwards to give worker threads time
        */
        void frame(bool sleep = false)
        {
            // the System stage loads components of newly created entities; headless runs never advance the game
            // time, so the module update below skips it and the flush is done explicitly
            flush();
            igor::iEntitySceneUpdateContext sysCtx{iaTime::getNow(), igor::iEntitySystemStage::System, _scene, nullptr};
            igor::iEntitySceneUpdateContext updCtx{iaTime::getNow(), igor::iEntitySystemStage::Update, _scene, nullptr};
            igor::iEntitySystemModule::getInstance().onUpdate(true);

            for (auto &system : _systems)
            {
                if (system._system->getStage() == igor::iEntitySystemStage::System)
                {
                    system._update(sysCtx);
                }
            }

            for (auto &system : _systems)
            {
                if (system._system->getStage() == igor::iEntitySystemStage::Update)
                {
                    system._update(updCtx);
                }
            }

            if (sleep)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(3));
            }
        }

        /*! destroys the scene, the systems and the modules created by this fixture, in reverse order
        */
        void stop()
        {
            if (!_started)
            {
                return;
            }
            _started = false;

            igor::iEntitySystemModule::getInstance().destroyScene(_scene->getID());
            _scene = nullptr;

            for (auto it = _systems.rbegin(); it != _systems.rend(); ++it)
            {
                delete it->_system;
            }
            _systems.clear();

            if (_createdModule)
            {
                igor::iEntitySystemModule::destroyInstance();
            }
            if (_createdTasks)
            {
                igor::iTaskManager::destroyInstance();
            }
            if (_createdScript)
            {
                igor::iScriptEngine::destroyInstance();
            }
            if (_createdConfig)
            {
                igor::iConfig::destroyInstance();
            }
            if (_createdTimer)
            {
                igor::iTimer::destroyInstance();
            }
        }
    };
} // namespace

#endif // IGOR_SYSTEM_TEST_FIXTURE_H
