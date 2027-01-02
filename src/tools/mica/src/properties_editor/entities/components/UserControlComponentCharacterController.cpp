// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentCharacterController.h"

#include <igor/entities/components/iCharacterControllerComponent.h>

UserControlComponentCharacterController::UserControlComponentCharacterController(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iCharacterControllerComponent::getDisplayName(), parent)
{
}

void UserControlComponentCharacterController::onInit()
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

    auto addEdit = [&](const iaString &name, const iaString &tip) -> iWidgetLineTextEditPtr
    {
        iWidgetLineTextEditPtr edit = new iWidgetLineTextEdit(addRow(name, tip));
        edit->setTooltip(tip);
        edit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        edit->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentCharacterController::onValueChanged));
        return edit;
    };

    _radius = addEdit("Radius", "Radius of the upright character capsule in meters.");
    _height = addEdit("Height", "Height of the character capsule from tip to tip in meters. The entity transform is the capsule center.");
    _maxSlopeAngle = addEdit("Max Slope", "Maximum walkable slope angle in degrees. Steeper surfaces are treated as walls.");
    _stepHeight = addEdit("Step Height", "Maximum height of steps the character climbs automatically, in meters.");
    _skinWidth = addEdit("Skin Width", "Distance the capsule keeps from surfaces, in meters.");
}

void UserControlComponentCharacterController::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentCharacterController::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iCharacterControllerComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _radius->setText(iaString::toString(comp->getRadius(), 3));
    _height->setText(iaString::toString(comp->getHeight(), 3));
    _maxSlopeAngle->setText(iaString::toString(comp->getMaxSlopeAngle() * 180.0 / M_PI, 2));
    _stepHeight->setText(iaString::toString(comp->getStepHeight(), 3));
    _skinWidth->setText(iaString::toString(comp->getSkinWidth(), 3));
    _ignoreUpdate = false;
}

void UserControlComponentCharacterController::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iCharacterControllerComponent>();
    if (comp == nullptr) return;

    comp->setRadius(iaString::toFloat(_radius->getText()));
    comp->setHeight(iaString::toFloat(_height->getText()));
    comp->setMaxSlopeAngle(iaString::toFloat(_maxSlopeAngle->getText()) * M_PI / 180.0);
    comp->setStepHeight(iaString::toFloat(_stepHeight->getText()));
    comp->setSkinWidth(iaString::toFloat(_skinWidth->getText()));
}

void UserControlComponentCharacterController::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iCharacterControllerComponent>();
}
