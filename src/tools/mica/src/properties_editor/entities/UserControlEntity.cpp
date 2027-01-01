// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlEntity.h"

#include "components/UserControlComponentTransform.h"
#include "components/UserControlComponentSpriteRender.h"
#include "components/UserControlComponentAnimation.h"
#include "components/UserControlComponentCamera.h"
#include "components/UserControlComponentScript.h"
#include "components/UserControlComponentCircle.h"
#include "components/UserControlComponentSphere.h"
#include "components/UserControlComponentLight.h"
#include "components/UserControlComponentMeshReference.h"
#include "components/UserControlComponentMeshRender.h"
#include "components/UserControlComponentOctree.h"
#include "components/UserControlComponentQuadtree.h"
#include "components/UserControlComponentPrefab.h"
#include "components/UserControlComponentVelocity.h"
#include "components/UserControlComponentUserData.h"
#include "components/UserControlComponentVoxelTerrain.h"
#include "components/UserControlComponentSkyBox.h"
#include "components/UserControlComponentLODSwitch.h"
#include "components/UserControlComponentLODTrigger.h"
#include "components/UserControlComponentAudioSource.h"
#include "components/UserControlComponentAudioListener.h"
#include "components/UserControlComponentParticleEmitter.h"
#include "components/UserControlComponentParticleSystem.h"
#include "components/UserControlComponentPhysicsBody.h"
#include "components/UserControlComponentWater.h"

#include "../../MicaDefines.h"
#include "../../outliner/WriteProtection.h"

#include <algorithm>

UserControlEntity::UserControlEntity(iEntitySceneID sceneID, iEntityID entityID, const iWidgetPtr parent)
    : iUserControl(iWidgetType::iUserControl, parent), _sceneID(sceneID), _entityID(entityID)
{
    con_assert(iEntitySystemModule::getInstance().getScene(getSceneID()) != nullptr, "invalid scene id");
    con_assert(iEntitySystemModule::getInstance().getScene(getSceneID())->getEntity(entityID) != nullptr, "invalid entity id");

    _componentSelectionDialog = std::make_unique<iDialogDecisionBox>();
}

UserControlEntity::~UserControlEntity()
{
    WriteProtection::getInstance().removeListener(_writeProtectionListener);

    if (iEntitySystemModule::isInstantiated())
    {
        iEntitySystemModule::getInstance().getEntityChangedEvent().remove(iEntityChangedDelegate(this, &UserControlEntity::onEntityChanged));
    }
}

void UserControlEntity::init()
{
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr mainLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    mainLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetGroupBoxPtr entityGroupBox = new iWidgetGroupBox(mainLayout);
    entityGroupBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    entityGroupBox->setText("Entity");
    entityGroupBox->setHeaderOnly();

    iWidgetBoxLayoutPtr entityLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, entityGroupBox);
    entityLayout->setSpacing(5);
    entityLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    entityLayout->setVerticalAlignment(iVerticalAlignment::Top);

    iWidgetBoxLayoutPtr nameLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, entityLayout);
    nameLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    nameLayout->setStretchIndex(1);
    iWidgetLabelPtr labelName = new iWidgetLabel(nameLayout);
    labelName->setText("Name");
    labelName->setTooltip("Name of the entity, used to identify it in the editor and the outliner. The entity's unique ID stays the same when you rename it.");
    labelName->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelName->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textName = new iWidgetLineTextEdit(nameLayout);
    _textName->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textName->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textName->setEnabled(true);
    _textName->getChangeEvent().add(iChangeDelegate(this, &UserControlEntity::onNameChanged));

    iWidgetBoxLayoutPtr idLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, entityLayout);
    idLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    idLayout->setStretchIndex(1);
    iWidgetLabelPtr labelID = new iWidgetLabel(idLayout);
    labelID->setText("ID");
    labelID->setTooltip("Read-only unique identifier of this entity. Unlike the entity name, this ID identifies the entity internally.");
    labelID->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelID->setHorizontalAlignment(iHorizontalAlignment::Left);

    _textID = new iWidgetLineTextEdit(idLayout);
    _textID->setHorizontalTextAlignment(iHorizontalAlignment::Left);
    _textID->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _textID->setEnabled(false);

    iWidgetBoxLayoutPtr activeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, entityLayout);
    activeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    activeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelActive = new iWidgetLabel(activeLayout);
    labelActive->setText("Active");
    labelActive->setTooltip("Activates or deactivates this entity and, while inactive, its child entities. The entity's components are only active when this entity and all of its ancestors are active.");
    labelActive->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelActive->setHorizontalAlignment(iHorizontalAlignment::Left);

    _checkBoxActive = new iWidgetCheckBox(activeLayout);
    _checkBoxActive->setTooltip("Activates or deactivates this entity and, while inactive, its child entities. The entity's components are only active when this entity and all of its ancestors are active.");
    _checkBoxActive->setHorizontalAlignment(iHorizontalAlignment::Left);
    _checkBoxActive->getChangeEvent().add(iChangeDelegate(this, &UserControlEntity::onActiveChanged));

    _addComponent = new iWidgetButton(entityLayout);
    _addComponent->setHorizontalAlignment(iHorizontalAlignment::Left);
    _addComponent->setText("Add Component");
    _addComponent->setTooltip("Opens a list of component types and adds the selected component to this entity. Components give the entity features such as rendering, lighting or scripted behavior.");
    _addComponent->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    _addComponent->getClickEvent().add(iClickDelegate(this, &UserControlEntity::onAddComponentClicked));

    iWidgetGroupBoxPtr componentsGroupBox = new iWidgetGroupBox(mainLayout);
    componentsGroupBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    componentsGroupBox->setText("Components");
    componentsGroupBox->setHeaderOnly();

    _componentsLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, componentsGroupBox);
    _componentsLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _componentsLayout->setVerticalAlignment(iVerticalAlignment::Top);

    iEntitySystemModule::getInstance().getEntityChangedEvent().add(iEntityChangedDelegate(this, &UserControlEntity::onEntityChanged));
    _writeProtectionListener = WriteProtection::getInstance().addListener([this]()
        {
            updateWriteProtection();
        });
    updateWriteProtection();
}

