// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShaderUtils.h>
#include <igor/resources/texture/iPixmap.h>
#include <igor/resources/texture/iTextureFactory.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <vector>

#if defined(__linux__) && __has_include(<EGL/egl.h>)
#define MATERIAL_PREVIEW_TEST_EGL
#include <dlfcn.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "../../../vendor/Glad/include/glad/glad.h"
#endif

using namespace igor;

#ifdef MATERIAL_PREVIEW_TEST_EGL
namespace
{

    __eglMustCastToProperFunctionPointerType (*materialPreviewTestGetProc)(const char *) = nullptr;
    void *materialPreviewTestLoadGL(const char *name)
    {
        return reinterpret_cast<void *>(materialPreviewTestGetProc(name));
    }

    struct MaterialPreviewTestGPU
    {
        void *_library = nullptr;
        EGLDisplay _display = EGL_NO_DISPLAY;
        EGLContext _context = EGL_NO_CONTEXT;
        bool _available = false;

        EGLBoolean (*_terminate)(EGLDisplay) = nullptr;
        EGLBoolean (*_makeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = nullptr;
        EGLBoolean (*_destroyContext)(EGLDisplay, EGLContext) = nullptr;

        template <typename T>
        T symbol(const char *name)
        {
            return reinterpret_cast<T>(dlsym(_library, name));
        }

        MaterialPreviewTestGPU()
        {
            _library = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
            if (_library == nullptr)
            {
                return;
            }

            materialPreviewTestGetProc = symbol<decltype(materialPreviewTestGetProc)>("eglGetProcAddress");
            auto initialize = symbol<decltype(&eglInitialize)>("eglInitialize");
            auto bindAPI = symbol<decltype(&eglBindAPI)>("eglBindAPI");
            auto chooseConfig = symbol<decltype(&eglChooseConfig)>("eglChooseConfig");
            auto createContext = symbol<decltype(&eglCreateContext)>("eglCreateContext");
            _terminate = symbol<decltype(&eglTerminate)>("eglTerminate");
            _makeCurrent = symbol<decltype(&eglMakeCurrent)>("eglMakeCurrent");
            _destroyContext = symbol<decltype(&eglDestroyContext)>("eglDestroyContext");

            if (materialPreviewTestGetProc == nullptr || initialize == nullptr || bindAPI == nullptr ||
                chooseConfig == nullptr || createContext == nullptr || _terminate == nullptr ||
                _makeCurrent == nullptr || _destroyContext == nullptr)
            {
                return;
            }

            auto getDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(materialPreviewTestGetProc("eglGetPlatformDisplayEXT"));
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
            if (_context == EGL_NO_CONTEXT || !_makeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, _context) || !gladLoadGLLoader(materialPreviewTestLoadGL))
            {
                return;
            }

            _available = true;
            iRenderer::setGPUResourcesEnabled(true);
        }

        ~MaterialPreviewTestGPU()
        {
            if (_available)
            {
                if (iRenderer::isInstantiated())
                {
                    iRenderer::getInstance().releaseSceneCopy();
                }
                iRenderer::setGPUResourcesEnabled(false);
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
    };

    /*! headless resources and renderer for material preview tests
     */
    struct MaterialPreviewTestScope
    {
        MaterialPreviewTestGPU _gpu;
        bool _createdConfig = false;
        bool _createdResources = false;
        bool _createdRenderer = false;

        MaterialPreviewTestScope()
        {
            if (!_gpu._available)
            {
                return;
            }
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
                _createdConfig = true;
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
                _createdResources = true;
            }
            if (!iRenderer::isInstantiated())
            {
                iRenderer::createInstance();
                _createdRenderer = true;
            }
            const auto data = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "igor" / "data";
            iShaderUtils::clearMaterialPreviews();
            iResourceManager::getInstance().addSearchPath(iaString(data.string().c_str()));
            iResourceManager::getInstance().loadResourceDictionary("igor_resource_dictionary.json");
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }

        ~MaterialPreviewTestScope()
        {
            if (!_gpu._available)
            {
                return;
            }
            iShaderUtils::clearMaterialPreviews();
            if (_createdRenderer)
            {
                iRenderer::destroyInstance();
            }
            iResourceManager::getInstance().flush(iResourceCacheMode::Free);
            if (_createdResources)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdConfig)
            {
                iConfig::destroyInstance();
            }
        }

        std::vector<iResourceID> _loadedShaders;

        iShaderPtr shader(const char *alias)
        {
            auto &resources = iResourceManager::getInstance();
            iShaderPtr result = resources.loadResource<iShader>(iaString(alias));
            if (result != nullptr && std::find(_loadedShaders.begin(), _loadedShaders.end(), result->getID()) == _loadedShaders.end())
            {
                resources.reloadResource(result->getID());
                _loadedShaders.push_back(result->getID());
            }
            return result;
        }

