// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/components/iLODSwitchComponent.h>
#include <igor/entities/components/iLODTriggerComponent.h>
#include <igor/entities/components/iAudioSourceComponent.h>
#include <igor/entities/components/iAudioListenerComponent.h>
#include <igor/entities/systems/iTransformSystem.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/entities/systems/iLODSystem.h>
#include <igor/entities/systems/iAudioSystem.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>

#include <igor/system/iTimer.h>
#include <thread>
#include <chrono>

using namespace igor;

namespace
{
    struct iTestEnvGuard
    {
        bool _createdTimer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        iTestEnvGuard()
        {
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
                _createdResourceManager = true;
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }
        }

        ~iTestEnvGuard()
        {
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdResourceManager)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }
    };

    struct TestTimerTag
    {
        typedef iaTime igor::iTimer::*type;
        friend type getTestTimer(TestTimerTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TestTimerAccess
    {
        friend typename Tag::type getTestTimer(Tag)
        {
            return Member;
        }
    };

    template struct TestTimerAccess<TestTimerTag, &igor::iTimer::_gameTime>;

    struct TestRenderEngineTag
    {
        typedef iRenderEnginePtr igor::iEntityScene::*type;
        friend type getTestRenderEngine(TestRenderEngineTag);
    };

    template <typename Tag, typename Tag::type Member>
    struct TestRenderEngineAccess
    {
        friend typename Tag::type getTestRenderEngine(Tag)
        {
            return Member;
        }
    };

    template struct TestRenderEngineAccess<TestRenderEngineTag, &igor::iEntityScene::_renderEngine>;

    static void tickScene()
    {
        auto gameTime = getTestTimer(TestTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
        iEntitySystemModule::getInstance().onUpdate(true);
    }

}

IAUX_TEST(EnvironmentLODAudioTests, SkyBoxComponentDefaultsAndCopy)
{
    iSkyBoxComponent comp;
    IAUX_EXPECT_EQUAL(iSkyBoxComponent::getTypeName(), "igor_skybox_component");
    IAUX_EXPECT_EQUAL(iSkyBoxComponent::getDisplayName(), "Sky Box");
    IAUX_EXPECT_NEAR(comp.getBoxSize(), 100.0, 1e-6);
    IAUX_EXPECT_TRUE(comp.getTexture() == nullptr);

    comp.setBoxSize(500.0);
    IAUX_EXPECT_NEAR(comp.getBoxSize(), 500.0, 1e-6);

    iEntityComponentPtr instance = iSkyBoxComponent::createInstance();
    IAUX_EXPECT_TRUE(instance != nullptr);
    delete instance;
}

IAUX_TEST(EnvironmentLODAudioTests, LODSwitchSystemActivatesByDistance)
{
    iTestEnvGuard guard;
    iRenderEngine renderEngine;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("lod_test_scene");
    scene->*getTestRenderEngine(TestRenderEngineTag()) = &renderEngine;
    iEntitySystemModule::getInstance().activateScene(scene);
    scene->addSystem(iTransformSystem::getTypeName());
    scene->addSystem(iLODSystem::getTypeName());

    iEntityPtr trigger = scene->createEntity("trigger");
    auto triggerTransform = trigger->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    trigger->addComponent(new iLODTriggerComponent());

    iEntityPtr lodRoot = scene->createEntity("lod_root");
    lodRoot->addComponent(new iTransformComponent(iaVector3d(10.0, 0.0, 0.0)));
    auto lodSwitch = lodRoot->addComponent(new iLODSwitchComponent());

    iEntityPtr lodHigh = scene->createEntity("lod_high");
    lodHigh->setParent(lodRoot);
    iEntityPtr lodLow = scene->createEntity("lod_low");
    lodLow->setParent(lodRoot);

    lodSwitch->setThresholds(lodHigh, 0.0, 25.0);
    lodSwitch->setThresholds(lodLow, 20.0, 100.0);
    lodSwitch->addTrigger(trigger->getID());

    tickScene();
    tickScene();
    IAUX_EXPECT_TRUE(lodHigh->isActive());
    IAUX_EXPECT_FALSE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-12.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_TRUE(lodHigh->isActive());
    IAUX_EXPECT_TRUE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-50.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_FALSE(lodHigh->isActive());
    IAUX_EXPECT_TRUE(lodLow->isActive());

    triggerTransform->setPosition(iaVector3d(-150.0, 0.0, 0.0));
    tickScene();
    tickScene();
    IAUX_EXPECT_FALSE(lodHigh->isActive());
    IAUX_EXPECT_FALSE(lodLow->isActive());

    scene->*getTestRenderEngine(TestRenderEngineTag()) = nullptr;
    iEntitySystemModule::getInstance().destroyScene(scene);
}

IAUX_TEST(EnvironmentLODAudioTests, AudioComponentsDefaultsAndSettings)
{
    iAudioSourceComponent source;
    IAUX_EXPECT_EQUAL(iAudioSourceComponent::getTypeName(), "igor_audio_source_component");
    IAUX_EXPECT_EQUAL(iAudioSourceComponent::getDisplayName(), "Audio Source");
    IAUX_EXPECT_NEAR(source.getPitch(), 1.0f, 1e-6f);
    IAUX_EXPECT_NEAR(source.getGain(), 1.0f, 1e-6f);
    IAUX_EXPECT_FALSE(source.isLooped());

    source.setPitch(1.5f);
    source.setGain(0.5f);
    source.setLoop(true);
    IAUX_EXPECT_NEAR(source.getPitch(), 1.5f, 1e-6f);
    IAUX_EXPECT_NEAR(source.getGain(), 0.5f, 1e-6f);
    IAUX_EXPECT_TRUE(source.isLooped());

    iAudioListenerComponent listener;
    IAUX_EXPECT_EQUAL(iAudioListenerComponent::getTypeName(), "igor_audio_listener_component");
    IAUX_EXPECT_EQUAL(iAudioListenerComponent::getDisplayName(), "Audio Listener");
    IAUX_EXPECT_FALSE(listener.isActiveListener());
    listener.setActiveListener(true);
    IAUX_EXPECT_TRUE(listener.isActiveListener());
}

IAUX_TEST(EnvironmentLODAudioTests, PrefabRoundTripNewComponents)
{
    iTestEnvGuard guard;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("prefab_env_test");
    iEntityPtr sky = scene->createEntity("sky");
    auto skyComp = sky->addComponent(new iSkyBoxComponent());
    skyComp->setBoxSize(250.0);

    iEntityPtr lod = scene->createEntity("lod");
    lod->addComponent(new iTransformComponent());
    auto lodComp = lod->addComponent(new iLODSwitchComponent());
    iEntityPtr child = scene->createEntity("lod_child");
    child->setParent(lod);
    lodComp->setThresholds(child, 5.0, 75.0);

    iEntityPtr trig = scene->createEntity("trig");
    trig->addComponent(new iTransformComponent());
    trig->addComponent(new iLODTriggerComponent());
    lodComp->addTrigger(trig->getID());

    iEntityPtr src = scene->createEntity("audio_src");
    src->addComponent(new iTransformComponent());
    auto srcComp = src->addComponent(new iAudioSourceComponent());
    srcComp->setPitch(1.25f);
    srcComp->setGain(0.75f);
    srcComp->setLoop(true);

    iEntityPtr lst = scene->createEntity("audio_lst");
    lst->addComponent(new iTransformComponent());
    auto lstComp = lst->addComponent(new iAudioListenerComponent());
    lstComp->setActiveListener(true);

    const iaString tmpPath("/tmp/igor_test_env_lod_audio.prefab");
    iParameters saveParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_ENTITY_SCENE_ID, scene->getID()}});
    iPrefabPtr savePrefab = iResourceManager::getInstance().loadResource<iPrefab>(saveParams);
    IAUX_EXPECT_TRUE(iPrefabIO::write(tmpPath, savePrefab));

    const iEntityID skyID = sky->getID();
    const iEntityID srcID = src->getID();
    const iEntityID lstID = lst->getID();
    const iEntityID lodID = lod->getID();
    iEntitySystemModule::getInstance().destroyScene(scene);

    iParameters loadParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_PREFAB},
                            {IGOR_RESOURCE_PARAM_GENERATE, true}});
    iPrefabPtr loadPrefab = iResourceManager::getInstance().loadResource<iPrefab>(loadParams);
    IAUX_EXPECT_TRUE(iPrefabIO::read(tmpPath, loadPrefab));

    iEntityScenePtr loadedScene = iEntitySystemModule::getInstance().getScene(loadPrefab->getSceneID());
    IAUX_EXPECT_TRUE(loadedScene != nullptr);

    auto loadedSky = loadedScene->getEntity(skyID);
    IAUX_EXPECT_TRUE(loadedSky != nullptr);
    IAUX_EXPECT_NEAR(loadedSky->getComponent<iSkyBoxComponent>()->getBoxSize(), 250.0, 1e-6);

    auto loadedSrc = loadedScene->getEntity(srcID);
    IAUX_EXPECT_TRUE(loadedSrc != nullptr);
    auto loadedSrcComp = loadedSrc->getComponent<iAudioSourceComponent>();
    IAUX_EXPECT_NEAR(loadedSrcComp->getPitch(), 1.25f, 1e-5f);
    IAUX_EXPECT_NEAR(loadedSrcComp->getGain(), 0.75f, 1e-5f);
    IAUX_EXPECT_TRUE(loadedSrcComp->isLooped());

    auto loadedLst = loadedScene->getEntity(lstID);
    IAUX_EXPECT_TRUE(loadedLst != nullptr);
    IAUX_EXPECT_TRUE(loadedLst->getComponent<iAudioListenerComponent>()->isActiveListener());

    auto loadedLod = loadedScene->getEntity(lodID);
    IAUX_EXPECT_TRUE(loadedLod != nullptr);
    auto loadedLodComp = loadedLod->getComponent<iLODSwitchComponent>();
    IAUX_EXPECT_EQUAL(loadedLodComp->getThresholds().size(), 1u);
    IAUX_EXPECT_EQUAL(loadedLodComp->getTriggers().size(), 1u);

    iEntitySystemModule::getInstance().destroyScene(loadedScene);
}