void UserControlEntity::onEntityChanged(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");

    if (_entityID != entity->getID())
    {
        return;
    }

    update();
}

void UserControlEntity::onDialogClosed(iDialogPtr source)
{
    if (WriteProtection::getInstance().isWriteProtected(getSceneID(), getEntityID()))
    {
        return;
    }

    if (_componentSelectionDialog->getReturnState() != iDialogReturnState::Ok)
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(getSceneID());
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(getEntityID());
    if (entity == nullptr)
    {
        return;
    }

    const auto &componentTypes = iEntitySystemModule::getInstance().getRegisteredComponentTypes();

    int selectedIndex = _componentSelectionDialog->getSelection();

    auto iter = componentTypes.find(_typeIndices[selectedIndex]);
    if (iter == componentTypes.end())
    {
        return;
    }

    entity->addComponent(iter->first, iter->second._factory());

    update();
}

void UserControlEntity::onAddComponentClicked(iWidgetPtr source)
{
    if (WriteProtection::getInstance().isWriteProtected(getSceneID(), getEntityID()))
    {
        return;
    }

    const auto &componentTypes = iEntitySystemModule::getInstance().getRegisteredComponentTypes();
    std::vector<iaString> selectionTexts;
    _typeIndices.clear();

    for (const auto &componentType : componentTypes)
    {
        _typeIndices.push_back(componentType.first);
    }

    std::sort(_typeIndices.begin(), _typeIndices.end(), [&componentTypes](const std::type_index &a, const std::type_index &b)
              { return componentTypes.at(a)._displayName < componentTypes.at(b)._displayName; });

    for (const auto &typeIndex : _typeIndices)
    {
        selectionTexts.push_back(componentTypes.at(typeIndex)._displayName);
    }

    _componentSelectionDialog->open(iDialogCloseDelegate(this, &UserControlEntity::onDialogClosed),
                                    "Component Type Selection", "Select component type to add to entity", selectionTexts);
}

void UserControlEntity::updateWriteProtection()
{
    setEnabled(!WriteProtection::getInstance().isWriteProtected(getSceneID(), getEntityID()));
}

