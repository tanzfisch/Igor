#include <iaux/test/iaTest.h>
#include <igor/terrain/iVoxelTerrainPreview.h>
#include <igor/resources/iResourceDictionary.h>

using namespace igor;

IAUX_TEST(VoxelTerrainPreviewTests, ImageHasRequestedDimensionsAndIsDeterministic)
{
    iVoxelTerrainPreviewSettings preview;
    preview._width = 200;
    preview._height = 160;

    const auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::RollingHills);
    const iVoxelTerrainPreviewImage a = iVoxelTerrainPreview::render(settings, preview);
    const iVoxelTerrainPreviewImage b = iVoxelTerrainPreview::render(settings, preview);

    IAUX_EXPECT_EQUAL(a._width, 200u);
    IAUX_EXPECT_EQUAL(a._height, 160u);
    IAUX_EXPECT_EQUAL(a._rgba.size(), static_cast<size_t>(200 * 160 * 4));
    IAUX_EXPECT_TRUE(a._rgba == b._rgba);

    bool opaque = false;
    for (size_t i = 3; i < a._rgba.size(); i += 4)
    {
        if (a._rgba[i] == 255)
        {
            opaque = true;
            break;
        }
    }
    IAUX_EXPECT_TRUE(opaque);
}

IAUX_TEST(VoxelTerrainPreviewTests, WaterTintBelowSeaLevel)
{
    auto countDifferent = [](const iVoxelTerrainPreviewImage &a, const iVoxelTerrainPreviewImage &b)
    {
        size_t count = 0;
        for (size_t i = 0; i + 3 < a._rgba.size() && i + 3 < b._rgba.size(); i += 4)
        {
            if (a._rgba[i] != b._rgba[i] || a._rgba[i + 1] != b._rgba[i + 1] || a._rgba[i + 2] != b._rgba[i + 2])
            {
                count++;
            }
        }
        return count;
    };

    auto countBlueDominant = [](const iVoxelTerrainPreviewImage &image)
    {
        size_t count = 0;
        for (size_t i = 0; i + 3 < image._rgba.size(); i += 4)
        {
            if (image._rgba[i + 3] == 255 && image._rgba[i + 2] > image._rgba[i] + 30 && image._rgba[i + 2] > image._rgba[i + 1])
            {
                count++;
            }
        }
        return count;
    };

    const auto islands = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::KarstIslands);
    iVoxelTerrainPreviewSettings withWater;
    iVoxelTerrainPreviewSettings withoutWater;
    withoutWater._showWater = false;

    const iVoxelTerrainPreviewImage wet = iVoxelTerrainPreview::render(islands, withWater);
    const iVoxelTerrainPreviewImage dry = iVoxelTerrainPreview::render(islands, withoutWater);
    IAUX_EXPECT_TRUE(countDifferent(wet, dry) > 1000);
    IAUX_EXPECT_TRUE(countBlueDominant(wet) > countBlueDominant(dry));

    const auto hills = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::RollingHills);
    const iVoxelTerrainPreviewImage hillsWet = iVoxelTerrainPreview::render(hills, withWater);
    const iVoxelTerrainPreviewImage hillsDry = iVoxelTerrainPreview::render(hills, withoutWater);
    IAUX_EXPECT_EQUAL(countDifferent(hillsWet, hillsDry), static_cast<size_t>(0));
}

IAUX_TEST(VoxelTerrainPreviewTests, DensityModeShowsOverhangsAndIsDeterministic)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::CavernousCliffs);
    iVoxelTerrainPreviewSettings preview;
    preview._width = 96;
    preview._height = 96;
    preview._mode = iVoxelTerrainPreviewMode::Heightfield;
    const iVoxelTerrainPreviewImage heightfield = iVoxelTerrainPreview::render(settings, preview);

    preview._mode = iVoxelTerrainPreviewMode::Density3D;
    const iVoxelTerrainPreviewImage density = iVoxelTerrainPreview::render(settings, preview);
    const iVoxelTerrainPreviewImage densityAgain = iVoxelTerrainPreview::render(settings, preview);

    size_t different = 0;
    for (size_t i = 0; i + 3 < heightfield._rgba.size(); i += 4)
    {
        if (heightfield._rgba[i] != density._rgba[i] ||
            heightfield._rgba[i + 1] != density._rgba[i + 1] ||
            heightfield._rgba[i + 2] != density._rgba[i + 2] ||
            heightfield._rgba[i + 3] != density._rgba[i + 3])
        {
            different++;
        }
    }

    IAUX_EXPECT_TRUE(different > 100);
    IAUX_EXPECT_TRUE(density._rgba == densityAgain._rgba);

    preview._mode = iVoxelTerrainPreviewMode::Auto;
    const iVoxelTerrainPreviewImage automatic = iVoxelTerrainPreview::render(settings, preview);
    IAUX_EXPECT_TRUE(automatic._rgba == density._rgba);
}

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/project/iProject.h>
#include <igor/resources/script/iScriptEngine.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iTimer.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/events/iEventMouse.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <mutex>
#include <set>
#include <thread>

#if defined(__linux__) && __has_include(<EGL/egl.h>)
#define TERRAIN_EDITOR_TEST_EGL
#include <dlfcn.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "../../../vendor/Glad/include/glad/glad.h"
#endif

#include "../../tools/mica/src/voxel_terrain_editor/VoxelTerrainEditor.cpp"

using namespace igor;

namespace
{
    template <typename Tag, typename Tag::type Member>
    struct TerrainEditorTestAccess
    {
        friend typename Tag::type getTerrainEditorTestAccess(Tag)
        {
            return Member;
        }
    };

    struct TerrainEditorTestContent
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getTerrainEditorTestAccess(TerrainEditorTestContent);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestContent, &iWidgetManager::traverseContentSize>;

    struct TerrainEditorTestAlign
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getTerrainEditorTestAccess(TerrainEditorTestAlign);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestAlign, &iWidgetManager::traverseAlignment>;

    struct TerrainEditorTestDelete
    {
        typedef void (iWidgetManager::*type)();
        friend type getTerrainEditorTestAccess(TerrainEditorTestDelete);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestDelete, &iWidgetManager::flushDeleteQueue>;

    struct TerrainEditorTestSceneFlush
    {
        typedef void (iEntityScene::*type)();
        friend type getTerrainEditorTestAccess(TerrainEditorTestSceneFlush);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestSceneFlush, &iEntityScene::flushQueues>;

    struct TerrainEditorTestTimer
    {
        typedef void (iTimer::*type)();
        friend type getTerrainEditorTestAccess(TerrainEditorTestTimer);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestTimer, &iTimer::nextFrame>;

    struct TerrainEditorTestDraw
    {
        typedef void (iWidget::*type)();
        friend type getTerrainEditorTestAccess(TerrainEditorTestDraw);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestDraw, &iWidget::draw>;

    class TerrainEditorTestTheme : public iWidgetTheme
    {
    public:

        iTextureFontPtr _font;
        std::vector<iWidgetPtr> _drawnPictures;

        void draw(iWidgetPicturePtr widget) override
        {
            _drawnPictures.push_back(widget);
        }

        void draw(iWidgetSpacerPtr widget) override
        {
        }

        void draw(iWidgetTabsPtr widget) override
        {
        }

        void draw(iWidgetButtonPtr widget) override
        {
        }

        void draw(iWidgetLabelPtr widget) override
        {
        }

        void draw(iWidgetCheckBoxPtr widget) override
        {
        }

        void draw(iWidgetTextEditPtr widget) override
        {
        }

        void draw(iDialogPtr dialog) override
        {
        }

        void draw(iWidgetColorPtr widget) override
        {
        }

        void draw(iWidgetGroupBoxPtr widget) override
        {
        }

        void draw(iWidgetLineTextEditPtr widget) override
        {
        }

        void draw(iWidgetNumberChooserPtr widget) override
        {
        }

        void draw(iWidgetSelectBoxPtr widget) override
        {
        }

        void draw(iWidgetSliderPtr widget) override
        {
        }

        void drawSelection(const iaRectanglef &rect) override
        {
        }

        void drawDrag(const iaVector2f &pos, const iDrag &drag) override
        {
        }

        float32 getDialogTitleHeight() const override
        {
            return 0;
        }

        float32 getDialogFrameWidth() const override
        {
            return 0;
        }

        float32 getFontSize() const override
        {
            return 14.0f * iWidget::getScale();
        }

        iTextureFontPtr getFont() const override
        {
            return _font;
        }

        void drawTooltip(const iaVector2f &pos, const iaString &text) override
        {
        }

        void drawGridCell(const iaRectanglef &rect, iWidgetState state) override
        {
        }

        void drawGridHighlight(const iaRectanglef &rect) override
        {
        }

        void drawGridSelection(const iaRectanglef &rect) override
        {
        }