#if defined(__linux__) && __has_include(<EGL/egl.h>)
#define VIEW_TEST_EGL
#include <dlfcn.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "../../../vendor/Glad/include/glad/glad.h"
#endif

#include <igor/renderer/iRenderer.h>
#include <igor/renderer/iView.h>
#include <igor/entities/components/iCameraComponent.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/entities/systems/iCameraSystem.h>
#include <igor/entities/systems/iLightSystem.h>
#include <igor/entities/systems/iMeshRenderSystem.h>
#include <igor/resources/mesh/iMeshBuilder.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/shader/iShader.h>
#include <filesystem>

namespace
{
    template <typename Tag, typename Tag::type M>
    struct ViewTestAccess
    {
        friend typename Tag::type getViewTestAccess(Tag)
        {
            return M;
        }
    };

    struct ViewTestOnRenderTag
    {
        typedef void (igor::iView::*type)();
        friend type getViewTestAccess(ViewTestOnRenderTag);
    };

    template struct ViewTestAccess<ViewTestOnRenderTag, &igor::iView::onRender>;

    struct ViewTestUpdateWindowRectTag
    {
        typedef void (igor::iView::*type)(const iaRectanglei &);
        friend type getViewTestAccess(ViewTestUpdateWindowRectTag);
    };

    template struct ViewTestAccess<ViewTestUpdateWindowRectTag, &igor::iView::updateWindowRect>;