        iMaterialPtr material(const char *shaderAlias = "igor_shader_material_default")
        {
            iShaderPtr materialShader = shader(shaderAlias);
            iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                               {IGOR_RESOURCE_PARAM_GENERATE, true},
                               {IGOR_RESOURCE_PARAM_SHADER, materialShader},
                               {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free}});
            return iResourceManager::getInstance().loadResource<iMaterial>(param);
        }
    };

    void setMaterialPreviewColor(iMaterialPtr material, float32 r, float32 g, float32 b)
    {
        material->setDiffuse(iaColor3f(r, g, b));
        material->setAmbient(iaColor3f(r * 0.5f, g * 0.5f, b * 0.5f));
        material->setSpecular(iaColor3f(0.0f, 0.0f, 0.0f));
    }

    const uint8 *materialPreviewPixel(iPixmapPtr pixmap, uint32 x, uint32 y)
    {
        return pixmap->getData() + (y * pixmap->getWidth() + x) * 4;
    }
}

IAUX_TEST(MaterialPreviewTests, RedMaterialRendersSphereAndChangedColorRendersAgain)
{
    MaterialPreviewTestScope scope;
    IAUX_EXPECT_TRUE(scope._gpu._available);
    if (!scope._gpu._available)
    {
        return;
    }
    iMaterialPtr material = scope.material();
    IAUX_EXPECT_TRUE(material != nullptr);
    if (material == nullptr)
    {
        return;
    }
    setMaterialPreviewColor(material, 1.0f, 0.0f, 0.0f);

    const uint32 size = 128;
    iPixmapPtr red = iShaderUtils::materialToPixmap(material, size, size);
    IAUX_EXPECT_TRUE(red != nullptr);
    if (red == nullptr)
    {
        return;
    }

    const uint8 *center = materialPreviewPixel(red, 64, 64);
    const uint8 *corner = materialPreviewPixel(red, 2, 2);
    IAUX_EXPECT_TRUE(corner[3] == 255);
    IAUX_EXPECT_TRUE(std::abs(int32(corner[0]) - int32(corner[1])) <= 8 && std::abs(int32(corner[1]) - int32(corner[2])) <= 8);

    int32 redPixels = 0;
    for (uint32 y = 0; y < size; ++y)
    {
        for (uint32 x = 0; x < size; ++x)
        {
            const uint8 *c = materialPreviewPixel(red, x, y);
            if (c[0] > c[1] + 30 && c[0] > c[2] + 30)
            {
                redPixels++;
            }
        }
    }
    IAUX_EXPECT_TRUE(center[0] > center[1] + 60 && center[0] > center[2] + 60);
    IAUX_EXPECT_TRUE(redPixels > 7000 && redPixels < 12500);

    setMaterialPreviewColor(material, 0.0f, 1.0f, 0.0f);
    iPixmapPtr green = iShaderUtils::materialToPixmap(material, size, size);
    IAUX_EXPECT_TRUE(green != nullptr);
    if (green != nullptr)
    {
        const uint8 *changed = materialPreviewPixel(green, 64, 64);
        IAUX_EXPECT_TRUE(changed[1] > changed[0] + 60 && changed[1] > changed[2] + 60);
        IAUX_EXPECT_TRUE(std::memcmp(materialPreviewPixel(green, 2, 2), corner, 4) == 0);
    }
}