void UserControlEntity::update()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(getSceneID());
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(getEntityID());
    if (entity == nullptr)
    {
        return;
    }

    updateWriteProtection();

    _ignoreUpdate = true;

    _componentsLayout->clear();

    _textName->setText(entity->getName());
    _textName->setTooltip("Name of the entity, used to identify it in the editor and the outliner. The entity's unique ID stays the same when you rename it.");
    _textID->setText(entity->getID().toString());
    _textID->setTooltip("Read-only unique identifier of this entity. Unlike the entity name, this ID identifies the entity internally.");
    _checkBoxActive->setChecked(entity->isLocallyActive());

    auto transform = entity->getComponent<iTransformComponent>();
    if (transform != nullptr)
    {
        UserControlComponentTransform *userControl = new UserControlComponentTransform(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto spriteRender = entity->getComponent<iSpriteRenderComponent>();
    if (spriteRender != nullptr)
    {
        UserControlComponentSpriteRender *userControl = new UserControlComponentSpriteRender(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto animation = entity->getComponent<iAnimationComponent>();
    if (animation != nullptr)
    {
        UserControlComponentAnimation *userControl = new UserControlComponentAnimation(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto camera = entity->getComponent<iCameraComponent>();
    if (camera != nullptr)
    {
        UserControlComponentCamera *userControl = new UserControlComponentCamera(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto script = entity->getComponent<iScriptComponent>();
    if (script != nullptr)
    {
        UserControlComponentScript *userControl = new UserControlComponentScript(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto circle = entity->getComponent<iCircleComponent>();
    if (circle != nullptr)
    {
        UserControlComponentCircle *userControl = new UserControlComponentCircle(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto velocity = entity->getComponent<iVelocityComponent>();
    if (velocity != nullptr)
    {
        UserControlComponentVelocity *userControl = new UserControlComponentVelocity(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto userData = entity->getComponent<iUserDataComponent>();
    if (userData != nullptr)
    {
        UserControlComponentUserData *userControl = new UserControlComponentUserData(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto sphere = entity->getComponent<iSphereComponent>();
    if (sphere != nullptr)
    {
        UserControlComponentSphere *userControl = new UserControlComponentSphere(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto light = entity->getComponent<iLightComponent>();
    if (light != nullptr)
    {
        UserControlComponentLight *userControl = new UserControlComponentLight(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto meshReference = entity->getComponent<iMeshReferenceComponent>();
    if (meshReference != nullptr)
    {
        UserControlComponentMeshReference *userControl = new UserControlComponentMeshReference(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto meshRender = entity->getComponent<iMeshRenderComponent>();
    if (meshRender != nullptr)
    {
        UserControlComponentMeshRender *userControl = new UserControlComponentMeshRender(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto prefab = entity->getComponent<iPrefabComponent>();
    if (prefab != nullptr)
    {
        UserControlComponentPrefab *userControl = new UserControlComponentPrefab(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto quadtree = entity->getComponent<iQuadtreeComponent>();
    if (quadtree != nullptr)
    {
        UserControlComponentQuadtree *userControl = new UserControlComponentQuadtree(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto octree = entity->getComponent<iOctreeComponent>();
    if (octree != nullptr)
    {
        UserControlComponentOctree *userControl = new UserControlComponentOctree(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    auto voxelTerrain = entity->getComponent<iVoxelTerrainComponent>();
    if (voxelTerrain != nullptr)
    {
        UserControlComponentVoxelTerrain *userControl = new UserControlComponentVoxelTerrain(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iSkyBoxComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentSkyBox(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iLODSwitchComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentLODSwitch(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iLODTriggerComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentLODTrigger(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iAudioSourceComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentAudioSource(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iAudioListenerComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentAudioListener(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iParticleEmitterComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentParticleEmitter(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iParticleSystemComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentParticleSystem(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iPhysicsBodyComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentPhysicsBody(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    if (entity->getComponent<iWaterComponent>() != nullptr)
    {
        auto *userControl = new UserControlComponentWater(_sceneID, _entityID, _componentsLayout);
        userControl->onInit();
        userControl->onUpdateUI();
    }

    _ignoreUpdate = false;
}

void UserControlEntity::updateEntity()
{
    if (_ignoreUpdate)
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(getSceneID());
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(getEntityID());
    if (entity == nullptr)
    {
        return;
    }

    if (WriteProtection::getInstance().isWriteProtected(entity))
    {
        return;
    }

    entity->setName(_textName->getText());
    entity->setActive(_checkBoxActive->isChecked());

    // components get updated in UserControlComponent*
}

iEntitySceneID UserControlEntity::getSceneID() const
{
    return _sceneID;
}

iEntityID UserControlEntity::getEntityID() const
{
    return _entityID;
}

void UserControlEntity::onActiveChanged(iWidgetPtr source)
{
    updateEntity();
}

void UserControlEntity::onNameChanged(iWidgetPtr source)
{
    updateEntity();
}
