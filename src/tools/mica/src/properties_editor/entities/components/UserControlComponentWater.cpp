// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentWater.h"

#include <igor/entities/components/iWaterComponent.h>

#include <algorithm>
#include <cmath>

UserControlComponentWater::UserControlComponentWater(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iWaterComponent::getDisplayName(), parent)
{
}

void UserControlComponentWater::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    auto addRow = [&](const iaString &name, const iaString &tip) -> iWidgetBoxLayoutPtr
    {
        iWidgetBoxLayoutPtr row = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
        row->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        row->setStretchIndex(1);
        iWidgetLabelPtr label = new iWidgetLabel(row);
        label->setText(name);
        label->setTooltip(tip);
        label->setMinWidth(MICA_REGULAR_LABEL_SIZE);
        label->setHorizontalAlignment(iHorizontalAlignment::Left);
        return row;
    };

    const iaString windSpdTip("Wind speed at 10 m above the surface in meters per second (JONSWAP U10). Higher values produce larger, faster swells.");
    _windSpeed = new iWidgetLineTextEdit(addRow("Wind Speed", windSpdTip));
    _windSpeed->setTooltip(windSpdTip);
    _windSpeed->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _windSpeed->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString windDirTip("Wind propagation direction in degrees in the horizontal XZ plane (0 = +X, 90 = +Z).");
    _windDirection = new iWidgetLineTextEdit(addRow("Wind Dir.", windDirTip));
    _windDirection->setTooltip(windDirTip);
    _windDirection->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _windDirection->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString fetchTip("Distance in meters over which wind blows across open water. Longer fetch shifts wave energy to longer swells.");
    _fetch = new iWidgetLineTextEdit(addRow("Fetch (m)", fetchTip));
    _fetch->setTooltip(fetchTip);
    _fetch->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _fetch->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString depthTip("Water depth in meters for TMA finite-depth attenuation and dispersion. Shallow water dampens long waves.");
    _depth = new iWidgetLineTextEdit(addRow("Depth (m)", depthTip));
    _depth->setTooltip(depthTip);
    _depth->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _depth->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString chopTip("Horizontal Gerstner-like peak sharpening factor (lambda). Higher values sharpen wave crests; 0 gives pure vertical waves.");
    _choppiness = new iWidgetLineTextEdit(addRow("Choppiness", chopTip));
    _choppiness->setTooltip(chopTip);
    _choppiness->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _choppiness->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString ampTip("Overall vertical and horizontal displacement scale multiplier.");
    _amplitudeScale = new iWidgetLineTextEdit(addRow("Amplitude", ampTip));
    _amplitudeScale->setTooltip(ampTip);
    _amplitudeScale->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _amplitudeScale->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString patchTip("World-space tile size in meters of the repeating FFT ocean patch.");
    _patchSize = new iWidgetLineTextEdit(addRow("Patch Size", patchTip));
    _patchSize->setTooltip(patchTip);
    _patchSize->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _patchSize->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString resTip("Power-of-two FFT grid resolution (N x N). Higher values add fine ripples at higher CPU cost.");
    _resolution = new iWidgetSelectBox(addRow("FFT Grid", resTip));
    _resolution->setTooltip(resTip);
    _resolution->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _resolution->addItem("32");
    _resolution->addItem("64");
    _resolution->addItem("128");
    _resolution->addItem("256");
    _resolution->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString radTip("Outer radius in meters of the camera-following radial LOD ocean disc mesh.");
    _discRadius = new iWidgetLineTextEdit(addRow("Disc Radius", radTip));
    _discRadius->setTooltip(radTip);
    _discRadius->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _discRadius->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString ringsTip("Number of concentric radial rings in the ocean disc mesh (denser near the camera).");
    _radialRings = new iWidgetLineTextEdit(addRow("Rings", ringsTip));
    _radialRings->setTooltip(ringsTip);
    _radialRings->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _radialRings->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString segsTip("Number of angular segments around each concentric ring of the ocean disc.");
    _angularSegments = new iWidgetLineTextEdit(addRow("Segments", segsTip));
    _angularSegments->setTooltip(segsTip);
    _angularSegments->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _angularSegments->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString exponentTip("Distribution of the ocean disc rings (minimum 1, default 2.5). 1 spaces rings evenly; higher values put more rings close to the camera.");
    _radialExponent = new iWidgetLineTextEdit(addRow("Ring Exponent", exponentTip));
    _radialExponent->setTooltip(exponentTip);
    _radialExponent->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _radialExponent->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString deepColorTip("Water color at great depth.");
    _deepColor = new iUserControlColor(addRow("Deep Color", deepColorTip));
    _deepColor->setTooltip(deepColorTip);
    _deepColor->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _deepColor->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString shallowColorTip("Water color in shallow areas over sandbanks and reefs.");
    _shallowColor = new iUserControlColor(addRow("Shallow Color", shallowColorTip));
    _shallowColor->setTooltip(shallowColorTip);
    _shallowColor->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _shallowColor->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString foamColorTip("Color of wave crest and shoreline contact foam.");
    _foamColor = new iUserControlColor(addRow("Foam Color", foamColorTip));
    _foamColor->setTooltip(foamColorTip);
    _foamColor->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _foamColor->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString colorAbsTip("Depth in meters over which water transitions from shallow to deep color.");
    _colorAbsorptionDistance = new iWidgetLineTextEdit(addRow("Color Depth", colorAbsTip));
    _colorAbsorptionDistance->setTooltip(colorAbsTip);
    _colorAbsorptionDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _colorAbsorptionDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString opacityAbsTip("Depth in meters over which the underwater seafloor fades from view (water clarity).");
    _opacityAbsorptionDistance = new iWidgetLineTextEdit(addRow("Clarity (m)", opacityAbsTip));
    _opacityAbsorptionDistance->setTooltip(opacityAbsTip);
    _opacityAbsorptionDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _opacityAbsorptionDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString shoreFoamTip("Water depth in meters within which shoreline contact foam appears (0 disables shoreline foam).");
    _shoreFoamWidth = new iWidgetLineTextEdit(addRow("Shore Foam", shoreFoamTip));
    _shoreFoamWidth->setTooltip(shoreFoamTip);
    _shoreFoamWidth->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _shoreFoamWidth->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString refractTip("Seafloor refraction offset strength driven by surface normals (0 disables refraction).");
    _refractionStrength = new iWidgetLineTextEdit(addRow("Refraction", refractTip));
    _refractionStrength->setTooltip(refractTip);
    _refractionStrength->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _refractionStrength->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString depthVerticalBlendTip("Blend between view-ray depth (0) and vertical water depth (1) for absorption.");
    _depthVerticalBlend = new iWidgetLineTextEdit(addRow("Vertical Depth", depthVerticalBlendTip));
    _depthVerticalBlend->setTooltip(depthVerticalBlendTip);
    _depthVerticalBlend->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _depthVerticalBlend->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString fresnelBiasTip("Sky reflection when looking straight at the water surface (0 to 1).");
    _fresnelBias = new iWidgetLineTextEdit(addRow("Fresnel Bias", fresnelBiasTip));
    _fresnelBias->setTooltip(fresnelBiasTip);
    _fresnelBias->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _fresnelBias->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString fresnelPowerTip("Fresnel reflection exponent. Higher values reduce sky reflection at oblique viewing angles.");
    _fresnelPower = new iWidgetLineTextEdit(addRow("Fresnel Power", fresnelPowerTip));
    _fresnelPower->setTooltip(fresnelPowerTip);
    _fresnelPower->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _fresnelPower->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString edgeFadeDistanceTip("Vertical water depth in meters over which the water fades in from the seafloor (0 disables the edge fade).");
    _edgeFadeDistance = new iWidgetLineTextEdit(addRow("Edge Fade", edgeFadeDistanceTip));
    _edgeFadeDistance->setTooltip(edgeFadeDistanceTip);
    _edgeFadeDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _edgeFadeDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString seafloorTintDistanceTip("Water depth in meters over which the seafloor takes on the shallow water color, independent of Color Depth.");
    _seafloorTintDistance = new iWidgetLineTextEdit(addRow("Seafloor Tint", seafloorTintDistanceTip));
    _seafloorTintDistance->setTooltip(seafloorTintDistanceTip);
    _seafloorTintDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _seafloorTintDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString skyReflectionColorTip("Sky color reflected by the water when there is no active skybox. An active skybox texture is reflected instead. Until changed, the default reflection depends on the light.");
    _skyReflectionColor = new iUserControlColor(addRow("Sky Reflection", skyReflectionColorTip));
    _skyReflectionColor->setTooltip(skyReflectionColorTip);
    _skyReflectionColor->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _skyReflectionColor->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));

    const iaString underwaterFogDistanceTip("Distance in meters at which underwater fog hides most of the scene when the camera is below the water surface.");
    _underwaterFogDistance = new iWidgetLineTextEdit(addRow("Underwater Fog", underwaterFogDistanceTip));
    _underwaterFogDistance->setTooltip(underwaterFogDistanceTip);
    _underwaterFogDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _underwaterFogDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentWater::onValueChanged));
}