        void drawGraphFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawGraphGridlines(const iaRectanglef &rect, float32 lineWidth, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraphLabels(const iaRectanglef &rect, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraph(const iaRectanglef &rect, const iaColor4f &lineColor, const iaColor4f &pointColor, float32 lineWidth, float32 pointSize, const std::vector<iaVector2f> &points) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaString &text, iHorizontalAlignment align, iVerticalAlignment valign, iTexturePtr texture, iTexturePtr icon, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaColor4f &color, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawGradient(const iaRectanglef &rect, const iaKeyFrameGraphColor4f &gradient) override
        {
        }

        void drawBackgroundFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawPicture(const iaRectanglef &rect, iTexturePtr texture, iWidgetState state, bool active) override
        {
        }

        void drawText(const iaRectanglef &rect, const iaString &text, int32 textwidth) override
        {
        }

        void drawShadowRect(const iaRectanglef &rect) override
        {
        }
    };


    struct TerrainEditorTestScale
    {
        typedef float32 *type;
        friend type getTerrainEditorTestAccess(TerrainEditorTestScale);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestScale, &iWidget::s_scale>;

    std::filesystem::path findTerrainEditorFont()
    {
        std::filesystem::path dir = std::filesystem::canonical("/proc/self/exe").parent_path();
        while (!dir.empty())
        {
            const auto font = dir / "data" / "textures" / "StandardFont.png";
            if (std::filesystem::exists(font))
            {
                return font;
            }
            if (dir == dir.parent_path())
            {
                break;
            }
            dir = dir.parent_path();
        }
        return {};
    }

    void collectTerrainEditorWidgets(iWidgetPtr widget, iWidgetType type, std::vector<iWidgetPtr> &result)
    {
        if (widget->getWidgetType() == type)
        {
            result.push_back(widget);
        }
        for (const auto child : widget->getChildren())
        {
            collectTerrainEditorWidgets(child, type, result);
        }
    }

#ifdef TERRAIN_EDITOR_TEST_EGL
    __eglMustCastToProperFunctionPointerType (*terrainEditorGetProc)(const char *) = nullptr;

    void *terrainEditorLoadGL(const char *name)
    {
        return reinterpret_cast<void *>(terrainEditorGetProc(name));
    }

    /*! offscreen display context and a shared worker context for uploading textures
     */
    struct TerrainEditorTestGPU
    {
        void *_library = nullptr;
        EGLDisplay _display = EGL_NO_DISPLAY;
        EGLContext _main = EGL_NO_CONTEXT;
        EGLContext _worker = EGL_NO_CONTEXT;
        bool _available = false;

        EGLBoolean (*_terminate)(EGLDisplay) = nullptr;
        EGLBoolean (*_makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
        EGLBoolean (*_destroyContext)(EGLDisplay, EGLContext) = nullptr;

        std::thread _thread;
        std::mutex _mutex;
        std::condition_variable _condition;
        std::function<void()> _job;
        bool _stop = false;

        template <typename T>
        T symbol(const char *name)
        {
            return reinterpret_cast<T>(dlsym(_library, name));
        }

        TerrainEditorTestGPU()
        {
            _library = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
            if (_library == nullptr)
            {
                return;
            }

            terrainEditorGetProc = symbol<decltype(terrainEditorGetProc)>("eglGetProcAddress");
            auto initialize = symbol<decltype(&eglInitialize)>("eglInitialize");
            auto bindAPI = symbol<decltype(&eglBindAPI)>("eglBindAPI");
            auto chooseConfig = symbol<decltype(&eglChooseConfig)>("eglChooseConfig");
            auto createContext = symbol<decltype(&eglCreateContext)>("eglCreateContext");
            _terminate = symbol<decltype(&eglTerminate)>("eglTerminate");
            _makeCurrent = symbol<decltype(&eglMakeCurrent)>("eglMakeCurrent");
            _destroyContext = symbol<decltype(&eglDestroyContext)>("eglDestroyContext");

            if (terrainEditorGetProc == nullptr || initialize == nullptr || bindAPI == nullptr ||
                chooseConfig == nullptr || createContext == nullptr || _terminate == nullptr ||
                _makeCurrent == nullptr || _destroyContext == nullptr)
            {
                return;
            }

            auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(terrainEditorGetProc("eglGetPlatformDisplayEXT"));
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

            _main = createContext(_display, config, EGL_NO_CONTEXT, contextAttributes);
            if (_main == EGL_NO_CONTEXT || !_makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, _main))
            {
                return;
            }
            _worker = createContext(_display, config, _main, contextAttributes);
            if (_worker == EGL_NO_CONTEXT || !gladLoadGLLoader(terrainEditorLoadGL))
            {
                return;
            }

            std::promise<bool> ready;
            auto started = ready.get_future();
            _thread = std::thread([this, &ready]()
            {
                ready.set_value(_makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, _worker) == EGL_TRUE);
                std::unique_lock<std::mutex> lock(_mutex);
                while (!_stop)
                {
                    _condition.wait(lock, [this]() { return _stop || static_cast<bool>(_job); });
                    if (_job)
                    {
                        auto job = std::move(_job);
                        _job = nullptr;
                        job();
                    }
                    _condition.notify_all();
                }
                _makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            });

            if (!started.get())
            {
                return;
            }

            _available = true;
            iRenderer::setGPUResourcesEnabled(true);
        }

        ~TerrainEditorTestGPU()
        {
            if (_thread.joinable())
            {
                {
                    std::lock_guard<std::mutex> lock(_mutex);
                    _stop = true;
                    _condition.notify_all();
                }
                _thread.join();
            }

            if (_available)
            {
                iRenderer::setGPUResourcesEnabled(false);
            }
            if (_display != EGL_NO_DISPLAY)
            {
                _makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
                if (_worker != EGL_NO_CONTEXT)
                {
                    _destroyContext(_display, _worker);
                }
                if (_main != EGL_NO_CONTEXT)
                {
                    _destroyContext(_display, _main);
                }
                _terminate(_display);
            }
        }

        void execute(const std::function<void()> &job)
        {
            std::promise<void> done;
            auto finished = done.get_future();
            {
                std::lock_guard<std::mutex> lock(_mutex);
                _job = [&job, &done]()
                {
                    job();
                    done.set_value();
                };
                _condition.notify_all();
            }
            finished.wait();
            std::lock_guard<std::mutex> lock(_mutex);
        }
    };
#else
    struct TerrainEditorTestGPU
    {
        bool _available = false;

        void execute(const std::function<void()> &job)
        {
            job();
        }
    };
#endif

    /*! headless terrain editor with a scene containing one voxel terrain
     */
    struct TerrainEditorTestScope
    {
        iWidgetThemePtr _previousTheme;
        std::shared_ptr<TerrainEditorTestTheme> _theme;
        iEntityScenePtr _scene = nullptr;
        iEntityPtr _entity = nullptr;
        VoxelTerrainEditor *_editor = nullptr;
        TerrainEditorTestGPU *_gpu = nullptr;

        TerrainEditorTestScope(TerrainEditorTestGPU *gpu = nullptr, bool openEditor = true)
            : _gpu(gpu)
        {
            ensure<iTimer>();
            ensure<iConfig>();
            ensure<iResourceManager>();
            ensure<iScriptEngine>();
            ensure<iTaskManager>();
            ensure<iEntitySystemModule>();
            ensure<iProject>();
            ensure<iWidgetManager>();
            ensure<iMouse>();
            ensure<iKeyboard>();

            auto &resources = iResourceManager::getInstance();
            for (const char *alias : {"igor_test_terrain_editor_font", "igor_icon_up", "igor_icon_down", "igor_icon_left", "igor_icon_right", "igor_icon_down_small", "igor_icon_right_small", "igor_icon_delete", "igor_icon_plus", "igor_texture_gradient_h", "igor_texture_gradient_s", "igor_texture_gradient_v", "igor_texture_gradient_r", "igor_texture_gradient_g", "igor_texture_gradient_b", "igor_texture_gradient_a", "igor_texture_checker"})
            {
                if (resources.getResourceID(alias) == iResourceID::getInvalid())
                {
                    resources.addToDictionary(iaString(findTerrainEditorFont().string().c_str()), alias);
                }
            }
            iTexturePtr fontTexture = resources.loadResource<iTexture>("igor_test_terrain_editor_font", iResourceCacheMode::DontCache);
            _theme = std::make_shared<TerrainEditorTestTheme>();
            if (fontTexture != nullptr && fontTexture->isValid())
            {
                _theme->_font = iTextureFont::create(fontTexture);
            }
            _previousTheme = iWidgetManager::getInstance().getTheme();
            iWidgetManager::getInstance().setTheme(_theme);

            _scene = iEntitySystemModule::getInstance().createScene("terrain_editor_test", iEntitySceneID::getInvalid(), true);
            _entity = _scene->createEntity("terrain");
            _entity->setParent(_scene->getRootEntity());
            _entity->addComponent(new iVoxelTerrainComponent());
            (_scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

            _editor = new VoxelTerrainEditor();
            if (openEditor)
            {
                _editor->open(_scene->getID(), _entity->getID());
            }
        }

        ~TerrainEditorTestScope()
        {
            for (int i = 0; i < 200 && iTaskManager::getInstance().getRunningRegularTaskCount() + iTaskManager::getInstance().getQueuedRegularTaskCount() > 0; ++i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            _editor->close();
            delete _editor;
            (iWidgetManager::getInstance().*getTerrainEditorTestAccess(TerrainEditorTestDelete()))();
            iEntitySystemModule::getInstance().destroyScene(_scene->getID());
            iWidgetManager::getInstance().setTheme(_previousTheme);
        }

        template <typename T>
        void ensure()
        {
            if (!T::isInstantiated())
            {
                T::createInstance();
            }
        }

        void frame()
        {
            (iTimer::getInstance().*getTerrainEditorTestAccess(TerrainEditorTestTimer()))();
            if (_gpu != nullptr)
            {
                _gpu->execute([]()
                {
                    iResourceManager::getInstance().flush(iResourceCacheMode::DontCache);
                });
            }
            else
            {
                iResourceManager::getInstance().flush(iResourceCacheMode::DontCache);
            }
            layout();
            iWidgetManager::getInstance().onUpdate();
            layout();
        }

        void layout()
        {
            auto &manager = iWidgetManager::getInstance();
            (manager.*getTerrainEditorTestAccess(TerrainEditorTestContent()))(_editor);
            (manager.*getTerrainEditorTestAccess(TerrainEditorTestAlign()))(_editor, 0, 0, 1400, 1000);
        }
    };
}

IAUX_TEST(VoxelTerrainEditorTests, OpenEditorDisplaysGeneratedPreview)
{
    TerrainEditorTestScope scope;
    auto editor = scope._editor;
    editor->setMinSize(1400, 1000);
    scope.frame();

    iWidgetPicturePtr preview = nullptr;
    std::vector<iWidgetPtr> pictures;
    collectTerrainEditorWidgets(editor, iWidgetType::iWidgetPicture, pictures);
    for (const auto picture : pictures)
    {
        if (picture->getConfiguredMinWidth() == 256)
        {
            preview = static_cast<iWidgetPicturePtr>(picture);
        }
    }
    IAUX_EXPECT_TRUE(preview != nullptr);
    if (preview == nullptr)
    {
        return;
    }

    const iTexturePtr initial = preview->getTexture();
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(10))
    {
        scope.frame();
        auto texture = preview->getTexture();
        if (texture != nullptr && texture != initial && texture->isValid() && texture->isProcessed())
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    scope.frame();

    auto texture = preview->getTexture();
    IAUX_EXPECT_TRUE(preview->isVisible());
    IAUX_EXPECT_EQUAL(preview->getActualWidth(), 256);
    IAUX_EXPECT_EQUAL(preview->getActualHeight(), 256);
    IAUX_EXPECT_TRUE(texture != nullptr);
    if (texture != nullptr)
    {
        IAUX_EXPECT_TRUE(texture != initial);
        IAUX_EXPECT_TRUE(texture->isValid());
        IAUX_EXPECT_TRUE(texture->isProcessed());
        IAUX_EXPECT_EQUAL(texture->getWidth(), 256);
        IAUX_EXPECT_EQUAL(texture->getHeight(), 256);
        const auto pixmap = texture->getParameters().getParameterValue<iPixmapPtr>(IGOR_RESOURCE_PARAM_PIXMAP, nullptr);
        IAUX_EXPECT_TRUE(pixmap != nullptr);
        if (pixmap != nullptr)
        {
            iVoxelTerrainPreviewSettings previewSettings;
            previewSettings._width = 256;
            previewSettings._height = 256;
            const auto component = scope._entity->getComponent<iVoxelTerrainComponent>();
            const auto expected = iVoxelTerrainPreview::render(component->getTerrainGenerator()->getSettings(), previewSettings);
            IAUX_EXPECT_EQUAL(pixmap->getBytesPerPixel(), 4u);
            IAUX_EXPECT_TRUE(expected._rgba.size() == 256 * 256 * 4 &&
                             std::memcmp(pixmap->getData(), expected._rgba.data(), expected._rgba.size()) == 0);

            bool opaque = false;
            for (size_t i = 3; i < expected._rgba.size(); i += 4)
            {
                opaque = opaque || expected._rgba[i] == 255;
            }
            IAUX_EXPECT_TRUE(opaque);
        }
    }

    IAUX_EXPECT_TRUE(preview->getActualPosX() >= editor->getActualPosX());
    IAUX_EXPECT_TRUE(preview->getActualPosX() + preview->getActualWidth() <= editor->getActualPosX() + editor->getActualWidth());

    scope._theme->_drawnPictures.clear();
    (static_cast<iWidgetPtr>(preview)->*getTerrainEditorTestAccess(TerrainEditorTestDraw()))();
    IAUX_EXPECT_TRUE(std::find(scope._theme->_drawnPictures.begin(), scope._theme->_drawnPictures.end(), preview) != scope._theme->_drawnPictures.end());
}

namespace
{
    iWidgetPtr terrainEditorRowAlignment(iWidgetPtr editor)
    {
        std::vector<iWidgetPtr> labels;
        collectTerrainEditorWidgets(editor, iWidgetType::iWidgetLabel, labels);
        for (const auto widget : labels)
        {
            if (dynamic_cast<TerrainLabel *>(widget) != nullptr &&
                static_cast<iWidgetLabelPtr>(widget)->getText() == "Preset")
            {
                return widget->getParent();
            }
        }
        return nullptr;
    }
}

IAUX_TEST(VoxelTerrainEditorTests, ParameterRowsShareOneValueColumn)
{
    float32 *scale = getTerrainEditorTestAccess(TerrainEditorTestScale());
    const float32 previousScale = *scale;
    {
        TerrainEditorTestScope scope;
        scope._editor->setMinSize(520, 3600);
        std::vector<iWidgetPtr> sections;
        collectTerrainEditorWidgets(scope._editor, iWidgetType::iWidgetGroupBox, sections);
        IAUX_EXPECT_EQUAL(sections.size(), (size_t)9);
        if (!sections.empty())
        {
            for (const float32 value : {1.0f, 1.25f, 2.0f})
            {
                *scale = value;
                std::set<int32> labelWidths;
                std::set<int32> columns;
                for (const auto section : sections)
                {
                    const auto content = section->getChildren().front();
                    const bool visible = content->isVisible();
                    content->setVisible(true);
                    scope.frame();
                    uint32 rows = 0;
                    for (const auto row : content->getChildren())
                    {
                        const auto &children = row->getChildren();
                        if (children.size() >= 2 && dynamic_cast<TerrainLabel *>(children.front()) != nullptr)
                        {
                            const auto label = children.front();
                            const auto field = children[1];
                            columns.insert(field->getActualPosX());
                            labelWidths.insert(label->getActualWidth());
                            ++rows;
                            IAUX_EXPECT_TRUE(label->getActualPosX() + label->getActualWidth() <= field->getActualPosX());

                            const auto theme = iWidgetManager::getInstance().getTheme();
                            const float32 textWidth = theme->getFont()->measureWidth(static_cast<iWidgetLabelPtr>(label)->getText(), theme->getFontSize());
                            IAUX_EXPECT_TRUE(static_cast<float32>(label->getActualWidth()) >= textWidth);
                        }
                    }
                    IAUX_EXPECT_TRUE(rows > 0);
                    content->setVisible(visible);
                }
                const auto preset = terrainEditorRowAlignment(scope._editor);
                IAUX_EXPECT_TRUE(preset != nullptr);
                if (preset != nullptr)
                {
                    columns.insert(preset->getChildren()[1]->getActualPosX());
                }
                IAUX_EXPECT_EQUAL(columns.size(), (size_t)1);
                IAUX_EXPECT_EQUAL(labelWidths.size(), (size_t)1);
            }
        }
    }
    *scale = previousScale;
}

#ifdef TERRAIN_EDITOR_TEST_EGL
IAUX_TEST(VoxelTerrainEditorTests, GeneratedPreviewTextureIsAvailableToDisplayContext)
{
    TerrainEditorTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen shared OpenGL contexts are not available" << endl;
        return;
    }

    TerrainEditorTestScope scope(&gpu);
    scope._editor->setMinSize(1400, 1000);
    scope.frame();

    iWidgetPicturePtr preview = nullptr;
    std::vector<iWidgetPtr> pictures;
    collectTerrainEditorWidgets(scope._editor, iWidgetType::iWidgetPicture, pictures);
    for (const auto picture : pictures)
    {
        auto candidate = static_cast<iWidgetPicturePtr>(picture);
        if (candidate->getConfiguredMinWidth() == 256)
        {
            preview = candidate;
        }
    }
    IAUX_EXPECT_TRUE(preview != nullptr);
    if (preview == nullptr)
    {
        return;
    }

    const iTexturePtr initial = preview->getTexture();
    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(10))
    {
        scope.frame();
        const auto texture = preview->getTexture();
        if (texture != nullptr && texture != initial && texture->isValid() && texture->isProcessed())
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    const iTexturePtr textures[] = {initial, preview->getTexture()};
    IAUX_EXPECT_TRUE(textures[0] != nullptr);
    IAUX_EXPECT_TRUE(textures[1] != nullptr);
    IAUX_EXPECT_TRUE(textures[0] != textures[1]);

    for (const auto &texture : textures)
    {
        if (texture == nullptr)
        {
            continue;
        }
        IAUX_EXPECT_TRUE(texture->isValid());
        const auto pixmap = texture->getParameters().getParameterValue<iPixmapPtr>(IGOR_RESOURCE_PARAM_PIXMAP, nullptr);
        IAUX_EXPECT_TRUE(pixmap != nullptr);
        if (pixmap == nullptr || !texture->isValid())
        {
            continue;
        }

        const size_t size = static_cast<size_t>(texture->getWidth()) * texture->getHeight() * 4;
        std::vector<uint8> pixels(size, 0);
        texture->bind(0);
        GLint id = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
        if (id != 0)
        {
            glGetTextureImage(static_cast<GLuint>(id), 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(size), pixels.data());
        }
        IAUX_EXPECT_TRUE(std::memcmp(pixels.data(), pixmap->getData(), size) == 0);
    }
}
#endif

namespace
{
    std::vector<iWidgetGroupBoxPtr> terrainEditorSections(iWidgetPtr editor)
    {
        std::vector<iWidgetPtr> widgets;
        collectTerrainEditorWidgets(editor, iWidgetType::iWidgetGroupBox, widgets);
        std::vector<iWidgetGroupBoxPtr> sections;
        for (const auto widget : widgets)
        {
            sections.push_back(static_cast<iWidgetGroupBoxPtr>(widget));
        }
        return sections;
    }

    iWidgetPicturePtr terrainEditorPreview(iWidgetPtr editor)
    {
        std::vector<iWidgetPtr> pictures;
        collectTerrainEditorWidgets(editor, iWidgetType::iWidgetPicture, pictures);
        for (const auto picture : pictures)
        {
            if (picture->getConfiguredMinWidth() == 256)
            {
                return static_cast<iWidgetPicturePtr>(picture);
            }
        }
        return nullptr;
    }

    iWidgetPtr terrainEditorRow(iWidgetPtr editor, const iaString &label)
    {
        std::vector<iWidgetPtr> labels;
        collectTerrainEditorWidgets(editor, iWidgetType::iWidgetLabel, labels);
        for (const auto widget : labels)
        {
            if (dynamic_cast<TerrainLabel *>(widget) != nullptr &&
                static_cast<iWidgetLabelPtr>(widget)->getText() == label)
            {
                return widget->getParent();
            }
        }
        return nullptr;
    }

    iWidgetButtonPtr terrainEditorButton(iWidgetPtr editor, const iaString &text)
    {
        std::vector<iWidgetPtr> buttons;
        collectTerrainEditorWidgets(editor, iWidgetType::iWidgetButton, buttons);
        for (const auto widget : buttons)
        {
            auto button = static_cast<iWidgetButtonPtr>(widget);
            if (button->getText() == text)
            {
                return button;
            }
        }
        return nullptr;
    }

    iWidgetPtr terrainEditorAncestor(iWidgetPtr widget, iWidgetType type)
    {
        for (iWidgetPtr parent = widget != nullptr ? widget->getParent() : nullptr; parent != nullptr; parent = parent->getParent())
        {
            if (parent->getWidgetType() == type)
            {
                return parent;
            }
        }
        return nullptr;
    }

    void terrainEditorClick(const iaVector2f &position, iKeyCode key = iKeyCode::MouseLeft)
    {
        iEventMouseMove move(nullptr, iaVector2f(0, 0), position);
        iWidgetManager::getInstance().onEvent(move);
        iEventMouseKeyDown down(nullptr, key, position);
        iWidgetManager::getInstance().onEvent(down);
        iEventMouseKeyUp up(nullptr, key, position);
        iWidgetManager::getInstance().onEvent(up);
    }

    void terrainEditorClickHeader(TerrainEditorTestScope &scope, iWidgetGroupBoxPtr section, iKeyCode key = iKeyCode::MouseLeft)
    {
        const float32 fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
        terrainEditorClick(iaVector2f(section->getActualPosX() + fontSize * 3.0f, section->getActualPosY() + fontSize * 0.75f), key);
        scope.frame();
    }
}

IAUX_TEST(VoxelTerrainEditorTests, SectionsReplaceTabsWithReliefExpanded)
{
    TerrainEditorTestScope scope;
    scope.frame();
    const std::vector<const char *> names = {"Relief", "Warp", "Erosion & Mask", "Features", "3D Sculpt", "Caves", "Base Shape", "Texturing", "LOD & Physics"};
    const auto sections = terrainEditorSections(scope._editor);
    IAUX_EXPECT_EQUAL(sections.size(), names.size());
    for (size_t i = 0; i < sections.size() && i < names.size(); ++i)
    {
        auto section = sections[i];
        IAUX_EXPECT_TRUE(section->getText() == names[i]);
        IAUX_EXPECT_TRUE(section->isVisible());
        IAUX_EXPECT_TRUE(!section->getChildren().empty());
        if (!section->getChildren().empty())
        {
            IAUX_EXPECT_EQUAL(section->getChildren().front()->isVisible(), i == 0);
        }
        IAUX_EXPECT_TRUE(terrainEditorAncestor(section, iWidgetType::iWidgetScroll) != nullptr);
        if (i > 0)
        {
            auto previous = sections[i - 1];
            IAUX_EXPECT_TRUE(previous->getParent() == section->getParent());
            IAUX_EXPECT_TRUE(section->getActualPosY() >= previous->getActualPosY() + previous->getActualHeight());
        }
    }
    std::vector<iWidgetPtr> tabs;
    collectTerrainEditorWidgets(scope._editor, iWidgetType::iWidgetTabs, tabs);
    IAUX_EXPECT_TRUE(tabs.empty());
}

IAUX_TEST(VoxelTerrainEditorTests, ClickingSectionHeadersTogglesAndRetainsState)
{
    TerrainEditorTestScope scope;
    scope._editor->setMinSize(500, 1100);
    scope.frame();
    const auto sections = terrainEditorSections(scope._editor);
    IAUX_EXPECT_EQUAL(sections.size(), (size_t)9);
    if (sections.size() != 9)
    {
        return;
    }

    auto relief = sections[0];
    auto warp = sections[1];
    const int32 reliefHeight = relief->getActualHeight();
    const int32 warpHeight = warp->getActualHeight();

    terrainEditorClickHeader(scope, warp, iKeyCode::MouseRight);
    IAUX_EXPECT_TRUE(!warp->getChildren().front()->isVisible());

    terrainEditorClickHeader(scope, warp);
    IAUX_EXPECT_TRUE(warp->getChildren().front()->isVisible());
    IAUX_EXPECT_TRUE(warp->getActualHeight() > warpHeight);
    IAUX_EXPECT_TRUE(relief->getChildren().front()->isVisible());

    terrainEditorClickHeader(scope, relief);
    IAUX_EXPECT_TRUE(!relief->getChildren().front()->isVisible());
    IAUX_EXPECT_TRUE(relief->isVisible());
    IAUX_EXPECT_TRUE(relief->getActualHeight() < reliefHeight);

    auto other = scope._scene->createEntity("other terrain");
    other->setParent(scope._scene->getRootEntity());
    other->addComponent(new iVoxelTerrainComponent());
    (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
    scope._editor->open(scope._scene->getID(), other->getID());
    scope.frame();
    IAUX_EXPECT_TRUE(!relief->getChildren().front()->isVisible());
    IAUX_EXPECT_TRUE(warp->getChildren().front()->isVisible());

    scope._editor->close();
    scope._editor->open(scope._scene->getID(), scope._entity->getID());
    scope.frame();
    IAUX_EXPECT_TRUE(!relief->getChildren().front()->isVisible());
    IAUX_EXPECT_TRUE(warp->getChildren().front()->isVisible());

    terrainEditorClickHeader(scope, relief);
    IAUX_EXPECT_TRUE(relief->getChildren().front()->isVisible());
    IAUX_EXPECT_EQUAL(relief->getActualHeight(), reliefHeight);
}

IAUX_TEST(VoxelTerrainEditorTests, PreviewIsCenteredAboveSectionsAtEveryScale)
{
    float32 *scale = getTerrainEditorTestAccess(TerrainEditorTestScale());
    const float32 previousScale = *scale;
    {
        TerrainEditorTestScope scope;
        for (const float32 value : {1.0f, 1.25f, 2.0f})
        {
            *scale = value;
            scope._editor->setMinSize(520, 1400);
            scope.frame();
            scope.frame();
            auto preview = terrainEditorPreview(scope._editor);
            auto preset = terrainEditorRow(scope._editor, "Preset");
            const auto sections = terrainEditorSections(scope._editor);
            IAUX_EXPECT_TRUE(preview != nullptr && preset != nullptr && !sections.empty());
            if (preview == nullptr || preset == nullptr || sections.empty())
            {
                continue;
            }

            const int32 expected = static_cast<int32>(256 * value);
            IAUX_EXPECT_EQUAL(preview->getActualWidth(), expected);
            IAUX_EXPECT_EQUAL(preview->getActualHeight(), expected);
            IAUX_EXPECT_EQUAL(preview->getMaxWidth(), expected);
            IAUX_EXPECT_EQUAL(preview->getMaxHeight(), expected);
            const int32 previewCenter = preview->getActualPosX() + preview->getActualWidth() / 2;
            const int32 editorCenter = scope._editor->getActualPosX() + scope._editor->getActualWidth() / 2;
            IAUX_EXPECT_TRUE(std::abs(previewCenter - editorCenter) <= 2);
            IAUX_EXPECT_TRUE(preset->getActualPosY() + preset->getActualHeight() <= preview->getActualPosY());
            for (const auto section : sections)
            {
                IAUX_EXPECT_TRUE(section->getActualPosY() >= preview->getActualPosY() + preview->getActualHeight());
            }
        }
    }
    *scale = previousScale;
}

IAUX_TEST(VoxelTerrainEditorTests, NaturalSizeIsNarrowAndTallerThanWide)
{
    float32 *scale = getTerrainEditorTestAccess(TerrainEditorTestScale());
    const float32 previousScale = *scale;
    {
        TerrainEditorTestScope scope;
        for (const float32 value : {1.0f, 2.0f})
        {
            *scale = value;
            scope.frame();
            scope.frame();
            const int32 width = scope._editor->getActualWidth();
            const int32 height = scope._editor->getActualHeight();
            IAUX_EXPECT_TRUE(width < 520 * value);
            IAUX_EXPECT_TRUE(width < height);
            for (const auto section : terrainEditorSections(scope._editor))
            {
                IAUX_EXPECT_TRUE(section->getActualPosX() >= scope._editor->getActualPosX());
                IAUX_EXPECT_TRUE(section->getActualPosX() + section->getActualWidth() <= scope._editor->getActualPosX() + width);
            }
        }
    }
    *scale = previousScale;
}

IAUX_TEST(VoxelTerrainEditorTests, ActionButtonsRemainVisibleOutsideScrollArea)
{
    TerrainEditorTestScope scope;
    scope._editor->setMinSize(500, 700);
    scope.frame();
    std::vector<iWidgetPtr> scrolls;
    collectTerrainEditorWidgets(scope._editor, iWidgetType::iWidgetScroll, scrolls);
    IAUX_EXPECT_EQUAL(scrolls.size(), (size_t)1);
    if (scrolls.empty())
    {
        return;
    }

    auto scroll = static_cast<iWidgetScrollPtr>(scrolls.front());
    for (const float32 position : {0.0f, 1.0f})
    {
        scroll->setVerticalScroll(position);
        scope.frame();
        for (const char *name : {"Revert", "Close", "Apply"})
        {
            auto button = terrainEditorButton(scope._editor, name);
            IAUX_EXPECT_TRUE(button != nullptr);
            if (button == nullptr)
            {
                continue;
            }
            IAUX_EXPECT_TRUE(button->isVisible());
            IAUX_EXPECT_TRUE(terrainEditorAncestor(button, iWidgetType::iWidgetScroll) == nullptr);
            IAUX_EXPECT_TRUE(button->getActualPosY() >= scroll->getActualPosY() + scroll->getActualHeight());
            IAUX_EXPECT_TRUE(button->getActualPosY() + button->getActualHeight() <= scope._editor->getActualPosY() + scope._editor->getActualHeight());
            IAUX_EXPECT_TRUE(button->getActualPosX() >= scope._editor->getActualPosX());
            IAUX_EXPECT_TRUE(button->getActualPosX() + button->getActualWidth() <= scope._editor->getActualPosX() + scope._editor->getActualWidth());
        }
    }
    IAUX_EXPECT_TRUE(!scroll->getChildren().empty());
    if (!scroll->getChildren().empty())
    {
        IAUX_EXPECT_TRUE(scroll->getChildren().front()->getActualHeight() > scroll->getActualHeight());
    }
}

IAUX_TEST(VoxelTerrainEditorTests, SectionsRetainTooltipsAndPresetSelection)
{
    TerrainEditorTestScope scope;
    scope.frame();
    std::vector<iWidgetPtr> tabs;
    collectTerrainEditorWidgets(scope._editor, iWidgetType::iWidgetTabs, tabs);
    IAUX_EXPECT_TRUE(tabs.empty());

    for (const auto &tip : terrainTooltips())
    {
        auto row = terrainEditorRow(scope._editor, tip.first);
        IAUX_EXPECT_TRUE(row != nullptr);
        if (row != nullptr)
        {
            for (const auto child : row->getChildren())
            {
                IAUX_EXPECT_TRUE(child->getTooltip() == tip.second);
            }
        }
    }

    auto presetRow = terrainEditorRow(scope._editor, "Preset");
    auto seedRow = terrainEditorRow(scope._editor, "Seed");
    IAUX_EXPECT_TRUE(presetRow != nullptr && seedRow != nullptr);
    if (presetRow == nullptr || seedRow == nullptr)
    {
        return;
    }
    auto preset = static_cast<iWidgetSelectBoxPtr>(presetRow->getChildren()[1]);
    auto seed = static_cast<iWidgetLineTextEditPtr>(seedRow->getChildren()[1]);
    preset->setSelection(static_cast<uint32>(1));
    preset->getChangeEvent()(preset);
    scope.frame();
    IAUX_EXPECT_EQUAL(preset->getSelectedIndex(), 1u);
    seed->setText("987654");
    scope.frame();
    IAUX_EXPECT_TRUE(preset->getSelectedValue() == "Custom");
}


namespace
{
    struct TerrainGroupBoxCounter
    {
        int32 _changes = 0;
        int32 _clicks = 0;

        void changed(iWidgetPtr source)
        {
            ++_changes;
        }

        void clicked(iWidgetPtr source)
        {
            ++_clicks;
        }
    };
}

IAUX_TEST(VoxelTerrainEditorTests, CollapsibleGroupBoxHidesContentAndKeepsHeaderWidget)
{
    TerrainEditorTestScope scope;
    iWidgetPtr root = scope._editor->getChildren().front();
    iWidgetBoxLayoutPtr layout = static_cast<iWidgetBoxLayoutPtr>(root->getChildren().front());
    iWidgetGroupBoxPtr plain = new iWidgetGroupBox(layout);
    plain->setText("Plain");
    iWidgetGroupBoxPtr group = new iWidgetGroupBox(layout);
    group->setText("Collapsible");
    group->setHeaderOnly();
    group->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    group->setCollapsible(true);
    iWidgetBoxLayoutPtr content = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, group);
    content->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr body = new iWidgetButton(content);
    body->setText("Content");
    iWidgetButtonPtr header = new iWidgetButton();
    header->setText("Header action");
    group->setHeaderWidget(header);
    scope.frame();

    IAUX_EXPECT_TRUE(!plain->isCollapsible());
    plain->setCollapsed(true);
    IAUX_EXPECT_TRUE(!plain->isCollapsed());
    IAUX_EXPECT_TRUE(group->isCollapsible());
    IAUX_EXPECT_TRUE(!group->isCollapsed());
    IAUX_EXPECT_TRUE(group->getHeaderWidget() == header);
    IAUX_EXPECT_TRUE(content->isVisible());
    const int32 expandedHeight = group->getActualHeight();

    group->setCollapsed(true);
    scope.frame();
    IAUX_EXPECT_TRUE(group->isCollapsed());
    IAUX_EXPECT_TRUE(!content->isVisible());
    IAUX_EXPECT_TRUE(group->isVisible());
    IAUX_EXPECT_TRUE(header->isVisible());
    IAUX_EXPECT_TRUE(group->getActualHeight() < expandedHeight);
    IAUX_EXPECT_TRUE(header->getActualPosY() >= group->getActualPosY());
    IAUX_EXPECT_TRUE(header->getActualPosY() + header->getActualHeight() <= group->getActualPosY() + group->getActualHeight());

    group->setCollapsible(false);
    scope.frame();
    IAUX_EXPECT_TRUE(!group->isCollapsed());
    IAUX_EXPECT_TRUE(content->isVisible());

    layout->removeWidget(plain);
    layout->removeWidget(group);
    delete plain;
    delete group;
}

IAUX_TEST(VoxelTerrainEditorTests, CollapsibleGroupBoxHeaderClicksAndEvents)
{
    TerrainEditorTestScope scope;
    iWidgetPtr root = scope._editor->getChildren().front();
    iWidgetBoxLayoutPtr layout = static_cast<iWidgetBoxLayoutPtr>(root->getChildren().front());
    iWidgetGroupBoxPtr group = new iWidgetGroupBox(layout);
    group->setText("Collapsible");
    group->setHeaderOnly();
    group->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    group->setCollapsible(true);
    iWidgetBoxLayoutPtr content = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, group);
    content->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr body = new iWidgetButton(content);
    body->setText("Content");
    iWidgetButtonPtr header = new iWidgetButton();
    header->setText("Act");
    header->setHorizontalAlignment(iHorizontalAlignment::Right);
    group->setHeaderWidget(header);

    TerrainGroupBoxCounter counter;
    group->getChangeEvent().add(iChangeDelegate(&counter, &TerrainGroupBoxCounter::changed));
    header->getClickEvent().add(iClickDelegate(&counter, &TerrainGroupBoxCounter::clicked));
    scope._editor->setMinSize(520, 1400);
    scope.frame();

    terrainEditorClick(iaVector2f(header->getActualPosX() + header->getActualWidth() * 0.5f, header->getActualPosY() + header->getActualHeight() * 0.5f));
    scope.frame();
    IAUX_EXPECT_EQUAL(counter._clicks, 1);
    IAUX_EXPECT_EQUAL(counter._changes, 0);
    IAUX_EXPECT_TRUE(!group->isCollapsed());

    terrainEditorClick(iaVector2f(body->getActualPosX() + body->getActualWidth() * 0.5f, body->getActualPosY() + body->getActualHeight() * 0.5f));
    scope.frame();
    IAUX_EXPECT_TRUE(!group->isCollapsed());

    const iaVector2f title(group->getActualPosX() + 20, group->getActualPosY() + group->getHeaderWidget()->getActualHeight() * 0.5f);
    terrainEditorClick(title);
    scope.frame();
    IAUX_EXPECT_TRUE(group->isCollapsed());
    IAUX_EXPECT_EQUAL(counter._changes, 1);

    terrainEditorClick(iaVector2f(header->getActualPosX() + header->getActualWidth() * 0.5f, header->getActualPosY() + header->getActualHeight() * 0.5f));
    scope.frame();
    IAUX_EXPECT_EQUAL(counter._clicks, 2);
    IAUX_EXPECT_TRUE(group->isCollapsed());

    terrainEditorClickHeader(scope, group);
    IAUX_EXPECT_TRUE(!group->isCollapsed());
    IAUX_EXPECT_EQUAL(counter._changes, 2);

    group->setCollapsed(false);
    IAUX_EXPECT_EQUAL(counter._changes, 2);

    layout->removeWidget(group);
    delete group;
}

namespace
{
    struct TerrainEditorTestProjects
    {
        std::filesystem::path _root = std::filesystem::temp_directory_path() / "igor_terrain_editor_reload_test";