    struct ViewTestFlushQueuesTag
    {
        typedef void (igor::iEntityScene::*type)();
        friend type getViewTestAccess(ViewTestFlushQueuesTag);
    };

    template struct ViewTestAccess<ViewTestFlushQueuesTag, &igor::iEntityScene::flushQueues>;

#ifdef VIEW_TEST_EGL
    __eglMustCastToProperFunctionPointerType (*viewTestGetProc)(const char *) = nullptr;

    void *viewTestLoadGL(const char *name)
    {
        return reinterpret_cast<void *>(viewTestGetProc(name));
    }

    struct ViewTestGPU
    {
        void *_library = nullptr;
        EGLDisplay _display = EGL_NO_DISPLAY;
        EGLContext _context = EGL_NO_CONTEXT;
        bool _available = false;
        GLuint _framebuffer = 0;
        GLuint _colorBuffer = 0;
        GLuint _depthBuffer = 0;

        EGLBoolean (*_terminate)(EGLDisplay) = nullptr;
        EGLBoolean (*_makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
        EGLBoolean (*_destroyContext)(EGLDisplay, EGLContext) = nullptr;

        template <typename T>
        T symbol(const char *name)
        {
            return reinterpret_cast<T>(dlsym(_library, name));
        }

        ViewTestGPU()
        {
            _library = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
            if (_library == nullptr)
            {
                return;
            }

            viewTestGetProc = symbol<decltype(viewTestGetProc)>("eglGetProcAddress");
            auto initialize = symbol<decltype(&eglInitialize)>("eglInitialize");
            auto bindAPI = symbol<decltype(&eglBindAPI)>("eglBindAPI");
            auto chooseConfig = symbol<decltype(&eglChooseConfig)>("eglChooseConfig");
            auto createContext = symbol<decltype(&eglCreateContext)>("eglCreateContext");
            _terminate = symbol<decltype(&eglTerminate)>("eglTerminate");
            _makeCurrent = symbol<decltype(&eglMakeCurrent)>("eglMakeCurrent");
            _destroyContext = symbol<decltype(&eglDestroyContext)>("eglDestroyContext");

            if (viewTestGetProc == nullptr || initialize == nullptr || bindAPI == nullptr ||
                chooseConfig == nullptr || createContext == nullptr || _terminate == nullptr ||
                _makeCurrent == nullptr || _destroyContext == nullptr)
            {
                return;
            }

            auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(viewTestGetProc("eglGetPlatformDisplayEXT"));
            if (getDisplay == nullptr)
            {
                return;
            }

            _display = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr);
            if (_display == EGL_NO_DISPLAY || !initialize(_display, nullptr, nullptr))
            {
                _display = EGL_NO_DISPLAY;
                return;
            }

            EGLConfig config = nullptr;
            EGLint count = 0;
            const EGLint attributes[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_NONE};
            const EGLint contextAttributes[] = {EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_NONE};
            if (!bindAPI(EGL_OPENGL_API) || !chooseConfig(_display, attributes, &config, 1, &count) || count == 0)
            {
                return;
            }

            _context = createContext(_display, config, EGL_NO_CONTEXT, contextAttributes);
            if (_context == EGL_NO_CONTEXT || !_makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, _context) || !gladLoadGLLoader(viewTestLoadGL))
            {
                return;
            }

