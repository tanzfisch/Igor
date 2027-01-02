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
}

void UserControlComponentWater::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iWaterComponent>();
}