        TerrainEditorTestProjects()
        {
            std::filesystem::remove_all(_root);
            for (const char *name : {"2D Project", "3D Project"})
            {
                std::filesystem::create_directories(_root / name);
                std::ofstream file(_root / name / "project_config.project");
                file << "{ \"projectName\": \"" << name << "\" }";
            }
        }

        ~TerrainEditorTestProjects()
        {
            iProject::getInstance().unload();
            std::filesystem::remove_all(_root);
        }

        iEntityScenePtr load(const char *name)
        {
            iProject::getInstance().load(iaString((_root / name / "project_config.project").string().c_str()), iProject::iMode::Edit);
            return iProject::getInstance().getRootScene();
        }
    };

    struct TerrainEditorTestTarget
    {
        typedef iEntityID VoxelTerrainEditor::*type;
        friend type getTerrainEditorTestAccess(TerrainEditorTestTarget);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestTarget, &VoxelTerrainEditor::_entityID>;

    iEntityPtr addTerrainEditorTestTerrain(iEntityScenePtr scene)
    {
        iEntityPtr entity = scene->createEntity("terrain");
        entity->setParent(scene->getRootEntity());
        entity->addComponent(new iVoxelTerrainComponent());
        (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
        return entity;
    }
}

IAUX_TEST(VoxelTerrainEditorTests, LoadingAnotherProjectWithEditorNeverOpened)
{
    TerrainEditorTestScope scope(nullptr, false);
    TerrainEditorTestProjects projects;
    auto editor = scope._editor;

    IAUX_EXPECT_FALSE(editor->isOpen());
    auto first = projects.load("2D Project");
    IAUX_EXPECT_TRUE(first != nullptr);
    if (first == nullptr)
    {
        return;
    }
    first->initializeQuadtree(iaRectangled(-100.0, -100.0, 200.0, 200.0));
    IAUX_EXPECT_TRUE(first->getEntitySelectionChangeEvent().hasDelegates());

    for (const char *name : {"3D Project", "2D Project"})
    {
        iEntityScenePtr next = projects.load(name);
        IAUX_EXPECT_TRUE(next != nullptr && iProject::getInstance().isLoaded());
        if (next == nullptr)
        {
            return;
        }
        IAUX_EXPECT_FALSE(editor->isOpen());
        IAUX_EXPECT_TRUE(next->getEntitySelectionChangeEvent().hasDelegates());
        IAUX_EXPECT_FALSE((editor->*getTerrainEditorTestAccess(TerrainEditorTestTarget())).isValid());
    }

    iEntityScenePtr scene = iProject::getInstance().getRootScene();
    iEntityPtr terrain = addTerrainEditorTestTerrain(scene);
    editor->open(scene->getID(), scene->getRootEntity()->getID());
    scene->setSelection({terrain->getID()});
    IAUX_EXPECT_TRUE(editor->*getTerrainEditorTestAccess(TerrainEditorTestTarget()) == terrain->getID());
}

IAUX_TEST(VoxelTerrainEditorTests, LoadingAnotherProjectClosesOpenEditor)
{
    TerrainEditorTestScope scope(nullptr, false);
    TerrainEditorTestProjects projects;
    auto editor = scope._editor;

    auto first = projects.load("3D Project");
    IAUX_EXPECT_TRUE(first != nullptr);
    if (first == nullptr)
    {
        return;
    }
    iEntityPtr terrain = addTerrainEditorTestTerrain(first);
    editor->open(first->getID(), terrain->getID());
    IAUX_EXPECT_TRUE(editor->isOpen());

    auto second = projects.load("2D Project");
    IAUX_EXPECT_TRUE(second != nullptr);
    IAUX_EXPECT_FALSE(editor->isOpen());
    IAUX_EXPECT_FALSE((editor->*getTerrainEditorTestAccess(TerrainEditorTestTarget())).isValid());
}

IAUX_TEST(VoxelTerrainEditorTests, DestroyingEditorRemovesSelectionListener)
{
    TerrainEditorTestScope scope(nullptr, false);
    TerrainEditorTestProjects projects;

    auto scene = projects.load("3D Project");
    IAUX_EXPECT_TRUE(scene != nullptr);
    if (scene == nullptr)
    {
        return;
    }
    IAUX_EXPECT_TRUE(scene->getEntitySelectionChangeEvent().hasDelegates());

    delete scope._editor;
    scope._editor = new VoxelTerrainEditor();
    IAUX_EXPECT_FALSE(scene->getEntitySelectionChangeEvent().hasDelegates());
}

#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentAnimation.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentAudioListener.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentAudioSource.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentCamera.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentCircle.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponent.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentLight.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentLODSwitch.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentLODTrigger.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentMeshReference.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentMeshRender.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentOctree.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentParticleEmitter.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlEmitterSelection.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentParticleSystem.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentPhysicsBody.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentCharacterController.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentPrefab.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentQuadtree.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentScript.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentSkyBox.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentSphere.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentSpriteRender.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentTransform.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentUserData.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentVelocity.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentVoxelTerrain.cpp"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentWater.cpp"
#include "../../tools/mica/src/outliner/WriteProtection.h"
#include "../../tools/mica/src/properties_editor/entities/UserControlEntity.cpp"

namespace
{
    iWidgetGroupBoxPtr componentTestGroup(iWidgetPtr control)
    {
        if (control == nullptr || control->getChildren().empty())
        {
            return nullptr;
        }
        auto child = control->getChildren().front();
        return child->getWidgetType() == iWidgetType::iWidgetGroupBox ? static_cast<iWidgetGroupBoxPtr>(child) : nullptr;
    }

