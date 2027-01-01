// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentVoxelTerrain.h"

#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <algorithm>
#include <cmath>

UserControlComponentVoxelTerrain::UserControlComponentVoxelTerrain(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, "Voxel Terrain", parent)
{
}

void UserControlComponentVoxelTerrain::onInit()
{
    UserControlComponent::onInit();

    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr infiniteLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    infiniteLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    infiniteLayout->setStretchIndex(1);
    iWidgetLabelPtr labelInfinite = new iWidgetLabel(infiniteLayout);
    labelInfinite->setText("Infinite");
    labelInfinite->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelInfinite->setHorizontalAlignment(iHorizontalAlignment::Left);

    _infinite = new iWidgetCheckBox(infiniteLayout);
    _infinite->setHorizontalAlignment(iHorizontalAlignment::Left);
    _infinite->setTooltip("Use the engine's maximum discovery boundaries (100000 lowest-LOD blocks per axis in positive X/Y/Z)");
    _infinite->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onInfiniteChanged));

    iWidgetBoxLayoutPtr sizeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    sizeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sizeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSize = new iWidgetLabel(sizeLayout);
    labelSize->setText("Size (blocks)");
    labelSize->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSize->setHorizontalAlignment(iHorizontalAlignment::Left);

    _size = new iUserControlVector(3, sizeLayout);
    _size->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _size->setTooltip("Discovery boundaries in lowest-LOD blocks (positive X, Y, Z)");
    _size->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr lodCountLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    lodCountLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    lodCountLayout->setStretchIndex(1);
    iWidgetLabelPtr labelLODCount = new iWidgetLabel(lodCountLayout);
    labelLODCount->setText("LOD Count");
    labelLODCount->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelLODCount->setHorizontalAlignment(iHorizontalAlignment::Left);

    _lodCount = new iWidgetNumberChooser(lodCountLayout);
    _lodCount->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _lodCount->setAfterPoint(0);
    _lodCount->setMinMaxNumber(static_cast<float32>(iVoxelTerrainComponent::MIN_LOD_COUNT),
                               static_cast<float32>(iVoxelTerrainComponent::MAX_LOD_COUNT));
    _lodCount->setStepping(1.0f, 1.0f);
    _lodCount->setSteppingWheel(1.0f, 1.0f);
    _lodCount->setTooltip("Number of LOD levels (2 to 11)");
    _lodCount->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr lodRadiusLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    lodRadiusLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    lodRadiusLayout->setStretchIndex(1);
    iWidgetLabelPtr labelLODRadius = new iWidgetLabel(lodRadiusLayout);
    labelLODRadius->setText("LOD Radius");
    labelLODRadius->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelLODRadius->setHorizontalAlignment(iHorizontalAlignment::Left);

    _lodRingRadius = new iWidgetNumberChooser(lodRadiusLayout);
    _lodRingRadius->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _lodRingRadius->setAfterPoint(0);
    _lodRingRadius->setMinMaxNumber(1.0f, 16.0f);
    _lodRingRadius->setStepping(1.0f, 1.0f);
    _lodRingRadius->setSteppingWheel(1.0f, 1.0f);
    _lodRingRadius->setTooltip("Clipmap ring radius in blocks of each LOD (minimum 1)");
    _lodRingRadius->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr voxelExpLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    voxelExpLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    voxelExpLayout->setStretchIndex(1);
    iWidgetLabelPtr labelVoxelExp = new iWidgetLabel(voxelExpLayout);
    labelVoxelExp->setText("Voxel Exp");
    labelVoxelExp->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelVoxelExp->setHorizontalAlignment(iHorizontalAlignment::Left);

    _voxelSizeExponent = new iWidgetNumberChooser(voxelExpLayout);
    _voxelSizeExponent->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _voxelSizeExponent->setAfterPoint(0);
    _voxelSizeExponent->setMinMaxNumber(-30.0f, 30.0f);
    _voxelSizeExponent->setStepping(1.0f, 1.0f);
    _voxelSizeExponent->setSteppingWheel(1.0f, 1.0f);
    _voxelSizeExponent->setTooltip("Power of two of one voxel's world size (2^exponent)");
    _voxelSizeExponent->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr isoLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    isoLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    isoLayout->setStretchIndex(1);
    iWidgetLabelPtr labelIso = new iWidgetLabel(isoLayout);
    labelIso->setText("Iso Level");
    labelIso->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelIso->setHorizontalAlignment(iHorizontalAlignment::Left);

    _isoLevel = new iWidgetLineTextEdit(isoLayout);
    _isoLevel->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _isoLevel->setTooltip("Contouring cubes iso level in rescaled density space (0.0 to 1.0)");
    _isoLevel->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));
}