void UserControlComponentWater::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentWater::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iWaterComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _windSpeed->setText(iaString::toString(comp->getWindSpeed(), 2));
    _windDirection->setText(iaString::toString(comp->getWindDirection() * (180.0 / M_PI), 1));
    _fetch->setText(iaString::toString(comp->getFetch(), 1));
    _depth->setText(iaString::toString(comp->getDepth(), 2));
    _choppiness->setText(iaString::toString(comp->getChoppiness(), 2));
    _amplitudeScale->setText(iaString::toString(comp->getAmplitudeScale(), 2));
    _patchSize->setText(iaString::toString(comp->getPatchSize(), 1));
    uint32 resIdx = 1;
    const uint32 res = comp->getResolution();
    if (res <= 32) resIdx = 0;
    else if (res <= 64) resIdx = 1;
    else if (res <= 128) resIdx = 2;
    else resIdx = 3;
    _resolution->setSelection(resIdx);
    _discRadius->setText(iaString::toString(comp->getDiscRadius(), 1));
    _radialRings->setText(iaString::toString(comp->getRadialRings()));
    _angularSegments->setText(iaString::toString(comp->getAngularSegments()));
    _radialExponent->setText(iaString::toString(comp->getRadialExponent(), 2));
    _deepColor->setColor(comp->getDeepColor());
    _shallowColor->setColor(comp->getShallowColor());
    _foamColor->setColor(comp->getFoamColor());
    _colorAbsorptionDistance->setText(iaString::toString(comp->getColorAbsorptionDistance(), 2));
    _opacityAbsorptionDistance->setText(iaString::toString(comp->getOpacityAbsorptionDistance(), 2));
    _shoreFoamWidth->setText(iaString::toString(comp->getShoreFoamWidth(), 2));
    _refractionStrength->setText(iaString::toString(comp->getRefractionStrength(), 3));
    _depthVerticalBlend->setText(iaString::toString(comp->getDepthVerticalBlend(), 2));
    _fresnelBias->setText(iaString::toString(comp->getFresnelBias(), 2));
    _fresnelPower->setText(iaString::toString(comp->getFresnelPower(), 2));
    _underwaterFogDistance->setText(iaString::toString(comp->getUnderwaterFogDistance(), 2));
    _edgeFadeDistance->setText(iaString::toString(comp->getEdgeFadeDistance(), 3));
    _seafloorTintDistance->setText(iaString::toString(comp->getSeafloorTintDistance(), 2));
    _skyReflectionColor->setColor(comp->getSkyReflectionColor());
    _ignoreUpdate = false;
}