    template <class Control, class Component>
    bool checkComponentControl(TerrainEditorTestScope &scope, iWidgetPtr host)
    {
        iEntityPtr entity = scope._scene->createEntity("component entity");
        entity->setParent(scope._scene->getRootEntity());
        if (entity->getComponent<Component>() == nullptr)
        {
            entity->addComponent(new Component());
        }
        (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

        Control *control = new Control(scope._scene->getID(), entity->getID(), host);
        control->onInit();
        control->onUpdateUI();
        scope.frame();

        bool valid = true;
        auto group = componentTestGroup(control);
        valid = valid && (group != nullptr);
        if (group != nullptr)
        {
            valid = valid && (group->getText() == Component::getDisplayName());
            valid = valid && (group->isCollapsible());
            valid = valid && (!group->isCollapsed());
            auto content = group->getChildren().front();
            valid = valid && (content->isVisible());
            const int32 expanded = group->getActualHeight();
            group->setCollapsed(true);
            scope.frame();
            valid = valid && (!content->isVisible());
            valid = valid && (group->isVisible());
            valid = valid && (group->getActualHeight() < expanded);
            group->setCollapsed(false);
            scope.frame();
            valid = valid && (content->isVisible());
        }

        host->removeWidget(control);
        delete control;
        return valid;
    }
}

namespace
{
    struct PropertiesTaskManagerGuard
    {
        bool _existing = iTaskManager::isInstantiated();