void UserControlComponentVoxelTerrain::onInfiniteChanged(iWidgetPtr source)
{
    if (_ignoreUpdate)
    {
        return;
    }

    const bool isInfinite = _infinite->isChecked();
    _size->setEnabled(!isInfinite);

    if (!isInfinite)
    {
        _ignoreUpdate = true;
        _size->setValue(0, static_cast<float64>(_lastFiniteBoundaries._x));
        _size->setValue(1, static_cast<float64>(_lastFiniteBoundaries._y));
        _size->setValue(2, static_cast<float64>(_lastFiniteBoundaries._z));
        _ignoreUpdate = false;
    }

    onUpdateComponent();
}

void UserControlComponentVoxelTerrain::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentVoxelTerrain::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iVoxelTerrainComponent *component = entity->getComponent<iVoxelTerrainComponent>();
    if (component == nullptr)
    {
        return;
    }

    _ignoreUpdate = true;

    const iaVector3I &bounds = component->getMaxDiscoveryBoundaries();
    const bool isInfinite = bounds._x >= iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY &&
                            bounds._y >= iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY &&
                            bounds._z >= iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY;
    if (!isInfinite)
    {
        _lastFiniteBoundaries = bounds;
    }

    _infinite->setChecked(isInfinite);
    _size->setEnabled(!isInfinite);
    _size->setValue(0, static_cast<float64>(bounds._x));
    _size->setValue(1, static_cast<float64>(bounds._y));
    _size->setValue(2, static_cast<float64>(bounds._z));

    _lodCount->setValue(static_cast<float32>(component->getLODCount()));
    _lodRingRadius->setValue(static_cast<float32>(component->getLODRingRadius()));
    _voxelSizeExponent->setValue(static_cast<float32>(component->getVoxelSizeExponent()));
    _isoLevel->setText(iaString::toString(component->getIsoLevel(), 4));

    _ignoreUpdate = false;
}

void UserControlComponentVoxelTerrain::onUpdateComponent()
{
    if (_ignoreUpdate)
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iVoxelTerrainComponent *component = entity->getComponent<iVoxelTerrainComponent>();
    if (component == nullptr)
    {
        return;
    }

    if (_infinite->isChecked())
    {
        component->setMaxDiscoveryBoundaries(iaVector3I(
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY,
            iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY));
    }
    else
    {
        const auto clampAxis = [](float64 v) -> int64
        {
            const int64 rounded = static_cast<int64>(std::llround(v));
            return std::clamp<int64>(rounded, 1, iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
        };
        const iaVector3I newBounds(clampAxis(_size->getValue(0)),
                                   clampAxis(_size->getValue(1)),
                                   clampAxis(_size->getValue(2)));
        _lastFiniteBoundaries = newBounds;
        component->setMaxDiscoveryBoundaries(newBounds);
    }

    const uint32 lodCount = static_cast<uint32>(std::clamp<int32>(
        static_cast<int32>(std::lround(_lodCount->getValue())),
        static_cast<int32>(iVoxelTerrainComponent::MIN_LOD_COUNT),
        static_cast<int32>(iVoxelTerrainComponent::MAX_LOD_COUNT)));
    component->setLODCount(lodCount);

    const uint32 lodRingRadius = static_cast<uint32>(std::clamp<int32>(
        static_cast<int32>(std::lround(_lodRingRadius->getValue())),
        1,
        16));
    component->setLODRingRadius(lodRingRadius);

    const int32 voxelExp = std::clamp<int32>(
        static_cast<int32>(std::lround(_voxelSizeExponent->getValue())),
        -30,
        30);
    component->setVoxelSizeExponent(voxelExp);

    const float64 iso = std::clamp<float64>(iaString::toFloat(_isoLevel->getText()), 0.01, 0.99);
    if (std::abs(iso - component->getIsoLevel()) > 1e-6)
    {
        component->setIsoLevel(iso);
        component->reset();
    }
}

void UserControlComponentVoxelTerrain::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");

    entity->destroyComponent<iVoxelTerrainComponent>();
}
