// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentPhysicsBody.h"

#include <igor/entities/components/iPhysicsBodyComponent.h>

UserControlComponentPhysicsBody::UserControlComponentPhysicsBody(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iPhysicsBodyComponent::getDisplayName(), parent)
{
}

void UserControlComponentPhysicsBody::onInit()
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

    const iaString massTip("Rigid body mass in kilograms. Use 0 for a static immovable collider.");
    _mass = new iWidgetLineTextEdit(addRow("Mass", massTip));
    _mass->setTooltip(massTip);
    _mass->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _mass->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentPhysicsBody::onValueChanged));

    const iaString matTip("Physics material ID governing friction and elasticity with other bodies.");
    _materialID = new iWidgetLineTextEdit(addRow("Phys. Mat", matTip));
    _materialID->setTooltip(matTip);
    _materialID->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _materialID->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentPhysicsBody::onValueChanged));

    const iaString linTip("Linear velocity damping factor (0.0 for no drag, 1.0 for maximum damping).");
    _linearDamping = new iWidgetLineTextEdit(addRow("Lin. Damp", linTip));
    _linearDamping->setTooltip(linTip);
    _linearDamping->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _linearDamping->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentPhysicsBody::onValueChanged));

    const iaString angTip("Angular velocity damping along local X, Y and Z axes.");
    _angularDamping = new iUserControlVector(3, addRow("Ang. Damp", angTip));
    _angularDamping->setTooltip(angTip);
    _angularDamping->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _angularDamping->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentPhysicsBody::onValueChanged));

    const iaString kinTip("Drives the body from the entity transform instead of the simulation, e.g. a boat bobbing on water. Kinematic bodies still collide with and carry dynamic bodies.");
    _kinematic = new iWidgetCheckBox(addRow("Kinematic", kinTip));
    _kinematic->setTooltip(kinTip);
    _kinematic->setHorizontalAlignment(iHorizontalAlignment::Left);
    _kinematic->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentPhysicsBody::onValueChanged));

    iWidgetBoxLayoutPtr btnRow = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    btnRow->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr boxBtn = new iWidgetButton(btnRow);
    boxBtn->setText("Add 1m Box");
    boxBtn->setTooltip("Appends a 1x1x1 unit box collision shape and finalizes the physics body.");
    boxBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentPhysicsBody::onAddBoxClicked));
    iWidgetButtonPtr sphereBtn = new iWidgetButton(btnRow);
    sphereBtn->setText("Add 1m Sphere");
    sphereBtn->setTooltip("Appends a 0.5 radius sphere collision shape and finalizes the physics body.");
    sphereBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentPhysicsBody::onAddSphereClicked));
}

void UserControlComponentPhysicsBody::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentPhysicsBody::onAddBoxClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iPhysicsBodyComponent>())
    {
        comp->addBox(1.0, 1.0, 1.0, iaMatrixd());
        comp->finalizeCollision();
    }
}

void UserControlComponentPhysicsBody::onAddSphereClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iPhysicsBodyComponent>())
    {
        comp->addSphere(0.5, iaMatrixd());
        comp->finalizeCollision();
    }
}

void UserControlComponentPhysicsBody::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iPhysicsBodyComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _mass->setText(iaString::toString(comp->getMass(), 3));
    _materialID->setText(iaString::toString(comp->getMaterial()));
    _linearDamping->setText(iaString::toString(comp->getLinearDamping(), 3));
    const iaVector3d &ad = comp->getAngularDamping();
    _angularDamping->setValue(0, ad._x);
    _angularDamping->setValue(1, ad._y);
    _angularDamping->setValue(2, ad._z);
    _kinematic->setChecked(comp->isKinematic());
    _ignoreUpdate = false;
}

void UserControlComponentPhysicsBody::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iPhysicsBodyComponent>();
    if (comp == nullptr) return;

    comp->setMass(std::max(0.0, iaString::toFloat(_mass->getText())));
    comp->setMaterial(static_cast<int64>(iaString::toInt(_materialID->getText())));
    comp->setLinearDamping(iaString::toFloat(_linearDamping->getText()));
    comp->setAngularDamping(iaVector3d(_angularDamping->getValue(0), _angularDamping->getValue(1), _angularDamping->getValue(2)));
    if (comp->isKinematic() != _kinematic->isChecked()) comp->setKinematic(_kinematic->isChecked());
}

void UserControlComponentPhysicsBody::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iPhysicsBodyComponent>();
}
