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

    iWidgetBoxLayoutPtr shapeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    shapeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    shapeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelShape = new iWidgetLabel(shapeLayout);
    labelShape->setText("Base Shape");
    labelShape->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelShape->setHorizontalAlignment(iHorizontalAlignment::Left);

    _shapeType = new iWidgetSelectBox(shapeLayout);
    _shapeType->addItem("Height Field", iVoxelShapeType::HeightField);
    _shapeType->addItem("Planet", iVoxelShapeType::Planet);
    _shapeType->addItem("Asteroid", iVoxelShapeType::Asteroid);
    _shapeType->addItem("Floating Islands", iVoxelShapeType::FloatingIslands);
    _shapeType->setSelection(static_cast<uint32>(0));
    _shapeType->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    const iaString shapeTip("Base shape of the terrain: a height field, a planet, an asteroid or floating islands. Shape parameters are edited in the terrain editor.");
    _shapeType->setTooltip(shapeTip);
    labelShape->setTooltip(shapeTip);
    _shapeType->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr sizeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    sizeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sizeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSize = new iWidgetLabel(sizeLayout);
    labelSize->setText("Size (blocks)");
    labelSize->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSize->setHorizontalAlignment(iHorizontalAlignment::Left);

    _size = new iUserControlVector(3, sizeLayout);
    _size->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    const iaString sizeTip("Terrain size in lowest-LOD blocks along positive X, Y and Z. Raising a value lets the terrain extend farther along that axis.");
    _size->setTooltip(sizeTip);
    labelSize->setTooltip(sizeTip);
    _size->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr minLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    minLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    minLayout->setStretchIndex(1);
    iWidgetLabelPtr labelMin = new iWidgetLabel(minLayout);
    labelMin->setText("Min (blocks)");
    labelMin->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelMin->setHorizontalAlignment(iHorizontalAlignment::Left);

    _min = new iUserControlVector(3, minLayout);
    _min->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    const iaString minTip("Lower boundary of the terrain in lowest-LOD blocks along X, Y and Z, below the size on each axis. Negative values let the terrain extend below its origin, e.g. for a seafloor.");
    _min->setTooltip(minTip);
    labelMin->setTooltip(minTip);
    _min->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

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

    iWidgetBoxLayoutPtr collisionLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    collisionLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    collisionLayout->setStretchIndex(1);
    iWidgetLabelPtr labelCollision = new iWidgetLabel(collisionLayout);
    labelCollision->setText("Collision");
    labelCollision->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelCollision->setHorizontalAlignment(iHorizontalAlignment::Left);

    _collisionEnabled = new iWidgetCheckBox(collisionLayout);
    _collisionEnabled->setHorizontalAlignment(iHorizontalAlignment::Left);
    const iaString collisionTip("Create physics colliders for the finest terrain blocks around the observer and the collision anchors.");
    _collisionEnabled->setTooltip(collisionTip);
    labelCollision->setTooltip(collisionTip);
    _collisionEnabled->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr collisionRadiusLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    collisionRadiusLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    collisionRadiusLayout->setStretchIndex(1);
    iWidgetLabelPtr labelCollisionRadius = new iWidgetLabel(collisionRadiusLayout);
    labelCollisionRadius->setText("Collision Radius");
    labelCollisionRadius->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelCollisionRadius->setHorizontalAlignment(iHorizontalAlignment::Left);

    _collisionRadius = new iWidgetNumberChooser(collisionRadiusLayout);
    _collisionRadius->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _collisionRadius->setAfterPoint(0);
    _collisionRadius->setMinMaxNumber(1.0f, 64.0f);
    _collisionRadius->setStepping(1.0f, 1.0f);
    _collisionRadius->setSteppingWheel(1.0f, 1.0f);
    const iaString collisionRadiusTip("Radius around the observer and the collision anchors in which terrain colliders exist, in finest-detail blocks of 32 voxels. Raising it covers more terrain but builds more colliders.");
    _collisionRadius->setTooltip(collisionRadiusTip);
    labelCollisionRadius->setTooltip(collisionRadiusTip);
    _collisionRadius->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentVoxelTerrain::onValueChanged));

    iWidgetBoxLayoutPtr editLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    editLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr editButton = new iWidgetButton(editLayout);
    editButton->setText("Edit Terrain...");
    editButton->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    editButton->getClickEvent().add(iClickDelegate(this, &UserControlComponentVoxelTerrain::onEditTerrain));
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

    if (component->getTerrainGenerator() != nullptr)
    {
        _shapeType->setSelection(static_cast<uint32>(component->getTerrainGenerator()->getSettings()._shapeType));
    }

    const iaVector3I &bounds = component->getMaxDiscoveryBoundaries();
    _size->setValue(0, static_cast<float64>(bounds._x));
    _size->setValue(1, static_cast<float64>(bounds._y));
    _size->setValue(2, static_cast<float64>(bounds._z));

    const iaVector3I &minBounds = component->getMinDiscoveryBoundaries();
    _min->setValue(0, static_cast<float64>(minBounds._x));
    _min->setValue(1, static_cast<float64>(minBounds._y));
    _min->setValue(2, static_cast<float64>(minBounds._z));

    const iaVector3I &discovery = component->getDiscoveryDistance();
    _discoveryDistance->setValue(0, static_cast<float64>(discovery._x));
    _discoveryDistance->setValue(1, static_cast<float64>(discovery._y));
    _discoveryDistance->setValue(2, static_cast<float64>(discovery._z));

    _lodCount->setValue(static_cast<float32>(component->getLODCount()));
    _voxelSizeExponent->setValue(static_cast<float32>(component->getVoxelSizeExponent()));
    _isoLevel->setText(iaString::toString(component->getIsoLevel(), 4));
    _collisionEnabled->setChecked(component->isCollisionEnabled());
    _collisionRadius->setValue(static_cast<float32>(component->getCollisionRadius()));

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

    const iaVector3I &currentMinBounds = component->getMinDiscoveryBoundaries();
    const auto clampAxis = [](float64 v, int64 currentMin) -> int64
    {
        const int64 rounded = static_cast<int64>(std::llround(v));
        return std::clamp<int64>(rounded, std::max<int64>(1, currentMin + 1), iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY);
    };
    const iaVector3I newBounds(clampAxis(_size->getValue(0), currentMinBounds._x),
                               clampAxis(_size->getValue(1), currentMinBounds._y),
                               clampAxis(_size->getValue(2), currentMinBounds._z));
    const iaVector3I &currentBounds = component->getMaxDiscoveryBoundaries();
    if (newBounds._x != currentBounds._x || newBounds._y != currentBounds._y || newBounds._z != currentBounds._z)
    {
        component->setMaxDiscoveryBoundaries(newBounds);
    }

    const iaVector3I &maxBounds = component->getMaxDiscoveryBoundaries();
    const auto clampMinAxis = [](float64 v, int64 max) -> int64
    {
        if (!std::isfinite(v))
        {
            return 0;
        }
        return static_cast<int64>(std::llround(std::clamp<float64>(v, -static_cast<float64>(iVoxelTerrainComponent::INFINITE_DISCOVERY_BOUNDARY), static_cast<float64>(max - 1))));
    };
    const iaVector3I newMinBounds(clampMinAxis(_min->getValue(0), maxBounds._x),
                                  clampMinAxis(_min->getValue(1), maxBounds._y),
                                  clampMinAxis(_min->getValue(2), maxBounds._z));
    if (newMinBounds._x != currentMinBounds._x || newMinBounds._y != currentMinBounds._y || newMinBounds._z != currentMinBounds._z)
    {
        component->setMinDiscoveryBoundaries(newMinBounds);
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

    component->setCollisionEnabled(_collisionEnabled->isChecked());
    component->setCollisionRadius(static_cast<uint32>(std::clamp<int32>(static_cast<int32>(std::lround(_collisionRadius->getValue())), 1, 64)));

    const std::any shapeTypeData = _shapeType->getSelectedUserData();
    if (shapeTypeData.has_value() && component->getTerrainGenerator() != nullptr)
    {
        iVoxelTerrainGeneratorSettings settings = component->getTerrainGenerator()->getSettings();
        const iVoxelShapeType shapeType = std::any_cast<iVoxelShapeType>(shapeTypeData);
        if (shapeType != settings._shapeType)
        {
            settings._shapeType = shapeType;
            component->getTerrainGenerator()->setSettings(settings);
            component->reset();
        }
    }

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