        ~PropertiesTaskManagerGuard()
        {
            if (!_existing && iTaskManager::isInstantiated())
            {
                iTaskManager::destroyInstance();
            }
        }
    };
}

IAUX_TEST(PropertiesComponentTests, EveryComponentControlIsCollapsibleAndStartsExpanded)
{
    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope;
    scope._editor->setMinSize(520, 2400);
    iWidgetPtr host = scope._editor->getChildren().front()->getChildren().front();
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentAnimation, iAnimationComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentAudioListener, iAudioListenerComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentAudioSource, iAudioSourceComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentCamera, iCameraComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentCircle, iCircleComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentLODSwitch, iLODSwitchComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentLODTrigger, iLODTriggerComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentLight, iLightComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentMeshReference, iMeshReferenceComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentParticleEmitter, iParticleEmitterComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentParticleSystem, iParticleSystemComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentPhysicsBody, iPhysicsBodyComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentPrefab, iPrefabComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentScript, iScriptComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentSkyBox, iSkyBoxComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentSphere, iSphereComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentSpriteRender, iSpriteRenderComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentTransform, iTransformComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentUserData, iUserDataComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentVelocity, iVelocityComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentVoxelTerrain, iVoxelTerrainComponent>(scope, host)));
    IAUX_EXPECT_TRUE((checkComponentControl<UserControlComponentWater, iWaterComponent>(scope, host)));
}

IAUX_TEST(PropertiesComponentTests, ComponentCollapseStateIsRememberedPerComponentType)
{
    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope;
    scope._editor->setMinSize(520, 2400);
    auto first = scope._entity;
    first->addComponent(new iTransformComponent());
    auto second = scope._scene->createEntity("second");
    second->setParent(scope._scene->getRootEntity());
    second->addComponent(new iTransformComponent());
    second->addComponent(new iVoxelTerrainComponent());
    (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

    iWidgetPtr host = scope._editor->getChildren().front()->getChildren().front();
    UserControlEntity *properties = new UserControlEntity(scope._scene->getID(), first->getID(), host);
    properties->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    properties->init();
    properties->update();
    scope.frame();

    auto find = [](iWidgetPtr root, const iaString &name) -> iWidgetGroupBoxPtr
    {
        std::vector<iWidgetPtr> groups;
        collectTerrainEditorWidgets(root, iWidgetType::iWidgetGroupBox, groups);
        for (const auto widget : groups)
        {
            auto group = static_cast<iWidgetGroupBoxPtr>(widget);
            if (group->getText() == name)
            {
                return group;
            }
        }
        return nullptr;
    };

    const iaString transformName = iTransformComponent::getDisplayName();
    const iaString terrainName = iVoxelTerrainComponent::getDisplayName();
    auto transform = find(properties, transformName);
    auto terrain = find(properties, terrainName);
    IAUX_EXPECT_TRUE(transform != nullptr && terrain != nullptr);
    if (transform == nullptr || terrain == nullptr)
    {
        return;
    }

    IAUX_EXPECT_TRUE(!transform->isCollapsed() && !terrain->isCollapsed());
    terrainEditorClickHeader(scope, transform);
    IAUX_EXPECT_TRUE(transform->isCollapsed());
    IAUX_EXPECT_TRUE(!terrain->isCollapsed());

    properties->update();
    scope.frame();
    transform = find(properties, transformName);
    IAUX_EXPECT_TRUE(transform != nullptr && transform->isCollapsed());

    host->removeWidget(properties);
    delete properties;
    properties = new UserControlEntity(scope._scene->getID(), second->getID(), host);
    properties->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    properties->init();
    properties->update();
    scope.frame();

    transform = find(properties, transformName);
    terrain = find(properties, terrainName);
    IAUX_EXPECT_TRUE(transform != nullptr && transform->isCollapsed());
    IAUX_EXPECT_TRUE(terrain != nullptr && !terrain->isCollapsed());

    if (transform != nullptr)
    {
        terrainEditorClickHeader(scope, transform);
        IAUX_EXPECT_TRUE(!transform->isCollapsed());
        properties->update();
        scope.frame();
        transform = find(properties, transformName);
        IAUX_EXPECT_TRUE(transform != nullptr && !transform->isCollapsed());
    }
}

IAUX_TEST(PropertiesComponentTests, RemoveComponentButtonWorksInExpandedAndCollapsedSections)
{
    for (const bool collapsed : {false, true})
    {
        PropertiesTaskManagerGuard taskManager;
        TerrainEditorTestScope scope;
        scope._editor->setMinSize(520, 2400);
        scope._entity->addComponent(new iTransformComponent());
        (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

        iWidgetPtr host = scope._editor->getChildren().front()->getChildren().front();
        UserControlEntity *properties = new UserControlEntity(scope._scene->getID(), scope._entity->getID(), host);
        properties->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        properties->init();
        properties->update();
        scope.frame();

        std::vector<iWidgetPtr> groups;
        collectTerrainEditorWidgets(properties, iWidgetType::iWidgetGroupBox, groups);
        iWidgetGroupBoxPtr transform = nullptr;
        for (const auto widget : groups)
        {
            auto group = static_cast<iWidgetGroupBoxPtr>(widget);
            if (group->getText() == iTransformComponent::getDisplayName())
            {
                transform = group;
            }
        }
        IAUX_EXPECT_TRUE(transform != nullptr);
        if (transform == nullptr)
        {
            return;
        }

        transform->setCollapsed(collapsed);
        scope.frame();
        IAUX_EXPECT_EQUAL(transform->isCollapsed(), collapsed);

        std::vector<iWidgetPtr> buttons;
        collectTerrainEditorWidgets(transform, iWidgetType::iWidgetButton, buttons);
        IAUX_EXPECT_TRUE(!buttons.empty());
        if (!buttons.empty())
        {
            iWidgetPtr button = transform->getHeaderWidget() != nullptr ? transform->getHeaderWidget()->getChildren().front() : buttons.front();
            IAUX_EXPECT_TRUE(button->isVisible());
            terrainEditorClick(iaVector2f(button->getActualPosX() + button->getActualWidth() * 0.5f, button->getActualPosY() + button->getActualHeight() * 0.5f));
            (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
            IAUX_EXPECT_TRUE(scope._entity->getComponent<iTransformComponent>() == nullptr);
        }

        if (collapsed)
        {
            scope._entity->addComponent(new iTransformComponent());
            (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
            UserControlComponentTransform *restore = new UserControlComponentTransform(scope._scene->getID(), scope._entity->getID());
            restore->onInit();
            componentTestGroup(restore)->setCollapsed(false);
            delete restore;
        }
    }
}


#include "../../tools/mica/src/properties_editor/entities/components/WidgetSkyBoxPreview.cpp"
#include <igor/ui/iDrag.h>
#include <igor/resources/texture/iTextureFactory.h>

namespace
{
    struct SkyBoxTestDrop
    {
        typedef void (iWidget::*type)(const iDrag &, const iaVector2f &);
        friend type getTerrainEditorTestAccess(SkyBoxTestDrop);
    };
    template struct TerrainEditorTestAccess<SkyBoxTestDrop, &iWidget::onDrop>;

    struct SkyBoxTestDragMove
    {
        typedef void (iWidget::*type)(iDrag &, const iaVector2f &);
        friend type getTerrainEditorTestAccess(SkyBoxTestDragMove);
    };
    template struct TerrainEditorTestAccess<SkyBoxTestDragMove, &iWidget::onDragMove>;

    struct SkyBoxTestMove
    {
        typedef void (iWidget::*type)(const iEventMouseMove &);
        friend type getTerrainEditorTestAccess(SkyBoxTestMove);
    };
    template struct TerrainEditorTestAccess<SkyBoxTestMove, &iWidget::onMouseMove>;

    struct SkyBoxTestDown
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyDown &);
        friend type getTerrainEditorTestAccess(SkyBoxTestDown);
    };
    template struct TerrainEditorTestAccess<SkyBoxTestDown, &iWidget::onMouseKeyDown>;

    struct SkyBoxTestUp
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyUp &);
        friend type getTerrainEditorTestAccess(SkyBoxTestUp);
    };
    template struct TerrainEditorTestAccess<SkyBoxTestUp, &iWidget::onMouseKeyUp>;

    struct SkyBoxTestResources
    {
        std::filesystem::path _dir = std::filesystem::temp_directory_path() / "igor_skybox_control_test";
        std::vector<iResourceID> _ids;
        std::vector<iaString> _aliases;

        SkyBoxTestResources()
        {
            std::filesystem::remove_all(_dir);
            std::filesystem::create_directories(_dir);
            add("first.png", "igor_test_skybox_first", false);
            add("second.png", "igor_test_skybox_second", true);

            const auto shader = _dir / "invalid.shader";
            std::ofstream(shader) << "";
            registerFile(shader, "igor_test_skybox_shader");
        }

        ~SkyBoxTestResources()
        {
            std::error_code error;
            std::filesystem::remove_all(_dir, error);
        }

        void registerFile(const std::filesystem::path &path, const char *alias)
        {
            static uint32 counter = 0;
            const std::string unique = std::string(alias) + "_" + std::to_string(++counter);
            const iaString uniqueAlias(unique.c_str());
            auto &resources = iResourceManager::getInstance();
            resources.addToDictionary(iaString(path.string().c_str()), uniqueAlias);
            _ids.push_back(resources.getResourceID(uniqueAlias));
            _aliases.push_back(uniqueAlias);
        }

        void add(const char *name, const char *alias, bool inverted)
        {
            const int32 tile = 32;
            std::vector<uint8> pixels(tile * 4 * tile * 3 * 4, 0);
            for (int32 y = 0; y < tile * 3; ++y)
            {
                for (int32 x = 0; x < tile * 4; ++x)
                {
                    uint8 color[3] = {0, 0, 0};
                    const int32 column = x / tile;
                    const int32 row = y / tile;
                    if (row == 1)
                    {
                        const uint8 middle[4][3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 0}};
                        std::memcpy(color, middle[column], 3);
                    }
                    else if (column == 1 && row == 0)
                    {
                        color[0] = 0;
                        color[1] = 255;
                        color[2] = 255;
                    }
                    else if (column == 1 && row == 2)
                    {
                        color[0] = 255;
                        color[1] = 0;
                        color[2] = 255;
                    }
                    uint8 *pixel = pixels.data() + (y * tile * 4 + x) * 4;
                    for (int32 c = 0; c < 3; ++c)
                    {
                        pixel[c] = inverted ? static_cast<uint8>(255 - color[c]) : color[c];
                    }
                    pixel[3] = 255;
                }
            }
            const auto path = _dir / name;
            iTextureFactory::writePixmap(iPixmap::createPixmap(tile * 4, tile * 3, iColorFormat::RGBA, pixels.data()), iaString(path.string().c_str()));
            registerFile(path, alias);
        }

        iResourceID id(size_t index) const
        {
            return _ids[index];
        }
    };

