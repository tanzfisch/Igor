// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/shader/iShaderUtils.h>

#include <igor/resources/iResourceManager.h>
#include <igor/resources/mesh/iMeshBuilderUtils.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/texture/iTextureFactory.h>

#include <iaux/data/iaConvert.h>
using namespace iaux;

#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace igor
{
    namespace
    {
        const uint32 PREVIEW_SIZE = 256;
        const size_t PREVIEW_CACHE_LIMIT = 128;
        const uint32 PREVIEW_RENDERS_PER_FRAME = 2;
        const float64 PREVIEW_FRAME_BUDGET = 8.0;

        struct PreviewTextureState
        {
            uint32 _unit = 0;
            const iTexture *_texture = nullptr;
            uint64 _revision = 0;
            bool _processed = false;
            bool _fallback = false;

            bool operator==(const PreviewTextureState &other) const
            {
                return _unit == other._unit && _texture == other._texture && _revision == other._revision &&
                       _processed == other._processed && _fallback == other._fallback;
            }
        };

        struct PreviewState
        {
            const iShader *_shader = nullptr;
            std::weak_ptr<iShader> _shaderWeak;
            const iShaderProgram *_program = nullptr;
            std::weak_ptr<iShaderProgram> _programWeak;
            std::array<iRenderStateValue, RENDER_STATE_COUNT> _renderStates{};
            iaColor3f _ambient;
            iaColor3f _diffuse;
            iaColor3f _specular;
            iaColor3f _emissive;
            float32 _shininess = 0.0f;
            float32 _alpha = 1.0f;
            iaVector2f _tiling;
            bool _velocityOriented = false;
            std::vector<PreviewTextureState> _textures;

            bool operator==(const PreviewState &other) const
            {
                return _shader == other._shader && _program == other._program && _renderStates == other._renderStates &&
                       _ambient == other._ambient && _diffuse == other._diffuse && _specular == other._specular &&
                       _emissive == other._emissive && _shininess == other._shininess && _alpha == other._alpha &&
                       _tiling == other._tiling && _velocityOriented == other._velocityOriented && _textures == other._textures;
            }
        };

        struct PreviewEntry
        {
            std::weak_ptr<iMaterial> _material;
            PreviewState _state;
            iTexturePtr _texture;
            uint64 _lastUsed = 0;
        };

        struct PreviewCache
        {
            std::unordered_map<const iMaterial *, PreviewEntry> _entries;
            iMeshPtr _sphere;
            iMeshPtr _texturedSphere;
            uint64 _clock = 0;
            uint32 _frameRenders = 0;
            float64 _frameTime = 0.0;
            std::chrono::steady_clock::time_point _frameStart;
        };

        PreviewCache &previewCache()
        {
            static PreviewCache cache;
            return cache;
        }

        PreviewState captureState(const iMaterialPtr &material)
        {
            PreviewState state;
            const iShaderPtr shader = material->getShader();
            if (shader != nullptr)
            {
                state._shader = shader.get();
                state._shaderWeak = shader;
                const iShaderProgramPtr program = shader->getShaderProgram();
                state._program = program.get();
                state._programWeak = program;
                for (uint32 i = 0; i < RENDER_STATE_COUNT; ++i)
                {
                    state._renderStates[i] = shader->getRenderState(static_cast<iRenderState>(i));
                }
            }
            state._ambient = material->getAmbient();
            state._diffuse = material->getDiffuse();
            state._specular = material->getSpecular();
            state._emissive = material->getEmissive();
            state._shininess = material->getShininess();
            state._alpha = material->getAlpha();
            state._tiling = material->getTiling();
            state._velocityOriented = material->isVelocityOriented();
            state._textures.reserve(material->getTextures().size());
            for (const auto &pair : material->getTextures())
            {
                PreviewTextureState texture;
                texture._unit = pair.first;
                if (pair.second != nullptr)
                {
                    texture._texture = pair.second.get();
                    texture._revision = pair.second->getRevision();
                    texture._processed = pair.second->isProcessed();
                    texture._fallback = pair.second->useFallback();
                }
                state._textures.push_back(texture);
            }
            return state;
        }

        iMeshPtr createSphere(bool texCoords)
        {
            iMeshBuilder meshBuilder;
            iMeshBuilderUtils::addSphere(meshBuilder, 0.5, 32, texCoords);
            meshBuilder.calcNormals(true);
            return meshBuilder.createMesh();
        }
    }

    iPixmapPtr iShaderUtils::materialToPixmap(iMaterialPtr material, uint32 width, uint32 height)
    {
        if (material == nullptr || width == 0 || height == 0 ||
            !iRenderer::isInstantiated() || !iRenderer::isGPUResourcesEnabled())
        {
            return nullptr;
        }

        const iShaderPtr shader = material->getShader();
        if (shader == nullptr || !shader->isValid())
        {
            return nullptr;
        }

        iRenderer &renderer = iRenderer::getInstance();
        renderer.flush();

        const iRenderTargetID previousTarget = renderer.getRenderTarget();
        const iaRectanglei viewport = renderer.getViewport();
        const iaMatrixd projectionMatrix = renderer.getProjectionMatrix();
        const iaMatrixd modelMatrix = renderer.getModelMatrix();
        const iaMatrixd viewMatrix = renderer.getViewMatrix();
        const iaMatrixd camMatrix = renderer.getCamMatrix();
        const iShaderPtr previousShader = renderer.getMaterial();
        const bool wireframeEnabled = renderer.isWireframeEnabled();
        const float32 nearPlane = renderer.getNearPlane();
        const float32 farPlane = renderer.getFarPlane();

        const iRenderTargetID renderTarget = renderer.createRenderTarget(width, height, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
        if (renderTarget == DEFAULT_RENDER_TARGET)
        {
            return nullptr;
        }

        const bool instanced = shader->getRenderState(iRenderState::Instanced) == iRenderStateValue::On;
        bool texCoords = material->hasTextures();
        if (instanced)
        {
            texCoords = shader->hasTextureUnit(0);
        }
        else
        {
            for (uint32 i = 0; i < 4 && !texCoords; ++i)
            {
                texCoords = shader->hasTextureUnit(i);
            }
        }

        PreviewCache &cache = previewCache();
        iMeshPtr &sphere = texCoords ? cache._texturedSphere : cache._sphere;
        if (sphere == nullptr)
        {
            sphere = createSphere(texCoords);
        }

        renderer.setRenderTarget(renderTarget);
        renderer.setViewport(0, 0, width, height);
        const iaColor4f background(0.22f, 0.22f, 0.22f, 1.0f);
        renderer.clearColorBuffer(background);
        renderer.clearDepthBuffer(1.0f);
        renderer.setWireframeEnabled(false);
        renderer.setViewMatrixFromCam(iaMatrixd());
        renderer.setViewMatrix(iaMatrixd());
        renderer.setPerspective(45.0, 0.1, 10.0, static_cast<float64>(width) / static_cast<float64>(height));

        renderer.pushPreviewLight();

        iaMatrixd matrix;
        matrix.translate(0, 0, -1.45);
        renderer.setModelMatrix(matrix);
        renderer.setShader(shader);

        if (instanced)
        {
            iaMatrixf matrixf;
            iaConvert::convert(matrix, matrixf);
            iInstancingBufferPtr instancingBuffer = iInstancingBuffer::create(std::vector<iBufferLayoutEntry>{{iShaderDataType::Matrix4x4}});
            instancingBuffer->addInstance(sizeof(iaMatrixf), matrixf.getData());
            renderer.drawMeshInstanced(sphere, instancingBuffer, material);
        }
        else
        {
            renderer.drawMesh(sphere, material);
        }

        renderer.flush();
        std::vector<uint8> pixels(static_cast<size_t>(width) * height * 4);
        renderer.readPixels(0, 0, width, height, iColorFormat::RGBA, pixels.data());

        renderer.popPreviewLight();
        renderer.setRenderTarget(previousTarget);
        renderer.destroyRenderTarget(renderTarget);
        renderer.setViewMatrixFromCam(camMatrix);
        renderer.setViewMatrix(viewMatrix);
        renderer.setWireframeEnabled(wireframeEnabled);
        renderer.setModelMatrix(modelMatrix);
        if (previousShader != nullptr)
        {
            renderer.setShader(previousShader);
        }
        else
        {
            renderer.setShader(renderer.getDefaultShader());
        }
        renderer.setViewport(viewport);
        renderer.restoreClipPlanes(nearPlane, farPlane);
        renderer.setProjectionMatrix(projectionMatrix);

        iPixmapPtr pixmap = iPixmap::createPixmap(width, height, iColorFormat::RGBA);
        const size_t rowSize = static_cast<size_t>(width) * 4;
        const uint8 bg[3] = {56, 56, 56};
        for (uint32 y = 0; y < height; ++y)
        {
            uint8 *row = pixmap->getData() + y * rowSize;
            std::memcpy(row, pixels.data() + (height - 1 - y) * rowSize, rowSize);
            for (uint32 x = 0; x < width; ++x)
            {
                uint8 *pixel = row + x * 4;
                if (pixel[3] != 255)
                {
                    if (shader->getRenderState(iRenderState::Blend) != iRenderStateValue::On)
                    {
                        const uint32 alpha = pixel[3];
                        for (uint32 c = 0; c < 3; ++c)
                        {
                            pixel[c] = static_cast<uint8>((pixel[c] * alpha + bg[c] * (255 - alpha)) / 255);
                        }
                    }
                }
                pixel[3] = 255;
            }
        }

        return pixmap;
    }

    iMaterialPtr iShaderUtils::createShaderPreviewMaterial(iShaderPtr shader)
    {
        if (shader == nullptr)
        {
            return nullptr;
        }
        iParameters param({
            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
            {IGOR_RESOURCE_PARAM_GENERATE, true},
            {IGOR_RESOURCE_PARAM_SHADER, shader},
            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free},
            {IGOR_RESOURCE_PARAM_AMBIENT, iaColor3f(0.5f, 0.5f, 0.5f)},
            {IGOR_RESOURCE_PARAM_DIFFUSE, iaColor3f(0.5f, 0.5f, 0.5f)},
            {IGOR_RESOURCE_PARAM_SPECULAR, iaColor3f(0.5f, 0.5f, 0.5f)},
            {IGOR_RESOURCE_PARAM_EMISSIVE, iaColor3f(0.0f, 0.0f, 0.0f)},
            {IGOR_RESOURCE_PARAM_ALPHA, 1.0f},
        });
        return iResourceManager::getInstance().loadResource<iMaterial>(param);
    }

    iPixmapPtr iShaderUtils::shaderToPixmap(iShaderPtr shader, uint32 width, uint32 height)
    {
        if (shader == nullptr)
        {
            return nullptr;
        }
        return materialToPixmap(createShaderPreviewMaterial(shader), width, height);
    }

    iTexturePtr iShaderUtils::getMaterialPreview(const iMaterialPtr &material, bool allowDefer)
    {
        if (material == nullptr || !material->isValid() || material->getShader() == nullptr || !material->getShader()->isValid())
        {
            return nullptr;
        }

        if (!iRenderer::isInstantiated() || !iRenderer::isGPUResourcesEnabled())
        {
            return nullptr;
        }

        PreviewCache &cache = previewCache();
        cache._clock++;

        auto iter = cache._entries.find(material.get());
        if (iter != cache._entries.end())
        {
            const iMaterialPtr existing = iter->second._material.lock();
            if (existing != material)
            {
                cache._entries.erase(iter);
                iter = cache._entries.end();
            }
        }

        const PreviewState state = captureState(material);
        if (iter != cache._entries.end())
        {
            iter->second._lastUsed = cache._clock;
            const PreviewState &previous = iter->second._state;
            if (previous == state &&
                !previous._shaderWeak.owner_before(state._shaderWeak) &&
                !state._shaderWeak.owner_before(previous._shaderWeak) &&
                !previous._programWeak.owner_before(state._programWeak) &&
                !state._programWeak.owner_before(previous._programWeak))
            {
                return iter->second._texture;
            }
        }

        const auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration<float64, std::milli>(now - cache._frameStart).count() > 16.0)
        {
            cache._frameStart = now;
            cache._frameRenders = 0;
            cache._frameTime = 0.0;
        }

        if (allowDefer &&
            (cache._frameRenders >= PREVIEW_RENDERS_PER_FRAME || cache._frameTime >= PREVIEW_FRAME_BUDGET))
        {
            return iter != cache._entries.end() ? iter->second._texture : nullptr;
        }

        iPixmapPtr pixmap = materialToPixmap(material, PREVIEW_SIZE, PREVIEW_SIZE);
        if (pixmap == nullptr)
        {
            return nullptr;
        }

        if (iter == cache._entries.end())
        {
            for (auto entry = cache._entries.begin(); entry != cache._entries.end();)
            {
                if (entry->second._material.expired())
                {
                    entry = cache._entries.erase(entry);
                }
                else
                {
                    ++entry;
                }
            }

            if (cache._entries.size() >= PREVIEW_CACHE_LIMIT)
            {
                auto oldest = std::min_element(cache._entries.begin(), cache._entries.end(),
                                               [](const auto &a, const auto &b)
                                               {
                                                   return a.second._lastUsed < b.second._lastUsed;
                                               });
                cache._entries.erase(oldest);
            }

            PreviewEntry entry;
            entry._material = material;
            iter = cache._entries.emplace(material.get(), std::move(entry)).first;
        }

        PreviewEntry &entry = iter->second;
        if (entry._texture == nullptr)
        {
            iParameters params({{IGOR_RESOURCE_PARAM_ID, iaUUID()},
                                {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                                {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free},
                                {IGOR_RESOURCE_PARAM_QUIET, true},
                                {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal},
                                {IGOR_RESOURCE_PARAM_PIXMAP, pixmap}});
            entry._texture = iResourceManager::getInstance().loadResource<iTexture>(params);
        }
        else
        {
            iTextureFactory::pixmapToTexture(pixmap, entry._texture);
        }
        entry._state = state;
        entry._lastUsed = cache._clock;

        cache._frameRenders++;
        cache._frameTime += std::chrono::duration<float64, std::milli>(std::chrono::steady_clock::now() - now).count();
        return entry._texture;
    }

    void iShaderUtils::beginPreviewFrame()
    {
        PreviewCache &cache = previewCache();
        cache._frameStart = std::chrono::steady_clock::now();
        cache._frameRenders = 0;
        cache._frameTime = 0.0;
    }

    void iShaderUtils::clearMaterialPreviews()
    {
        PreviewCache &cache = previewCache();
        cache._entries.clear();
        cache._sphere = nullptr;
        cache._texturedSphere = nullptr;
    }
}
