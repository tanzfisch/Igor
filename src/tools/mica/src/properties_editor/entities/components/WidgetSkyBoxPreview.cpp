// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "WidgetSkyBoxPreview.h"

#include <igor/renderer/iRenderer.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/texture/iPixmap.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace
{
    const uint32 PREVIEW_WIDTH = 256;
    const uint32 PREVIEW_HEIGHT = 192;
}

WidgetSkyBoxPreview::WidgetSkyBoxPreview(const iWidgetPtr parent)
    : iWidgetPicture(parent)
{
    setKeepAspectRatio(false);
    setMinSize(PREVIEW_WIDTH, PREVIEW_HEIGHT);
    setMaxSize(PREVIEW_WIDTH, PREVIEW_HEIGHT);
    setHorizontalAlignment(iHorizontalAlignment::Center);
    setVerticalAlignment(iVerticalAlignment::Top);
    setTooltip("Drag with the left mouse button to look around inside the sky box.");
}

void WidgetSkyBoxPreview::setSkyBoxTexture(iTexturePtr texture)
{
    if (_skyBoxTexture == texture)
    {
        return;
    }

    _skyBoxTexture = texture;
    _dirty = true;
    setTexture(iTexturePtr());
}

void WidgetSkyBoxPreview::setOrientation(float64 yaw, float64 pitch)
{
    const float64 maxPitch = 1.55;
    if (!std::isfinite(yaw) || !std::isfinite(pitch))
    {
        return;
    }

    _yaw = std::remainder(yaw, 2.0 * M_PI);
    _pitch = std::clamp(pitch, -maxPitch, maxPitch);
    _dirty = true;
}

float64 WidgetSkyBoxPreview::getYaw() const
{
    return _yaw;
}

float64 WidgetSkyBoxPreview::getPitch() const
{
    return _pitch;
}

void WidgetSkyBoxPreview::renderPreview()
{
    iRenderer &renderer = iRenderer::getInstance();

    if (_skyBox == nullptr)
    {
        iShaderPtr shader = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_skybox");
        if (shader == nullptr || !shader->isValid())
        {
            _dirty = false;
            return;
        }
        _skyBox = std::make_unique<iSkyBox>();
    }
    _skyBox->setTexture(_skyBoxTexture);

    renderer.flush();
    const iRenderTargetID previousTarget = renderer.getRenderTarget();
    const iaRectanglei viewport = renderer.getViewport();
    const iaMatrixd modelMatrix = renderer.getModelMatrix();
    const iaMatrixd viewMatrix = renderer.getViewMatrix();
    const iaMatrixd projectionMatrix = renderer.getProjectionMatrix();
    const iaMatrixd camMatrix = renderer.getCamMatrix();
    const iShaderPtr previousShader = renderer.getMaterial();
    const bool wireframeEnabled = renderer.isWireframeEnabled();

    const iRenderTargetID target = renderer.createRenderTarget(PREVIEW_WIDTH, PREVIEW_HEIGHT, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, false);
    _dirty = false;
    if (target == DEFAULT_RENDER_TARGET)
    {
        return;
    }

    renderer.setRenderTarget(target);
    renderer.setViewport(0, 0, PREVIEW_WIDTH, PREVIEW_HEIGHT);
    renderer.clearColorBuffer(iaColor4f(0.0f, 0.0f, 0.0f, 1.0f));
    renderer.setWireframeEnabled(false);

    const iaVector3d direction(std::sin(_yaw) * std::cos(_pitch), std::sin(_pitch), -std::cos(_yaw) * std::cos(_pitch));
    const iaVector3d up(-std::sin(_yaw) * std::sin(_pitch), std::cos(_pitch), std::cos(_yaw) * std::sin(_pitch));
    iaMatrixd view;
    view.lookAt(iaVector3d(0.0, 0.0, 0.0), direction, up);
    renderer.setViewMatrixFromCam(iaMatrixd());
    renderer.setViewMatrix(view);
    renderer.setPerspective(80.0, 0.1, 100.0, static_cast<float64>(PREVIEW_WIDTH) / static_cast<float64>(PREVIEW_HEIGHT));
    _skyBox->render();
    renderer.flush();

    std::vector<uint8> pixels(PREVIEW_WIDTH * PREVIEW_HEIGHT * 4);
    renderer.readPixels(0, 0, PREVIEW_WIDTH, PREVIEW_HEIGHT, iColorFormat::RGBA, pixels.data());

    renderer.setRenderTarget(previousTarget);
    renderer.destroyRenderTarget(target);

    iPixmapPtr pixmap = iPixmap::createPixmap(PREVIEW_WIDTH, PREVIEW_HEIGHT, iColorFormat::RGBA);
    const size_t rowSize = PREVIEW_WIDTH * 4;
    for (uint32 y = 0; y < PREVIEW_HEIGHT; ++y)
    {
        uint8 *row = pixmap->getData() + y * rowSize;
        std::memcpy(row, pixels.data() + (PREVIEW_HEIGHT - 1 - y) * rowSize, rowSize);
        for (uint32 x = 0; x < PREVIEW_WIDTH; ++x)
        {
            row[x * 4 + 3] = 255;
        }
    }

    if (_previewTexture == nullptr)
    {
        iParameters params({{IGOR_RESOURCE_PARAM_ID, iaUUID()},
                            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free},
                            {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal},
                            {IGOR_RESOURCE_PARAM_PIXMAP, pixmap}});
        _previewTexture = iResourceManager::getInstance().loadResource<iTexture>(params);
    }
    else
    {
        iTextureFactory::pixmapToTexture(pixmap, _previewTexture);
    }
    setTexture(_previewTexture);

    renderer.setViewMatrixFromCam(camMatrix);
    renderer.setViewMatrix(viewMatrix);
    renderer.setWireframeEnabled(wireframeEnabled);
    renderer.setModelMatrix(modelMatrix);
    renderer.setProjectionMatrix(projectionMatrix);
    renderer.setViewport(viewport);
    if (previousShader != nullptr)
    {
        renderer.setShader(previousShader);
    }
}