    struct TerrainEditorTestResourceDictionary
    {
        typedef iResourceDictionary iResourceManager::*type;
        friend type getTerrainEditorTestAccess(TerrainEditorTestResourceDictionary);
    };
    template struct TerrainEditorTestAccess<TerrainEditorTestResourceDictionary, &iResourceManager::_resourceDictionary>;

    iResourceDictionary &getSkyBoxTestDictionary()
    {
        auto &resources = iResourceManager::getInstance();
        return resources.*getTerrainEditorTestAccess(TerrainEditorTestResourceDictionary());
    }

    void useCurrentContextSkyBoxShader()
    {
        auto &resources = iResourceManager::getInstance();
        auto previous = resources.getResourceID("igor_shader_material_skybox");
        if (previous.isValid())
        {
            getSkyBoxTestDictionary().setAlias(previous, "");
            if (resources.getResourceID("igor_shader_material_skybox").isValid())
            {
                getSkyBoxTestDictionary().removeResource(previous);
            }
        }
        const auto data = findTerrainEditorFont().parent_path().parent_path();
        resources.addToDictionary(iaString((data / "shaders" / "skybox.shader").string().c_str()), "igor_shader_material_skybox");
    }

    WidgetSkyBoxPreview *findSkyBoxPreview(iWidgetPtr widget)
    {
        if (auto *preview = dynamic_cast<WidgetSkyBoxPreview *>(widget))
        {
            return preview;
        }
        for (const auto child : widget->getChildren())
        {
            if (auto *preview = findSkyBoxPreview(child))
            {
                return preview;
            }
        }
        return nullptr;
    }

    bool skyBoxHasLabel(iWidgetPtr control, const iaString &text)
    {
        std::vector<iWidgetPtr> labels;
        collectTerrainEditorWidgets(control, iWidgetType::iWidgetLabel, labels);
        for (const auto label : labels)
        {
            if (static_cast<iWidgetLabelPtr>(label)->getText() == text)
            {
                return true;
            }
        }
        return false;
    }

