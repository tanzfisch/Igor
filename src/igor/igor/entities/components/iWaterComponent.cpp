// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iWaterComponent.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/renderer/iRenderer.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/shader/loader/iShaderIO.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/resources/mesh/iMeshBuilder.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    iEntityComponentPtr iWaterComponent::createInstance()
    {
        return new iWaterComponent();
    }

    const iaString &iWaterComponent::getTypeName()
    {
        static const iaString name("igor_water_component");
        return name;
    }

    const iaString &iWaterComponent::getDisplayName()
    {
        static const iaString name("Water");
        return name;
    }

    const iaString &iWaterComponent::getCategory()
    {
        static const iaString category("Environment");
        return category;
    }

    iEntityComponentPtr iWaterComponent::getCopy()
    {
        auto copy = new iWaterComponent();
        copy->_parameters = _parameters;
        copy->_discRadius = _discRadius;
        copy->_radialRings = _radialRings;
        copy->_angularSegments = _angularSegments;
        copy->_radialExponent = _radialExponent;
        copy->_deepColor = _deepColor;
        copy->_shallowColor = _shallowColor;
        copy->_foamColor = _foamColor;
        copy->_colorAbsorptionDistance = _colorAbsorptionDistance;
        copy->_opacityAbsorptionDistance = _opacityAbsorptionDistance;
        copy->_shoreFoamWidth = _shoreFoamWidth;
        copy->_refractionStrength = _refractionStrength;
        copy->_depthVerticalBlend = _depthVerticalBlend;
        copy->_fresnelBias = _fresnelBias;
        copy->_fresnelPower = _fresnelPower;
        copy->_underwaterFogDistance = _underwaterFogDistance;
        copy->_edgeFadeDistance = _edgeFadeDistance;
        copy->_seafloorTintDistance = _seafloorTintDistance;
        copy->_skyReflectionColor = _skyReflectionColor;
        copy->_customSkyReflectionColor = _customSkyReflectionColor;
        return copy;
    }

    void iWaterComponent::setWindSpeed(float64 windSpeed)
    {
        _parameters._windSpeed = windSpeed;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getWindSpeed() const
    {
        return _parameters._windSpeed;
    }

    void iWaterComponent::setWindDirection(float64 windDirection)
    {
        _parameters._windDirection = windDirection;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getWindDirection() const
    {
        return _parameters._windDirection;
    }

    void iWaterComponent::setFetch(float64 fetch)
    {
        _parameters._fetch = fetch;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getFetch() const
    {
        return _parameters._fetch;
    }

    void iWaterComponent::setDepth(float64 depth)
    {
        _parameters._depth = depth;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getDepth() const
    {
        return _parameters._depth;
    }

    void iWaterComponent::setChoppiness(float64 choppiness)
    {
        _parameters._choppiness = choppiness;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getChoppiness() const
    {
        return _parameters._choppiness;
    }

    void iWaterComponent::setAmplitudeScale(float64 amplitudeScale)
    {
        _parameters._amplitudeScale = amplitudeScale;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getAmplitudeScale() const
    {
        return _parameters._amplitudeScale;
    }

    void iWaterComponent::setPatchSize(float64 patchSize)
    {
        _parameters._patchSize = patchSize;
        _spectrumDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getPatchSize() const
    {
        return _parameters._patchSize;
    }

    void iWaterComponent::setResolution(uint32 resolution)
    {
        _parameters._resolution = resolution;
        _spectrumDirty = true;
        increaseVersion();
    }

    uint32 iWaterComponent::getResolution() const
    {
        return _parameters._resolution;
    }

    void iWaterComponent::setDiscRadius(float64 radius)
    {
        _discRadius = radius;
        _meshDirty = true;
        increaseVersion();
    }

    float64 iWaterComponent::getDiscRadius() const
    {
        return _discRadius;
    }

    void iWaterComponent::setRadialRings(uint32 rings)
    {
        _radialRings = rings;
        _meshDirty = true;
        increaseVersion();
    }

    uint32 iWaterComponent::getRadialRings() const
    {
        return _radialRings;
    }

    void iWaterComponent::setAngularSegments(uint32 segments)
    {
        _angularSegments = segments;
        _meshDirty = true;
        increaseVersion();
    }

    uint32 iWaterComponent::getAngularSegments() const
    {
        return _angularSegments;
    }

    void iWaterComponent::setRadialExponent(float64 exponent)
    {
        if (!std::isfinite(exponent))
        {
            return;
        }

        exponent = std::max(1.0, exponent);
        if (exponent != _radialExponent)
        {
            _radialExponent = exponent;
            _meshDirty = true;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getRadialExponent() const
    {
        return _radialExponent;
    }

    void iWaterComponent::setDeepColor(const iaColor3f &color)
    {
        _deepColor = color;
        increaseVersion();
    }

    const iaColor3f &iWaterComponent::getDeepColor() const
    {
        return _deepColor;
    }

    void iWaterComponent::setShallowColor(const iaColor3f &color)
    {
        _shallowColor = color;
        increaseVersion();
    }

    const iaColor3f &iWaterComponent::getShallowColor() const
    {
        return _shallowColor;
    }

    void iWaterComponent::setFoamColor(const iaColor3f &color)
    {
        _foamColor = color;
        increaseVersion();
    }

    const iaColor3f &iWaterComponent::getFoamColor() const
    {
        return _foamColor;
    }

    void iWaterComponent::setColorAbsorptionDistance(float64 distance)
    {
        if (!std::isfinite(distance))
        {
            return;
        }

        distance = std::max(0.01, distance);
        if (distance != _colorAbsorptionDistance)
        {
            _colorAbsorptionDistance = distance;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getColorAbsorptionDistance() const
    {
        return _colorAbsorptionDistance;
    }

    void iWaterComponent::setOpacityAbsorptionDistance(float64 distance)
    {
        if (!std::isfinite(distance))
        {
            return;
        }

        distance = std::max(0.01, distance);
        if (distance != _opacityAbsorptionDistance)
        {
            _opacityAbsorptionDistance = distance;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getOpacityAbsorptionDistance() const
    {
        return _opacityAbsorptionDistance;
    }

    void iWaterComponent::setShoreFoamWidth(float64 width)
    {
        if (!std::isfinite(width))
        {
            return;
        }

        width = std::max(0.0, width);
        if (width != _shoreFoamWidth)
        {
            _shoreFoamWidth = width;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getShoreFoamWidth() const
    {
        return _shoreFoamWidth;
    }

    void iWaterComponent::setRefractionStrength(float64 strength)
    {
        if (!std::isfinite(strength))
        {
            return;
        }

        strength = std::max(0.0, strength);
        if (strength != _refractionStrength)
        {
            _refractionStrength = strength;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getRefractionStrength() const
    {
        return _refractionStrength;
    }

    void iWaterComponent::setDepthVerticalBlend(float64 blend)
    {
        if (!std::isfinite(blend))
        {
            return;
        }

        blend = std::clamp(blend, 0.0, 1.0);
        if (blend != _depthVerticalBlend)
        {
            _depthVerticalBlend = blend;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getDepthVerticalBlend() const
    {
        return _depthVerticalBlend;
    }

    void iWaterComponent::setFresnelBias(float64 bias)
    {
        if (!std::isfinite(bias))
        {
            return;
        }

        bias = std::clamp(bias, 0.0, 1.0);
        if (bias != _fresnelBias)
        {
            _fresnelBias = bias;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getFresnelBias() const
    {
        return _fresnelBias;
    }

    void iWaterComponent::setFresnelPower(float64 power)
    {
        if (!std::isfinite(power))
        {
            return;
        }

        power = std::max(0.01, power);
        if (power != _fresnelPower)
        {
            _fresnelPower = power;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getFresnelPower() const
    {
        return _fresnelPower;
    }

    void iWaterComponent::setUnderwaterFogDistance(float64 distance)
    {
        if (!std::isfinite(distance))
        {
            return;
        }

        distance = std::max(0.01, distance);
        if (distance != _underwaterFogDistance)
        {
            _underwaterFogDistance = distance;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getUnderwaterFogDistance() const
    {
        return _underwaterFogDistance;
    }

    void iWaterComponent::setEdgeFadeDistance(float64 distance)
    {
        if (!std::isfinite(distance))
        {
            return;
        }

        distance = std::max(0.0, distance);
        if (distance != _edgeFadeDistance)
        {
            _edgeFadeDistance = distance;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getEdgeFadeDistance() const
    {
        return _edgeFadeDistance;
    }

    void iWaterComponent::setSeafloorTintDistance(float64 distance)
    {
        if (!std::isfinite(distance))
        {
            return;
        }

        distance = std::max(0.01, distance);
        if (distance != _seafloorTintDistance)
        {
            _seafloorTintDistance = distance;
            increaseVersion();
        }
    }

    float64 iWaterComponent::getSeafloorTintDistance() const
    {
        return _seafloorTintDistance;
    }

    void iWaterComponent::setSkyReflectionColor(const iaColor3f &color)
    {
        if (!std::isfinite(color._r) || !std::isfinite(color._g) || !std::isfinite(color._b))
        {
            return;
        }

        const iaColor3f clamped(std::clamp(color._r, 0.0f, 1.0f),
                                std::clamp(color._g, 0.0f, 1.0f),
                                std::clamp(color._b, 0.0f, 1.0f));
        if (!_customSkyReflectionColor || clamped != _skyReflectionColor)
        {
            _skyReflectionColor = clamped;
            _customSkyReflectionColor = true;
            increaseVersion();
        }
    }

    const iaColor3f &iWaterComponent::getSkyReflectionColor() const
    {
        return _skyReflectionColor;
    }

    bool iWaterComponent::hasCustomSkyReflectionColor() const
    {
        return _customSkyReflectionColor;
    }

    void iWaterComponent::resetSkyReflectionColor()
    {
        if (_customSkyReflectionColor)
        {
            _skyReflectionColor = iaColor3f(0.2f, 0.35f, 0.55f);
            _customSkyReflectionColor = false;
            increaseVersion();
        }
    }

    iTexturePtr iWaterComponent::createSimulationTexture()
    {
        iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_TEXTURE_WIDTH, 1},
                            {IGOR_RESOURCE_PARAM_TEXTURE_HEIGHT, 1},
                            {IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal},
                            {IGOR_RESOURCE_PARAM_TEXTURE_WRAP_MODE, iTextureWrapMode::Repeat}});
        return iResourceManager::getInstance().loadResource<iTexture>(params);
    }

    void iWaterComponent::ensureSimulation()
    {
        if (_simulation == nullptr)
        {
            _simulation = std::make_unique<iOceanSimulation>(_parameters);
            _spectrumDirty = false;
        }
        else if (_spectrumDirty)
        {
            _simulation->setParameters(_parameters);
            _spectrumDirty = false;
        }
    }

    float64 iWaterComponent::sampleHeight(float64 worldX, float64 worldZ)
    {
        ensureSimulation();
        if (_simulation->getParameters()._choppiness == 0.0)
        {
            return _simulation->sampleHeight(worldX, worldZ);
        }
        return _simulation->sampleSurfaceDisplacement(worldX, worldZ)._y;
    }

    iaVector3d iWaterComponent::sampleDisplacement(float64 worldX, float64 worldZ)
    {
        ensureSimulation();
        return _simulation->sampleSurfaceDisplacement(worldX, worldZ);
    }

    float64 iWaterComponent::snapToGrid(float64 coordinate, float64 gridSize)
    {
        return std::floor(coordinate / gridSize + 0.5) * gridSize;
    }

    void iWaterComponent::render(float64 timeSeconds, float64 waterHeightY)
    {
        ensureSimulation();
        _simulation->update(timeSeconds);

        if (_meshDirty || _discMesh == nullptr)
        {
            _discMesh = iOceanSimulation::buildRadialDiscMesh(_discRadius, _radialRings, _angularSegments, _radialExponent);
            _meshDirty = false;
        }

        if (_material == nullptr)
        {
            iShaderPtr waterShader = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_water");
            iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                                {IGOR_RESOURCE_PARAM_GENERATE, true},
                                {IGOR_RESOURCE_PARAM_SHADER, waterShader}});
            _material = iResourceManager::getInstance().loadResource<iMaterial>(params);
        }

        if (_material == nullptr || _material->getShader() == nullptr || _discMesh == nullptr)
        {
            return;
        }

        if (_displacementTexture == nullptr)
        {
            _displacementTexture = createSimulationTexture();
        }
        if (_normalFoamTexture == nullptr)
        {
            _normalFoamTexture = createSimulationTexture();
        }

        iTextureFactory::pixmapToTexture(_simulation->createDisplacementPixmap(), _displacementTexture);
        iTextureFactory::pixmapToTexture(_simulation->createNormalFoamPixmap(), _normalFoamTexture);

        _material->setTexture(_displacementTexture, 0);
        _material->setTexture(_normalFoamTexture, 1);
        _material->setAmbient(_deepColor);
        _material->setDiffuse(_shallowColor);
        _material->setSpecular(iaColor3f(1.0f, 1.0f, 1.0f));
        _material->setEmissive(_foamColor);
        _material->setShininess(static_cast<float32>(_parameters._patchSize));
        _material->setAlpha(static_cast<float32>(_simulation->getDisplacementEncodingRange()));

        const iaMatrixd &camMatrix = iRenderer::getInstance().getCamMatrix();
        const iOceanParameters &parameters = _simulation->getParameters();
        const float64 texelSize = std::max(parameters._patchSize, 1.0) / parameters._resolution;
        iaMatrixd model;
        model.translate(iaVector3d(snapToGrid(camMatrix._pos._x, texelSize), waterHeightY, snapToGrid(camMatrix._pos._z, texelSize)));

        iShaderProgramPtr program = _material->getShader()->getShaderProgram();
        if (program != nullptr && program->isValid())
        {
            program->bind();
            if (program->hasUniformLocation("igor_waterDepthParams"))
            {
                program->setFloat4("igor_waterDepthParams",
                                   iaVector4f(static_cast<float32>(_colorAbsorptionDistance),
                                              static_cast<float32>(_opacityAbsorptionDistance),
                                              static_cast<float32>(_shoreFoamWidth),
                                              static_cast<float32>(_refractionStrength)));
            }
            if (program->hasUniformLocation("igor_waterShadingParams"))
            {
                program->setFloat4("igor_waterShadingParams",
                                   iaVector4f(static_cast<float32>(_depthVerticalBlend),
                                              static_cast<float32>(_fresnelBias),
                                              static_cast<float32>(_fresnelPower),
                                              0.0f));
            }
            if (program->hasUniformLocation("igor_waterInverseViewProjection"))
            {
                iRenderer &renderer = iRenderer::getInstance();
                iaMatrixd relativeView = renderer.getViewMatrix();
                relativeView._pos.set(0.0, 0.0, 0.0);
                iaMatrixd inverse = renderer.getProjectionMatrix() * relativeView;
                inverse.invert();
                program->setMatrix("igor_waterInverseViewProjection", inverse.convert<float32>());
            }
        }

        const iaVector3d &cameraPosition = camMatrix._pos;
        const float64 surfaceHeight = waterHeightY + sampleHeight(cameraPosition._x, cameraPosition._z);
        const bool cameraUnderwater = cameraPosition._y < surfaceHeight;

        if (program != nullptr && program->isValid() && program->hasUniformLocation("igor_waterUnderwaterParams"))
        {
            program->setFloat4("igor_waterUnderwaterParams",
                               iaVector4f(cameraUnderwater ? 1.0f : 0.0f,
                                          static_cast<float32>(_underwaterFogDistance),
                                          static_cast<float32>(surfaceHeight - cameraPosition._y),
                                          0.0f));
        }

        iTexturePtr skyTexture;
        if (!cameraUnderwater && getEntity() != nullptr && getEntity()->getScene() != nullptr)
        {
            iSkyBoxSystem *skyBoxSystem = getEntity()->getScene()->getSystem<iSkyBoxSystem>();
            if (skyBoxSystem != nullptr)
            {
                skyTexture = skyBoxSystem->getActiveTexture();
            }
        }
        if (skyTexture != nullptr)
        {
            _material->setTexture(skyTexture, 2);
        }
        else if (_material->hasTextureUnit(2))
        {
            _material->setTexture(_normalFoamTexture, 2);
        }

        if (program != nullptr && program->isValid())
        {
            if (program->hasUniformLocation("igor_waterTintParams"))
            {
                program->setFloat4("igor_waterTintParams",
                                   iaVector4f(static_cast<float32>(_edgeFadeDistance),
                                              static_cast<float32>(_seafloorTintDistance),
                                              skyTexture != nullptr ? 1.0f : 0.0f,
                                              _customSkyReflectionColor ? 1.0f : 0.0f));
            }
            if (program->hasUniformLocation("igor_waterSkyReflectionColor"))
            {
                program->setFloat3("igor_waterSkyReflectionColor",
                                   iaVector3f(_skyReflectionColor._r, _skyReflectionColor._g, _skyReflectionColor._b));
            }
        }

        iRenderer::getInstance().setModelMatrix(model);
        iRenderer::getInstance().setShader(_material->getShader());
        iRenderer::getInstance().drawMesh(_discMesh, _material);

        if (cameraUnderwater)
        {
            renderUnderwaterFog();
        }
    }

    void iWaterComponent::renderUnderwaterFog()
    {
        if (_underwaterFogMaterial == nullptr)
        {
            const iaString fogShaderPath = iResourceManager::getInstance().resolvePath("shaders/underwater_fog.shader");
            iParameters shaderParams({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_SHADER},
                                      {IGOR_RESOURCE_PARAM_SOURCE, fogShaderPath}});
            iShaderPtr fogShader = iResourceManager::getInstance().loadResource<iShader>(shaderParams);
            if (fogShader != nullptr)
            {
                iShaderIO::read(fogShaderPath, fogShader);
            }
            iParameters params({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                                {IGOR_RESOURCE_PARAM_GENERATE, true},
                                {IGOR_RESOURCE_PARAM_SHADER, fogShader}});
            _underwaterFogMaterial = iResourceManager::getInstance().loadResource<iMaterial>(params);
        }

        if (_underwaterFogMaterial == nullptr || _underwaterFogMaterial->getShader() == nullptr)
        {
            return;
        }

        if (_fullscreenQuad == nullptr)
        {
            iMeshBuilder builder;
            builder.setJoinVertices(false);
            const uint32 v0 = builder.addVertex(iaVector3f(-1.0f, -1.0f, 0.0f));
            const uint32 v1 = builder.addVertex(iaVector3f(1.0f, -1.0f, 0.0f));
            const uint32 v2 = builder.addVertex(iaVector3f(1.0f, 1.0f, 0.0f));
            const uint32 v3 = builder.addVertex(iaVector3f(-1.0f, 1.0f, 0.0f));
            builder.addTriangle(v0, v1, v2);
            builder.addTriangle(v0, v2, v3);
            _fullscreenQuad = builder.createMesh();
        }

        _underwaterFogMaterial->setAmbient(_deepColor);
        _underwaterFogMaterial->setDiffuse(_shallowColor);

        iRenderer &renderer = iRenderer::getInstance();
        iShaderProgramPtr program = _underwaterFogMaterial->getShader()->getShaderProgram();
        if (program != nullptr && program->isValid())
        {
            program->bind();
            if (program->hasUniformLocation("igor_matAmbient"))
            {
                program->setFloat3("igor_matAmbient", iaVector3f(_deepColor._r, _deepColor._g, _deepColor._b));
            }
            if (program->hasUniformLocation("igor_matDiffuse"))
            {
                program->setFloat3("igor_matDiffuse", iaVector3f(_shallowColor._r, _shallowColor._g, _shallowColor._b));
            }
            if (program->hasUniformLocation("igor_waterDepthParams"))
            {
                program->setFloat4("igor_waterDepthParams",
                                   iaVector4f(static_cast<float32>(_colorAbsorptionDistance),
                                              static_cast<float32>(_opacityAbsorptionDistance),
                                              static_cast<float32>(_underwaterFogDistance),
                                              0.0f));
            }
            if (program->hasUniformLocation("igor_waterInverseViewProjection"))
            {
                iaMatrixd relativeView = renderer.getViewMatrix();
                relativeView._pos.set(0.0, 0.0, 0.0);
                iaMatrixd inverse = renderer.getProjectionMatrix() * relativeView;
                inverse.invert();
                program->setMatrix("igor_waterInverseViewProjection", inverse.convert<float32>());
            }
        }

        renderer.invalidateSceneCopy();
        iaMatrixd identity;
        renderer.setModelMatrix(identity);
        renderer.setShader(_underwaterFogMaterial->getShader());
        renderer.drawMesh(_fullscreenQuad, _underwaterFogMaterial);
    }

    std::vector<iaString> iWaterComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Wind: ") + iaString::toString(_parameters._windSpeed) + " m/s Depth: " + iaString::toString(_parameters._depth) + " m");
        return result;
    }
}