IAUX_TEST(MaterialPreviewTests, CachedPreviewUpdatesOnlyWhenMaterialChanges)
{
    MaterialPreviewTestScope scope;
    IAUX_EXPECT_TRUE(scope._gpu._available);
    if (!scope._gpu._available)
    {
        return;
    }

    iMaterialPtr material = scope.material();
    setMaterialPreviewColor(material, 1.0f, 0.0f, 0.0f);
    iRenderer &renderer = iRenderer::getInstance();

    const iRenderTargetID outer = renderer.createRenderTarget(32, 32, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, false);
    renderer.setRenderTarget(outer);
    renderer.setViewport(1, 2, 30, 28);
    iaMatrixd outerView;
    outerView.translate(1.0, 2.0, 3.0);
    renderer.setViewMatrix(outerView);
    renderer.setDirectionalLight(0, iaVector3d(0.0, 0.0, -1.0));
    renderer.setLightDiffuse(0, iaColor3f(0.1f, 0.2f, 0.3f));

    auto center = [](iTexturePtr texture) -> std::vector<int32>
    {
        std::vector<int32> result(4, -1);
        if (texture == nullptr)
        {
            return result;
        }
        std::vector<uint8> pixels(static_cast<size_t>(texture->getWidth()) * texture->getHeight() * 4, 0);
        texture->bind(0);
        GLint id = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &id);
        if (id != 0)
        {
            glGetTextureImage(static_cast<GLuint>(id), 0, GL_RGBA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size()), pixels.data());
            const size_t offset = (static_cast<size_t>(texture->getHeight() / 2) * texture->getWidth() + texture->getWidth() / 2) * 4;
            for (size_t i = 0; i < 4; ++i)
            {
                result[i] = pixels[offset + i];
            }
        }
        return result;
    };

    iTexturePtr preview = iShaderUtils::getMaterialPreview(material);
    IAUX_EXPECT_TRUE(preview != nullptr);
    if (preview != nullptr)
    {
        std::vector<int32> c = center(preview);
        IAUX_EXPECT_TRUE(c[0] > c[1] + 60 && c[0] > c[2] + 60);
        IAUX_EXPECT_TRUE(renderer.getRenderTarget() == outer);
        IAUX_EXPECT_TRUE(renderer.getViewMatrix() == outerView);
        IAUX_EXPECT_EQUAL(renderer.getViewport()._x, 1);
        IAUX_EXPECT_EQUAL(renderer.getViewport()._width, 30);

        uint64 revision = preview->getRevision();
        const uint32 drawCalls = renderer.getStats()._drawCalls;
        for (int i = 0; i < 5; ++i)
        {
            IAUX_EXPECT_TRUE(iShaderUtils::getMaterialPreview(material, true) == preview);
        }
        IAUX_EXPECT_EQUAL(preview->getRevision(), revision);
        IAUX_EXPECT_EQUAL(renderer.getStats()._drawCalls, drawCalls);

        setMaterialPreviewColor(material, 0.0f, 1.0f, 0.0f);
        iTexturePtr changed = iShaderUtils::getMaterialPreview(material);
        IAUX_EXPECT_TRUE(changed == preview);
        IAUX_EXPECT_TRUE(preview->getRevision() != revision);
        c = center(preview);
        IAUX_EXPECT_TRUE(c[1] > c[0] + 60 && c[1] > c[2] + 60);

        setMaterialPreviewColor(material, 1.0f, 1.0f, 1.0f);
        std::vector<uint8> bluePixels(4 * 4 * 4, 255);
        for (size_t i = 0; i < 16; ++i)
        {
            bluePixels[i * 4] = 0;
            bluePixels[i * 4 + 1] = 0;
        }
        iParameters textureParams({{IGOR_RESOURCE_PARAM_ID, iaUUID()},
                                   {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                                   {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free},
                                   {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal},
                                   {IGOR_RESOURCE_PARAM_PIXMAP, iPixmap::createPixmap(4, 4, iColorFormat::RGBA, bluePixels.data())}});
        iTexturePtr blue = iResourceManager::getInstance().loadResource<iTexture>(textureParams);
        IAUX_EXPECT_TRUE(blue != nullptr);

        material->setTexture(blue, 0);
        for (const char *alias : {"igor_shader_material_default_textured", "igor_shader_material_instancing_textured"})
        {
            revision = preview->getRevision();
            material->setShader(scope.shader(alias));
            iShaderUtils::getMaterialPreview(material);
            IAUX_EXPECT_TRUE(preview->getRevision() != revision);
            c = center(preview);
            IAUX_EXPECT_TRUE(c[2] > c[0] + 60 && c[2] > c[1] + 60);
        }

        if (blue != nullptr)
        {
            std::vector<uint8> redPixels(4 * 4 * 4, 0);
            for (size_t i = 0; i < 16; ++i)
            {
                redPixels[i * 4] = 255;
                redPixels[i * 4 + 3] = 255;
            }
            revision = preview->getRevision();
            iTextureFactory::pixmapToTexture(iPixmap::createPixmap(4, 4, iColorFormat::RGBA, redPixels.data()), blue);
            iShaderUtils::getMaterialPreview(material);
            IAUX_EXPECT_TRUE(preview->getRevision() != revision);
            c = center(preview);
            IAUX_EXPECT_TRUE(c[0] > c[1] + 60 && c[0] > c[2] + 60);
        }
    }

    preview = nullptr;
    renderer.setRenderTarget(DEFAULT_RENDER_TARGET);
    renderer.destroyRenderTarget(outer);
}

IAUX_TEST(MaterialPreviewTests, DeferredPreviewsFinishOnLaterFrames)
{
    MaterialPreviewTestScope scope;
    IAUX_EXPECT_TRUE(scope._gpu._available);
    if (!scope._gpu._available)
    {
        return;
    }

    std::vector<iMaterialPtr> materials;
    for (int i = 0; i < 5; ++i)
    {
        materials.push_back(scope.material());
    }

    iShaderUtils::beginPreviewFrame();
    int32 rendered = 0;
    for (auto &material : materials)
    {
        if (iShaderUtils::getMaterialPreview(material, true) != nullptr)
        {
            rendered++;
        }
    }
    IAUX_EXPECT_TRUE(rendered >= 1 && rendered < static_cast<int32>(materials.size()));

    for (int frame = 0; frame < 5; ++frame)
    {
        iShaderUtils::beginPreviewFrame();
        for (auto &material : materials)
        {
            iShaderUtils::getMaterialPreview(material, true);
        }
    }
    for (auto &material : materials)
    {
        IAUX_EXPECT_TRUE(iShaderUtils::getMaterialPreview(material, false) != nullptr);
    }
}
#endif