void UserControlComponentWater::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iWaterComponent>();
    if (comp == nullptr) return;

    comp->setWindSpeed(std::max(0.1, iaString::toFloat(_windSpeed->getText())));
    comp->setWindDirection(iaString::toFloat(_windDirection->getText()) * (M_PI / 180.0));
    comp->setFetch(std::max(100.0, iaString::toFloat(_fetch->getText())));
    comp->setDepth(std::max(0.5, iaString::toFloat(_depth->getText())));
    comp->setChoppiness(std::max(0.0, iaString::toFloat(_choppiness->getText())));
    comp->setAmplitudeScale(std::max(0.0, iaString::toFloat(_amplitudeScale->getText())));
    comp->setPatchSize(std::max(4.0, iaString::toFloat(_patchSize->getText())));
    static const uint32 resTable[4] = {32, 64, 128, 256};
    const uint32 sel = std::min<uint32>(3, _resolution->getSelectedIndex());
    comp->setResolution(resTable[sel]);

    comp->setDiscRadius(std::max(10.0, iaString::toFloat(_discRadius->getText())));
    comp->setRadialRings(static_cast<uint32>(std::clamp<int64>(iaString::toInt(_radialRings->getText()), 4, 256)));
    comp->setAngularSegments(static_cast<uint32>(std::clamp<int64>(iaString::toInt(_angularSegments->getText()), 8, 256)));
    if (!(_radialExponent->getText() == iaString::toString(comp->getRadialExponent(), 2)))
    {
        comp->setRadialExponent(std::max(1.0, iaString::toFloat(_radialExponent->getText())));
    }
    const iaColor4f deep = _deepColor->getColor();
    comp->setDeepColor(iaColor3f(deep._r, deep._g, deep._b));
    const iaColor4f shallow = _shallowColor->getColor();
    comp->setShallowColor(iaColor3f(shallow._r, shallow._g, shallow._b));
    const iaColor4f foam = _foamColor->getColor();
    comp->setFoamColor(iaColor3f(foam._r, foam._g, foam._b));
    comp->setColorAbsorptionDistance(std::max(0.01, iaString::toFloat(_colorAbsorptionDistance->getText())));
    comp->setOpacityAbsorptionDistance(std::max(0.01, iaString::toFloat(_opacityAbsorptionDistance->getText())));
    comp->setShoreFoamWidth(std::max(0.0, iaString::toFloat(_shoreFoamWidth->getText())));
    comp->setRefractionStrength(std::max(0.0, iaString::toFloat(_refractionStrength->getText())));
    comp->setDepthVerticalBlend(std::clamp(iaString::toFloat(_depthVerticalBlend->getText()), 0.0, 1.0));
    comp->setFresnelBias(std::clamp(iaString::toFloat(_fresnelBias->getText()), 0.0, 1.0));
    comp->setFresnelPower(std::max(0.01, iaString::toFloat(_fresnelPower->getText())));
    comp->setUnderwaterFogDistance(std::max(0.01, iaString::toFloat(_underwaterFogDistance->getText())));
    if (!(_edgeFadeDistance->getText() == iaString::toString(comp->getEdgeFadeDistance(), 3)))
    {
        comp->setEdgeFadeDistance(std::max(0.0, iaString::toFloat(_edgeFadeDistance->getText())));
    }
    if (!(_seafloorTintDistance->getText() == iaString::toString(comp->getSeafloorTintDistance(), 2)))
    {
        comp->setSeafloorTintDistance(std::max(0.01, iaString::toFloat(_seafloorTintDistance->getText())));
    }
    const iaColor4f skyReflection = _skyReflectionColor->getColor();
    const iaColor3f skyReflectionColor(skyReflection._r, skyReflection._g, skyReflection._b);
    if (skyReflectionColor != comp->getSkyReflectionColor())
    {
        comp->setSkyReflectionColor(skyReflectionColor);
    }
}

void UserControlComponentWater::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iWaterComponent>();
}