    iDragState dropSkyBoxResource(iUserControlTexturePtr texture, iResourceID id)
    {
        iMimeData mime;
        mime.setResourceID(id);
        iDrag drag;
        drag.setMimeData(mime);
        const iaVector2f position(texture->getActualPosX() + 1.0f, texture->getActualPosY() + 1.0f);
        (texture->*getTerrainEditorTestAccess(SkyBoxTestDragMove()))(drag, position);
        (texture->*getTerrainEditorTestAccess(SkyBoxTestDrop()))(drag, position);
        return drag.getDragState();
    }
}

IAUX_TEST(SkyBoxControlTests, DroppingTextureUpdatesSkyBoxAndClearingRemovesIt)
{
    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope;
    SkyBoxTestResources textures;
    auto &resources = iResourceManager::getInstance();

    auto *sky = scope._entity->addComponent(new iSkyBoxComponent());
    (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

    iWidgetPtr host = scope._editor->getChildren().front()->getChildren().front();
    auto *control = new UserControlComponentSkyBox(scope._scene->getID(), scope._entity->getID(), host);
    control->onInit();
    control->onUpdateUI();
    scope.frame();

    std::vector<iWidgetPtr> choosers;
    collectTerrainEditorWidgets(control, iWidgetType::iUserControlTexture, choosers);
    IAUX_EXPECT_EQUAL(choosers.size(), static_cast<size_t>(1));
    auto *preview = findSkyBoxPreview(control);
    IAUX_EXPECT_TRUE(preview != nullptr);

    if (choosers.size() == 1 && preview != nullptr)
    {
        auto *chooser = static_cast<iUserControlTexturePtr>(choosers.front());
        IAUX_EXPECT_TRUE(chooser->isAcceptingDrop());
        IAUX_EXPECT_FALSE(chooser->getID().isValid());

        IAUX_EXPECT_TRUE(dropSkyBoxResource(chooser, textures.id(0)) == iDragState::Accepted);
        IAUX_EXPECT_TRUE(sky->getTexture() != nullptr);
        if (sky->getTexture() != nullptr)
        {
            IAUX_EXPECT_TRUE(sky->getTexture()->getID() == textures.id(0));
        }
        IAUX_EXPECT_TRUE(skyBoxHasLabel(chooser, textures.id(0).toString()));
        IAUX_EXPECT_TRUE(skyBoxHasLabel(chooser, textures._aliases[0]));

        IAUX_EXPECT_TRUE(dropSkyBoxResource(chooser, textures.id(2)) == iDragState::Rejected);
        IAUX_EXPECT_TRUE(sky->getTexture() != nullptr && sky->getTexture()->getID() == textures.id(0));

        IAUX_EXPECT_TRUE(dropSkyBoxResource(chooser, textures.id(1)) == iDragState::Accepted);
        IAUX_EXPECT_TRUE(sky->getTexture() != nullptr && sky->getTexture()->getID() == textures.id(1));

        std::vector<iWidgetPtr> edits;
        collectTerrainEditorWidgets(control, iWidgetType::iWidgetLineTextEdit, edits);
        IAUX_EXPECT_EQUAL(edits.size(), static_cast<size_t>(1));
        if (edits.size() == 1)
        {
            auto *size = static_cast<iWidgetLineTextEditPtr>(edits.front());
            size->setText("250");
            size->getChangeEvent()(size);
            IAUX_EXPECT_NEAR(sky->getBoxSize(), 250.0, 1e-6);
            IAUX_EXPECT_TRUE(sky->getTexture() != nullptr && sky->getTexture()->getID() == textures.id(1));
        }

        sky->setTexture(resources.loadResource<iTexture>(textures.id(0)));
        control->onUpdateUI();
        IAUX_EXPECT_TRUE(chooser->getID() == textures.id(0));
        IAUX_EXPECT_TRUE(skyBoxHasLabel(chooser, textures._aliases[0]));

        iWidgetButtonPtr clear = nullptr;
        std::vector<iWidgetPtr> buttons;
        collectTerrainEditorWidgets(control, iWidgetType::iWidgetButton, buttons);
        for (const auto button : buttons)
        {
            if (static_cast<iWidgetButtonPtr>(button)->getText() == "Clear")
            {
                clear = static_cast<iWidgetButtonPtr>(button);
            }
        }
        IAUX_EXPECT_TRUE(clear != nullptr);
        if (clear != nullptr)
        {
            IAUX_EXPECT_TRUE(clear->isEnabled());
            clear->getClickEvent()(clear);
            IAUX_EXPECT_TRUE(sky->getTexture() == nullptr);
            IAUX_EXPECT_FALSE(chooser->getID().isValid());
            IAUX_EXPECT_FALSE(clear->isEnabled());
            IAUX_EXPECT_TRUE(preview->getTexture() == nullptr);
        }
    }

    host->removeWidget(control);
    delete control;
}

#ifdef TERRAIN_EDITOR_TEST_EGL
IAUX_TEST(SkyBoxControlTests, PreviewRendersAllFacesFromInsideAndFollowsMouseDrag)
{
    TerrainEditorTestGPU gpu;
    if (!gpu._available)
    {
        iaConsole::getInstance() << "offscreen shared OpenGL contexts are not available" << endl;
        return;
    }

    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope(&gpu);
    SkyBoxTestResources textures;
    auto &resources = iResourceManager::getInstance();
    scope.ensure<iRenderer>();

    useCurrentContextSkyBoxShader();

    auto *sky = scope._entity->addComponent(new iSkyBoxComponent());
    (scope._scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
    sky->setTexture(resources.loadResource<iTexture>(textures.id(0)));
    const auto loadBegin = std::chrono::steady_clock::now();
    while (sky->getTexture() != nullptr && !sky->getTexture()->isProcessed() &&
           std::chrono::steady_clock::now() - loadBegin < std::chrono::seconds(10))
    {
        scope.frame();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    iWidgetPtr host = scope._editor->getChildren().front()->getChildren().front();
    auto *control = new UserControlComponentSkyBox(scope._scene->getID(), scope._entity->getID(), host);
    control->onInit();
    control->onUpdateUI();
    scope.frame();

    auto *preview = findSkyBoxPreview(control);
    IAUX_EXPECT_TRUE(preview != nullptr);

    iRenderer &renderer = iRenderer::getInstance();
    const iRenderTargetID outer = renderer.createRenderTarget(32, 32, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, false);
    renderer.setRenderTarget(outer);
    renderer.setViewport(1, 2, 30, 28);
    iaMatrixd outerView;
    outerView.translate(1.0, 2.0, 3.0);
    renderer.setViewMatrix(outerView);

    auto center = [&]() -> std::vector<int>
    {
        scope.layout();
        (preview->*getTerrainEditorTestAccess(TerrainEditorTestDraw()))();
        std::vector<int> result(4, -1);
        auto texture = preview->getTexture();
        if (texture != nullptr && texture->isValid())
        {
            std::vector<uint8> pixels(static_cast<size_t>(texture->getWidth()) * texture->getHeight() * 4, 0);
            texture->bind(0);
            GLint id = 0;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
            if (id != 0)
            {
                glGetTextureImage(static_cast<GLuint>(id), 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size()), pixels.data());
                const size_t offset = (static_cast<size_t>(texture->getHeight() / 2) * texture->getWidth() + texture->getWidth() / 2) * 4;
                for (int i = 0; i < 4; ++i)
                {
                    result[i] = pixels[offset + i];
                }
            }
        }
        return result;
    };

    if (preview != nullptr)
    {
        struct Face
        {
            float64 _yaw;
            float64 _pitch;
            std::vector<int> _color;
        };
        const std::vector<Face> faces = {
            {0.0, 0.0, {0, 255, 0, 255}},
            {M_PI / 2.0, 0.0, {0, 0, 255, 255}},
            {M_PI, 0.0, {255, 255, 0, 255}},
            {-M_PI / 2.0, 0.0, {255, 0, 0, 255}},
            {0.0, 1.55, {0, 255, 255, 255}},
            {0.0, -1.55, {255, 0, 255, 255}}};

        center();
        const iTexturePtr firstPreview = preview->getTexture();

        for (const auto &face : faces)
        {
            preview->setOrientation(face._yaw, face._pitch);
            const auto actual = center();
            bool matches = true;
            for (int i = 0; i < 4; ++i)
            {
                if (std::abs(actual[i] - face._color[i]) > 20)
                {
                    matches = false;
                }
            }
            if (!matches)
            {
                iaConsole::getInstance() << "sky box preview at yaw " << face._yaw << " pitch " << face._pitch
                                         << " has color " << actual[0] << "," << actual[1] << "," << actual[2] << "," << actual[3] << endl;
            }
            IAUX_EXPECT_TRUE(matches);
        }

        IAUX_EXPECT_TRUE(firstPreview != nullptr);
        IAUX_EXPECT_TRUE(preview->getTexture() == firstPreview);
        IAUX_EXPECT_TRUE(renderer.getRenderTarget() == outer);
        IAUX_EXPECT_TRUE(renderer.getViewMatrix() == outerView);
        IAUX_EXPECT_EQUAL(renderer.getViewport()._x, 1);
        IAUX_EXPECT_EQUAL(renderer.getViewport()._width, 30);

        preview->setOrientation(0.0, 0.0);
        const iaVector2f start(preview->getActualPosX() + preview->getActualWidth() * 0.5f, preview->getActualPosY() + preview->getActualHeight() * 0.5f);
        const iaVector2f end(start._x - static_cast<float32>((M_PI / 2.0) / 0.008), start._y);
        iEventMouseMove enter(nullptr, start, start);
        (preview->*getTerrainEditorTestAccess(SkyBoxTestMove()))(enter);
        iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, start);
        IAUX_EXPECT_TRUE((preview->*getTerrainEditorTestAccess(SkyBoxTestDown()))(down));
        iEventMouseMove drag(nullptr, start, end);
        (preview->*getTerrainEditorTestAccess(SkyBoxTestMove()))(drag);
        IAUX_EXPECT_NEAR(preview->getYaw(), M_PI / 2.0, 0.01);
        const auto dragged = center();
        IAUX_EXPECT_TRUE(dragged[2] > 220 && dragged[0] < 30 && dragged[1] < 30);

        iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, end);
        (preview->*getTerrainEditorTestAccess(SkyBoxTestUp()))(up);
        iEventMouseMove after(nullptr, end, start);
        (preview->*getTerrainEditorTestAccess(SkyBoxTestMove()))(after);
        IAUX_EXPECT_NEAR(preview->getYaw(), M_PI / 2.0, 0.01);

        std::vector<iWidgetPtr> choosers;
        collectTerrainEditorWidgets(control, iWidgetType::iUserControlTexture, choosers);
        if (!choosers.empty())
        {
            preview->setOrientation(0.0, 0.0);
            dropSkyBoxResource(static_cast<iUserControlTexturePtr>(choosers.front()), textures.id(1));
            const auto begin = std::chrono::steady_clock::now();
            while (sky->getTexture() != nullptr && !sky->getTexture()->isProcessed() &&
                   std::chrono::steady_clock::now() - begin < std::chrono::seconds(10))
            {
                scope.frame();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            const auto replaced = center();
            IAUX_EXPECT_TRUE(replaced[0] > 220 && replaced[1] < 30 && replaced[2] > 220);
        }
    }

    renderer.setRenderTarget();
    renderer.destroyRenderTarget(outer);

    host->removeWidget(control);
    delete control;
    sky->setTexture(nullptr);
}
#endif



#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/renderer/iView.h>

namespace
{
    struct SkyBoxViewWindow
    {
        typedef void (iView::*type)(const iaRectanglei &);
        friend type getTerrainEditorTestAccess(SkyBoxViewWindow);
    };
    template struct TerrainEditorTestAccess<SkyBoxViewWindow, &iView::updateWindowRect>;

    struct SkyBoxViewRender
    {
        typedef void (iView::*type)();
        friend type getTerrainEditorTestAccess(SkyBoxViewRender);
    };
    template struct TerrainEditorTestAccess<SkyBoxViewRender, &iView::onRender>;

    iEntityPtr findSkyBoxTestEntity(iEntityPtr entity, const iaString &name)
    {
        if (entity == nullptr)
        {
            return nullptr;
        }
        if (entity->getName() == name)
        {
            return entity;
        }
        for (const auto child : entity->getChildren())
        {
            auto found = findSkyBoxTestEntity(child, name);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }
}

IAUX_TEST(SkyBoxControlTests, ProjectRoundTripRendersSkyBoxInEditAndRuntimeMode)
{
    TerrainEditorTestGPU gpu;
    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope(gpu._available ? &gpu : nullptr, false);
    SkyBoxTestResources textures;
    auto &resources = iResourceManager::getInstance();
    auto &project = iProject::getInstance();
    if (project.isLoaded())
    {
        project.unload();
    }

    const auto dir = textures._dir / "project";
    std::filesystem::create_directories(dir);
    std::filesystem::copy_file(textures._dir / "first.png", dir / "sky.png");
    {
        std::ofstream(dir / "resource_dictionary.json") << R"([
            {"alias": "sky_test_texture", "id": "1234-5678-9abc-def0", "source": "sky.png"},
            {"alias": "sky_test_scene", "id": "1234-5678-9abc-def1", "source": "main.scene"}
        ])";
        std::ofstream(dir / "project_config.project") << R"({
            "projectName": "Sky Box Test",
            "projectScene": {
                "id": "1234-5678-9abc-def2",
                "systems": ["igor_transform_system", "igor_camera_system", "igor_mesh_render_system"]
            },
            "scenes": [{"active": true, "id": "1234-5678-9abc-def1", "name": "main"}]
        })";
        std::ofstream(dir / "main.scene") << R"({
            "entityScene": {
                "entities": [
                    {
                        "active": true,
                        "id": "1234-5678-9abc-def3",
                        "name": "sky",
                        "components": [{"componentType": "skyBox", "texture": "1234-5678-9abc-def0", "boxSize": 120.0}]
                    },
                    {
                        "active": true,
                        "id": "1234-5678-9abc-def4",
                        "name": "camera",
                        "components": [{"clearColor":{"a":1.0,"b":0.4000000059604645,"g":0.4000000059604645,"r":0.4000000059604645},"clearColorActive":true,"clearDepth":1.0,"clearDepthActive":true,"clipFar":10000.0,"clipNear":0.009999999776482582,"componentType":"camera","fov":45.0,"orthoBottom":-1.0,"orthoLeft":-1.0,"orthoRight":1.0,"orthoTop":1.0,"perspective":true,"viewport":{"height":1.0,"width":1.0,"x":0.0,"y":0.0}},{"componentType":"transform","orientation":{"x":0.0,"y":0.0,"z":0.0},"position":{"x":0.0,"y":0.0,"z":0.0},"scale":{"x":1.0,"y":1.0,"z":1.0}}]
                    }
                ],
                "id": "1234-5678-9abc-def5",
                "name": "main"
            }
        })";
    }