            glGenFramebuffers(1, &_framebuffer);
            glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
            glGenTextures(1, &_colorBuffer);
            glBindTexture(GL_TEXTURE_2D, _colorBuffer);
            glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 64, 64);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, _colorBuffer, 0);
            glGenTextures(1, &_depthBuffer);
            glBindTexture(GL_TEXTURE_2D, _depthBuffer);
            glTexStorage2D(GL_TEXTURE_2D, 1, GL_DEPTH_COMPONENT24, 64, 64);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, _depthBuffer, 0);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            {
                return;
            }

            std::filesystem::path dataDir = std::filesystem::canonical("/proc/self/exe").parent_path();
            while (!dataDir.empty() && !std::filesystem::exists(dataDir / "data" / "igor_resource_dictionary.json"))
            {
                if (dataDir == dataDir.parent_path())
                {
                    dataDir.clear();
                    break;
                }
                dataDir = dataDir.parent_path();
            }
            iResourceManager::getInstance().addSearchPath(iaString((dataDir / "data").string().c_str()));
            iResourceManager::getInstance().loadResourceDictionary("igor_resource_dictionary.json");

            _available = true;
            iRenderer::setGPUResourcesEnabled(true);
        }

        ~ViewTestGPU()
        {
            if (_available)
            {
                iRenderer::setGPUResourcesEnabled(false);
            }
            if (_framebuffer != 0)
            {
                glDeleteFramebuffers(1, &_framebuffer);
                glDeleteTextures(1, &_colorBuffer);
                glDeleteTextures(1, &_depthBuffer);
            }
            if (_display != EGL_NO_DISPLAY)
            {
                _makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
                if (_context != EGL_NO_CONTEXT)
                {
                    _destroyContext(_display, _context);
                }
                _terminate(_display);
            }
        }

        iaColor4c readCenterPixel()
        {
            uint8 pixel[4] = {0, 0, 0, 0};
            glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
            glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            return iaColor4c(pixel[0], pixel[1], pixel[2], pixel[3]);
        }
    };

    iEntityScenePtr createViewTestScene(const iaString &name)
    {
        iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene(name, iEntitySceneID::getInvalid(), true);
        iEntityPtr camera = scene->createEntity("camera");
        camera->setParent(scene->getRootEntity());
        camera->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 30.0)));
        camera->addComponent(new iCameraComponent());
        (scene->*getViewTestAccess(ViewTestFlushQueuesTag()))();
        return scene;
    }

    void renderViewTestFrame(iView &view, iEntityScenePtr scene)
    {
        view.setScene(scene);
        iEntitySystemModule::getInstance().activateScene(scene);
        auto gameTime = getTestTimer(TestTimerTag());
        iTimer::getInstance().*gameTime += iaTime::fromSeconds(1.0 / 30.0);
        iEntitySystemModule::getInstance().onUpdate(true);
        (view.*getViewTestAccess(ViewTestUpdateWindowRectTag()))(iaRectanglei(0, 0, 64, 64));
        (view.*getViewTestAccess(ViewTestOnRenderTag()))();
        glFinish();
    }