void WidgetSkyBoxPreview::draw()
{
    if (!isVisible())
    {
        return;
    }

    if (_dirty &&
        _skyBoxTexture != nullptr &&
        _skyBoxTexture->isValid() &&
        _skyBoxTexture->isProcessed() &&
        iRenderer::isInstantiated() &&
        iRenderer::isGPUResourcesEnabled())
    {
        renderPreview();
    }

    iWidgetManager::getInstance().getTheme()->draw(this);
}

bool WidgetSkyBoxPreview::onMouseKeyDown(const iEventMouseKeyDown &event)
{
    if (isEnabled() &&
        isMouseOver() &&
        event.getKey() == iKeyCode::MouseLeft &&
        _skyBoxTexture != nullptr)
    {
        _dragging = true;
        _lastDragPos = event.getPosition();
        _trackMouseButton = iMouse::isInstantiated() && iMouse::getInstance().getLeftButton();
        return true;
    }

    return iWidgetPicture::onMouseKeyDown(event);
}

bool WidgetSkyBoxPreview::onMouseKeyUp(const iEventMouseKeyUp &event)
{
    if (_dragging && event.getKey() == iKeyCode::MouseLeft)
    {
        _dragging = false;
        return true;
    }

    return iWidgetPicture::onMouseKeyUp(event);
}

void WidgetSkyBoxPreview::onMouseMove(const iEventMouseMove &event)
{
    iWidgetPicture::onMouseMove(event);

    if (!_dragging)
    {
        return;
    }

    if (!isEnabled() ||
        !isVisible() ||
        (_trackMouseButton && (!iMouse::isInstantiated() || !iMouse::getInstance().getLeftButton())))
    {
        _dragging = false;
        return;
    }

    const iaVector2f position = event.getPosition();
    const float64 sensitivity = 0.008;
    setOrientation(_yaw - (position._x - _lastDragPos._x) * sensitivity,
                   _pitch + (position._y - _lastDragPos._y) * sensitivity);
    _lastDragPos = position;
}
