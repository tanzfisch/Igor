// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentVoxelTerrain.h"

#include "../../../voxel_terrain_editor/VoxelTerrainEditor.h"

#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <algorithm>
#include <cmath>

UserControlComponentVoxelTerrain::UserControlComponentVoxelTerrain(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iVoxelTerrainComponent::getDisplayName(), parent)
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
    const iaString infiniteTip("If checked, the terrain extends to the maximum discovery boundary of 100000 lowest-LOD blocks per axis. The size fields are ignored.");
    _infinite->setTooltip(infiniteTip);
    labelInfinite->setTooltip(infiniteTip);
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
    const iaString sizeTip("Terrain size in lowest-LOD blocks along positive X, Y and Z. Raising a value lets the terrain extend farther along that axis. Ignored when Infinite is checked.");
    _size->setTooltip(sizeTip);
    labelSize->setTooltip(sizeTip);
    _size->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr discoveryLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    discoveryLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    discoveryLayout->setStretchIndex(1);
    iWidgetLabelPtr labelDiscovery = new iWidgetLabel(discoveryLayout);
    labelDiscovery->setText("Discovery Distance");
    labelDiscovery->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelDiscovery->setHorizontalAlignment(iHorizontalAlignment::Left);

    _discoveryDistance = new iUserControlVector(3, discoveryLayout);
    _discoveryDistance->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    const iaString discoveryTip("Number of lowest-LOD blocks streamed around the observer along X, Y and Z, at least 1 per axis. Y can be small for mostly flat worlds. The cost grows with X × Y × Z.");
    _discoveryDistance->setTooltip(discoveryTip);
    labelDiscovery->setTooltip(discoveryTip);
    _discoveryDistance->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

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
    const iaString lodTip("Number of level of detail levels, 2 to 11. Raising it adds coarser levels, so the terrain stays visible farther from the viewer.");
    _lodCount->setTooltip(lodTip);
    labelLODCount->setTooltip(lodTip);
    _lodCount->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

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
    const iaString voxelTip("Power of two of one voxel's size in world units, so the voxel size is 2^exponent. Raising it makes voxels larger and the terrain coarser.");
    _voxelSizeExponent->setTooltip(voxelTip);
    labelVoxelExp->setTooltip(voxelTip);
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
    const iaString isoTip("Iso level of the contouring, 0 to 1, in rescaled density space. Changing it shifts the extracted surface slightly, which makes the solid terrain a little thicker or thinner.");
    _isoLevel->setTooltip(isoTip);
    labelIso->setTooltip(isoTip);
    _isoLevel->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr editLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    editLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr editButton = new iWidgetButton(editLayout);
    editButton->setText("Edit Terrain...");
    editButton->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    editButton->getClickEvent().add(iClickDelegate(this, &UserControlComponentVoxelTerrain::onEditTerrain));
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

    const iaVector3I &discovery = component->getDiscoveryDistance();
    _discoveryDistance->setValue(0, static_cast<float64>(discovery._x));
    _discoveryDistance->setValue(1, static_cast<float64>(discovery._y));
    _discoveryDistance->setValue(2, static_cast<float64>(discovery._z));

    _lodCount->setValue(static_cast<float32>(component->getLODCount()));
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

    const auto clampDiscovery = [](float64 v) -> int64
    {
        if (!std::isfinite(v))
        {
            return 1;
        }
        return static_cast<int64>(std::llround(std::clamp<float64>(v, 1.0, static_cast<float64>(iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY))));
    };
    const iaVector3I discovery(clampDiscovery(_discoveryDistance->getValue(0)),
                               clampDiscovery(_discoveryDistance->getValue(1)),
                               clampDiscovery(_discoveryDistance->getValue(2)));
    const iaVector3I &currentDiscovery = component->getDiscoveryDistance();
    if (discovery._x != currentDiscovery._x || discovery._y != currentDiscovery._y || discovery._z != currentDiscovery._z)
    {
        component->setDiscoveryDistance(discovery);
    }

    const uint32 lodCount = static_cast<uint32>(std::clamp<int32>(
        static_cast<int32>(std::lround(_lodCount->getValue())),
        static_cast<int32>(iVoxelTerrainComponent::MIN_LOD_COUNT),
        static_cast<int32>(iVoxelTerrainComponent::MAX_LOD_COUNT)));
    component->setLODCount(lodCount);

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

void UserControlComponentVoxelTerrain::onEditTerrain(iWidgetPtr source)
{
    VoxelTerrainEditor::openForEntity(_sceneID, _entityID);
}

void UserControlComponentVoxelTerrain::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");

    entity->destroyComponent<iVoxelTerrainComponent>();
}