    const iaString projectFile((dir / "project_config.project").string().c_str());
    auto findSky = [&]() -> iSkyBoxComponentPtr
    {
        auto scene = project.getRootScene();
        if (scene == nullptr)
        {
            return nullptr;
        }
        const auto begin = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() - begin < std::chrono::seconds(10))
        {
            (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
            auto entity = findSkyBoxTestEntity(scene->getRootEntity(), "sky");
            if (entity != nullptr && entity->getComponent<iSkyBoxComponent>() != nullptr)
            {
                return entity->getComponent<iSkyBoxComponent>();
            }
            scope.frame();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return nullptr;
    };

    iRenderer *renderer = nullptr;
    iRenderTargetID target = DEFAULT_RENDER_TARGET;
    if (gpu._available)
    {
        scope.ensure<iRenderer>();
        renderer = &iRenderer::getInstance();
        target = renderer->createRenderTarget(64, 64, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
        renderer->setRenderTarget(target);
        resources.addSearchPath(iaString(findTerrainEditorFont().parent_path().parent_path().string().c_str()));
    }

    iView view;
    view.setClearColorActive(true);
    view.setClearColor(iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
    (view.*getTerrainEditorTestAccess(SkyBoxViewWindow()))(iaRectanglei(0, 0, 64, 64));

    auto render = [&]() -> std::vector<int>
    {
        renderer->setRenderTarget(target);
        renderer->setViewport(0, 0, 64, 64);
        renderer->clearColorBuffer(iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
        (view.*getTerrainEditorTestAccess(SkyBoxViewRender()))();
        renderer->flush();
        uint8 pixel[4] = {0, 0, 0, 0};
        renderer->setRenderTarget(target);
        renderer->readPixels(32, 32, 1, 1, iColorFormat::RGBA, pixel);
        return {pixel[0], pixel[1], pixel[2]};
    };

    auto check = [&](float64 expectedSize)
    {
        auto scene = project.getRootScene();
        IAUX_EXPECT_TRUE(scene != nullptr);
        auto sky = findSky();
        IAUX_EXPECT_TRUE(sky != nullptr);
        if (scene == nullptr || sky == nullptr)
        {
            return;
        }

        IAUX_EXPECT_TRUE(scene->getSystem<iSkyBoxSystem>() != nullptr);
        size_t skySystems = 0;
        for (const auto &system : scene->getSystems())
        {
            if (system == iSkyBoxSystem::getTypeName())
            {
                ++skySystems;
            }
        }
        IAUX_EXPECT_EQUAL(skySystems, static_cast<size_t>(1));
        IAUX_EXPECT_NEAR(sky->getBoxSize(), expectedSize, 1e-6);
        IAUX_EXPECT_TRUE(sky->getTexture() != nullptr);
        if (sky->getTexture() != nullptr)
        {
            IAUX_EXPECT_TRUE(sky->getTexture()->getID() == resources.getResourceID("sky_test_texture"));
        }

        view.setScene(scene);
        iEntitySystemModule::getInstance().onUpdate(true);
        scope.frame();
        (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

        if (gpu._available)
        {
            useCurrentContextSkyBoxShader();
            const auto visible = render();
            IAUX_EXPECT_TRUE(visible[0] < 30 && visible[1] > 220 && visible[2] < 30);
            view.setSkyBoxVisible(false);
            const auto hidden = render();
            IAUX_EXPECT_TRUE(hidden[0] >= 95 && hidden[0] <= 110 && hidden[1] >= 95 && hidden[1] <= 110 && hidden[2] >= 95 && hidden[2] <= 110);
            view.setSkyBoxVisible(true);
            const auto restored = render();
            IAUX_EXPECT_TRUE(restored[0] < 30 && restored[1] > 220 && restored[2] < 30);
        }
    };

    IAUX_EXPECT_TRUE(view.isSkyBoxVisible());

    project.load(projectFile, iProject::iMode::Edit);
    check(120.0);
    auto sky = findSky();
    if (sky != nullptr)
    {
        sky->setBoxSize(300.0);
    }
    if (gpu._available)
    {
        getSkyBoxTestDictionary().setAlias(resources.getResourceID("igor_shader_material_skybox"), "");
    }
    project.save();

    project.load(projectFile, iProject::iMode::Runtime);
    check(300.0);

    project.load(projectFile, iProject::iMode::Edit);
    check(300.0);
    project.setMode(iProject::iMode::Runtime);
    check(300.0);
    project.setMode(iProject::iMode::Edit);
    check(300.0);

    project.unload();
    if (gpu._available)
    {
        resources.removeSearchPath(iaString(findTerrainEditorFont().parent_path().parent_path().string().c_str()));
        renderer->setRenderTarget();
        renderer->destroyRenderTarget(target);
    }
}

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>

// the viewport lives in mica, which is an executable, so compile it into this test directly
#include "../../tools/mica/src/viewport/Viewport.cpp"
#include "../../tools/mica/src/viewport/camera/CameraArc.cpp"
#include "../../tools/mica/src/viewport/overlay/LightOverlay.cpp"
#include "../../tools/mica/src/viewport/overlay/TransformOverlay.cpp"
#include "../../tools/mica/src/viewport/overlay/EmitterOverlay.cpp"

namespace
{
    struct ViewportSkyBoxWidget
    {
        typedef iWidgetViewportPtr Viewport::*type;
        friend type getViewportSkyBoxAccess(ViewportSkyBoxWidget);
    };

    struct ViewportSkyBoxButton
    {
        typedef iWidgetButtonPtr Viewport::*type;
        friend type getViewportSkyBoxAccess(ViewportSkyBoxButton);
    };

    template <typename Tag, typename Tag::type Member>
    struct ViewportSkyBoxAccess
    {
        friend typename Tag::type getViewportSkyBoxAccess(Tag)
        {
            return Member;
        }
    };

    template struct ViewportSkyBoxAccess<ViewportSkyBoxWidget, &Viewport::_viewportScene>;
    template struct ViewportSkyBoxAccess<ViewportSkyBoxButton, &Viewport::_buttonSkyBox>;
}

IAUX_TEST(SkyBoxControlTests, ViewportToggleOnlyHidesSkyBoxInEditMode)
{
    if (std::getenv("IGOR_VIEWPORT_SKYBOX_TEST_SUBPROCESS") == nullptr)
    {
        fflush(nullptr);
        const pid_t pid = fork();
        if (pid == 0)
        {
            setenv("IGOR_VIEWPORT_SKYBOX_TEST_SUBPROCESS", "1", 1);
            execl("/proc/self/exe", "igorTest", "--filter", "SkyBoxControlTests.ViewportToggleOnlyHidesSkyBoxInEditMode", static_cast<char *>(nullptr));
            _exit(127);
        }
        int status = 0;
        pid_t waited = -1;
        if (pid > 0)
        {
            do
            {
                waited = waitpid(pid, &status, 0);
            } while (waited < 0 && errno == EINTR);
        }
        IAUX_EXPECT_TRUE(waited > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0);
        return;
    }

    TerrainEditorTestGPU gpu;
    PropertiesTaskManagerGuard taskManager;
    TerrainEditorTestScope scope(gpu._available ? &gpu : nullptr, false);
    scope.ensure<iClipboard>();
    scope.ensure<iActionManager>();
    SkyBoxTestResources textures;
    auto &resources = iResourceManager::getInstance();
    auto &project = iProject::getInstance();
    if (project.isLoaded())
    {
        project.unload();
    }

    const auto dir = textures._dir / "project";
    std::filesystem::create_directories(dir);
    std::filesystem::copy_file(textures._dir / "first.png", dir / "sky.png");
    {
        std::ofstream(dir / "resource_dictionary.json") << R"([
            {"alias": "sky_test_texture", "id": "1234-5678-9abc-def0", "source": "sky.png"},
            {"alias": "sky_test_scene", "id": "1234-5678-9abc-def1", "source": "main.scene"}
        ])";
        std::ofstream(dir / "project_config.project") << R"({
            "projectName": "Sky Box Test",
            "projectScene": {
                "id": "1234-5678-9abc-def2",
                "systems": ["igor_transform_system", "igor_camera_system", "igor_mesh_render_system"]
            },
            "scenes": [{"active": true, "id": "1234-5678-9abc-def1", "name": "main"}]
        })";
        std::ofstream(dir / "main.scene") << R"({
            "entityScene": {
                "entities": [
                    {
                        "active": true,
                        "id": "1234-5678-9abc-def3",
                        "name": "sky",
                        "components": [{"componentType": "skyBox", "texture": "1234-5678-9abc-def0", "boxSize": 120.0}]
                    },
                    {
                        "active": true,
                        "id": "1234-5678-9abc-def4",
                        "name": "camera",
                        "components": [{"clearColor":{"a":1.0,"b":0.4000000059604645,"g":0.4000000059604645,"r":0.4000000059604645},"clearColorActive":true,"clearDepth":1.0,"clearDepthActive":true,"clipFar":10000.0,"clipNear":0.009999999776482582,"componentType":"camera","fov":45.0,"orthoBottom":-1.0,"orthoLeft":-1.0,"orthoRight":1.0,"orthoTop":1.0,"perspective":true,"viewport":{"height":1.0,"width":1.0,"x":0.0,"y":0.0}},{"componentType":"transform","orientation":{"x":0.0,"y":0.0,"z":0.0},"position":{"x":0.0,"y":0.0,"z":0.0},"scale":{"x":1.0,"y":1.0,"z":1.0}}]
                    }
                ],
                "id": "1234-5678-9abc-def5",
                "name": "main"
            }
        })";
    }

    const iaString projectFile((dir / "project_config.project").string().c_str());
    iRenderer *renderer = nullptr;
    iRenderTargetID target = DEFAULT_RENDER_TARGET;
    if (gpu._available)
    {
        scope.ensure<iRenderer>();
        renderer = &iRenderer::getInstance();
        target = renderer->createRenderTarget(64, 64, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
        renderer->setRenderTarget(target);
        resources.addSearchPath(iaString(findTerrainEditorFont().parent_path().parent_path().string().c_str()));
    }

    Viewport *viewport = new Viewport();
    viewport->setVisible(true);
    iWidgetViewportPtr widget = viewport->*getViewportSkyBoxAccess(ViewportSkyBoxWidget());
    iWidgetButtonPtr button = viewport->*getViewportSkyBoxAccess(ViewportSkyBoxButton());
    iView &view = widget->getView();
    (view.*getTerrainEditorTestAccess(SkyBoxViewWindow()))(iaRectanglei(0, 0, 64, 64));

    iView renderView;
    renderView.setClearColorActive(true);
    renderView.setClearColor(iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
    (renderView.*getTerrainEditorTestAccess(SkyBoxViewWindow()))(iaRectanglei(0, 0, 64, 64));

    auto check = [&](bool expectedSkyBox, bool expectedButton, bool sceneSkyBox = true)
    {
        auto scene = project.getRootScene();
        IAUX_EXPECT_TRUE(scene != nullptr);
        if (scene == nullptr)
        {
            return;
        }
        iEntitySystemModule::getInstance().onUpdate(true);
        (iTimer::getInstance().*getTerrainEditorTestAccess(TerrainEditorTestTimer()))();
        if (gpu._available)
        {
            gpu.execute([]()
            {
                iResourceManager::getInstance().flush(iResourceCacheMode::DontCache);
            });
        }
        else
        {
            resources.flush(iResourceCacheMode::DontCache);
        }
        (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
        view.setScene(scene);
        renderView.setScene(scene);
        iEntitySystemModule::getInstance().onUpdate(true);
        (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();

        IAUX_EXPECT_EQUAL(button->isChecked(), expectedButton);
        IAUX_EXPECT_EQUAL(view.isSkyBoxVisible(), expectedSkyBox);

        if (gpu._available)
        {
            useCurrentContextSkyBoxShader();
            renderer->setRenderTarget(target);
            renderer->setViewport(0, 0, 64, 64);
            renderer->clearColorBuffer(iaColor4f(0.0f, 0.0f, 1.0f, 1.0f));
            renderView.setScene(scene);
            renderView.setSkyBoxVisible(view.isSkyBoxVisible());
            (renderView.*getTerrainEditorTestAccess(SkyBoxViewRender()))();
            renderer->flush();
            uint8 pixel[4] = {0, 0, 0, 0};
            renderer->setRenderTarget(target);
            renderer->readPixels(32, 32, 1, 1, iColorFormat::RGBA, pixel);
            const bool green = pixel[0] < 30 && pixel[1] > 220 && pixel[2] < 30;
            IAUX_EXPECT_EQUAL(green, expectedSkyBox && sceneSkyBox);
        }
    };

    project.load(projectFile, iProject::iMode::Edit);

    auto skyEntity = findSkyBoxTestEntity(project.getRootScene()->getRootEntity(), "sky");
    const auto begin = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - begin < std::chrono::seconds(10))
    {
        auto scene = project.getRootScene();
        (scene->*getTerrainEditorTestAccess(TerrainEditorTestSceneFlush()))();
        skyEntity = findSkyBoxTestEntity(scene->getRootEntity(), "sky");
        if (skyEntity != nullptr && skyEntity->getComponent<iSkyBoxComponent>() != nullptr)
        {
            auto texture = skyEntity->getComponent<iSkyBoxComponent>()->getTexture();
            if (texture != nullptr && (texture->isProcessed() || !gpu._available))
            {
                break;
            }
        }
        (iTimer::getInstance().*getTerrainEditorTestAccess(TerrainEditorTestTimer()))();
        if (gpu._available)
        {
            gpu.execute([]()
            {
                iResourceManager::getInstance().flush(iResourceCacheMode::DontCache);
            });
        }
        else
        {
            resources.flush(iResourceCacheMode::DontCache);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    IAUX_EXPECT_TRUE(skyEntity != nullptr);

    check(true, true);

    button->getClickEvent()(button);
    check(false, false);

    project.setMode(iProject::iMode::Runtime);
    check(true, false);

    button->getClickEvent()(button);
    check(true, true);
    button->getClickEvent()(button);
    check(true, false);

    auto runtimeSky = findSkyBoxTestEntity(project.getRootScene()->getRootEntity(), "sky");
    IAUX_EXPECT_TRUE(runtimeSky != nullptr);
    if (runtimeSky != nullptr)
    {
        runtimeSky->setActive(false);
        check(true, false, false);
        runtimeSky->setActive(true);
        check(true, false);
    }

    project.setMode(iProject::iMode::Edit);
    check(false, false);

    button->getClickEvent()(button);
    check(true, true);
    project.setMode(iProject::iMode::Runtime);
    check(true, true);
    project.setMode(iProject::iMode::Edit);
    check(true, true);

    project.unload();
    if (gpu._available)
    {
        resources.removeSearchPath(iaString(findTerrainEditorFont().parent_path().parent_path().string().c_str()));
        renderer->setRenderTarget();
        renderer->destroyRenderTarget(target);
    }
}