#endif
}

#ifdef VIEW_TEST_EGL
IAUX_TEST(EnvironmentLODAudioTests, SkyBoxSurvivesCameraClear)
{
    iTestEnvGuard guard;
    ViewTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen OpenGL context is not available" << endl;
        return;
    }
    if (!iRenderer::isInstantiated())
    {
        iRenderer::createInstance();
    }

    iParameters textureParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                               {IGOR_RESOURCE_PARAM_GENERATE, true},
                               {IGOR_RESOURCE_PARAM_TEXTURE_WIDTH, 16},
                               {IGOR_RESOURCE_PARAM_TEXTURE_HEIGHT, 16},
                               {IGOR_RESOURCE_PARAM_PRIMARY_COLOR, iaColor4f(0.0f, 1.0f, 0.0f, 1.0f)},
                               {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal}});
    iTexturePtr skyTexture = iResourceManager::getInstance().loadResource<iTexture>(textureParams);
    IAUX_EXPECT_TRUE(skyTexture != nullptr && skyTexture->isValid());

    iEntityScenePtr scene = createViewTestScene("skybox_clear_test");
    iEntityPtr sky = scene->createEntity("sky");
    sky->setParent(scene->getRootEntity());
    sky->addComponent(new iSkyBoxComponent(skyTexture, 100.0));
    (scene->*getViewTestAccess(ViewTestFlushQueuesTag()))();

    iView view;
    renderViewTestFrame(view, scene);
    const iaColor4c pixel = gpu.readCenterPixel();

    IAUX_EXPECT_TRUE(pixel._g > 200);
    IAUX_EXPECT_TRUE(pixel._r < 50);
    IAUX_EXPECT_TRUE(pixel._b < 50);

    iEntitySystemModule::getInstance().destroyScene(scene->getID());
}
#endif

IAUX_TEST(EnvironmentLODAudioTests, LightSystemRunsBeforeMeshesAreDrawn)
{
    iLightSystem lightSystem;
    IAUX_EXPECT_TRUE(lightSystem.getStage() == iEntitySystemStage::PreRender);
    IAUX_EXPECT_TRUE(lightSystem.getStage() != iEntitySystemStage::Render);
}
