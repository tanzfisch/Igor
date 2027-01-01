// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentTransform.h"

#include <igor/entities/components/iTransformComponent.h>

UserControlComponentTransform::UserControlComponentTransform(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iTransformComponent::getDisplayName(), parent)
{
}

void UserControlComponentTransform::onInit()
{
    UserControlComponent::onInit();

    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    // use icons instead of labels if it get's too tight

    iWidgetBoxLayoutPtr positionLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    positionLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    positionLayout->setStretchIndex(1);
    iWidgetLabelPtr labelPosition = new iWidgetLabel(positionLayout);
    labelPosition->setText("Position");
    labelPosition->setTooltip("Position of the entity as X, Y and Z coordinates, relative to its parent entity. For a root entity, this is its position in the world, measured in world units.");
    labelPosition->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelPosition->setHorizontalAlignment(iHorizontalAlignment::Left);

    _position = new iUserControlVector(3, positionLayout);
    _position->setTooltip("Position of the entity as X, Y and Z coordinates, relative to its parent entity. For a root entity, this is its position in the world, measured in world units.");
    _position->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _position->setEnabled(true);
    _position->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentTransform::onValueChanged));

    iWidgetBoxLayoutPtr orientationLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    orientationLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    orientationLayout->setStretchIndex(1);
    iWidgetLabelPtr labelOrientation = new iWidgetLabel(orientationLayout);
    labelOrientation->setText("Rotation");
    labelOrientation->setTooltip("Rotation of the entity relative to its parent, as X, Y and Z Euler angles in radians. A full turn is 2 pi, or about 6.283 radians.");
    labelOrientation->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelOrientation->setHorizontalAlignment(iHorizontalAlignment::Left);

    _orientation = new iUserControlVector(3, orientationLayout);
    _orientation->setTooltip("Rotation of the entity relative to its parent, as X, Y and Z Euler angles in radians. A full turn is 2 pi, or about 6.283 radians.");
    _orientation->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _orientation->setEnabled(true);
    _orientation->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentTransform::onValueChanged));    

    iWidgetBoxLayoutPtr scaleLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    scaleLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    scaleLayout->setStretchIndex(1);
    iWidgetLabelPtr labelScale = new iWidgetLabel(scaleLayout);
    labelScale->setText("Scale");
    labelScale->setTooltip("Scale of the entity along its X, Y and Z axes, where 1 means the original size. The scale is multiplied by the parent's scale and also affects child entities.");
    labelScale->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelScale->setHorizontalAlignment(iHorizontalAlignment::Left);

    _scale = new iUserControlVector(3, scaleLayout);
    _scale->setTooltip("Scale of the entity along its X, Y and Z axes, where 1 means the original size. The scale is multiplied by the parent's scale and also affects child entities.");
    _scale->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _scale->setEnabled(true);
    _scale->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentTransform::onValueChanged));       
}

void UserControlComponentTransform::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentTransform::onUpdateUI()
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

    iTransformComponent* transform = entity->getComponent<iTransformComponent>();
    if(transform == nullptr)
    {
        return;
    }

    _ignoreUpdate = true;

    _position->setValue(0, transform->getPosition()._x);
    _position->setValue(1, transform->getPosition()._y);
    _position->setValue(2, transform->getPosition()._z);
    const auto euler = transform->getOrientation().toEuler();
    _orientation->setValue(0, euler._x);
    _orientation->setValue(1, euler._y);
    _orientation->setValue(2, euler._z);
    _scale->setValue(0, transform->getScale()._x);
    _scale->setValue(1, transform->getScale()._y);
    _scale->setValue(2, transform->getScale()._z);

    _ignoreUpdate = false;
}

void UserControlComponentTransform::onUpdateComponent()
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

    iTransformComponent* transform = entity->getComponent<iTransformComponent>();
    if(transform == nullptr)
    {
        return;
    }

    const iaVector3d position(_position->getValue(0), _position->getValue(1), _position->getValue(2));
    const iaVector3d orientation(_orientation->getValue(0), _orientation->getValue(1), _orientation->getValue(2));
    const iaVector3d scale(_scale->getValue(0), _scale->getValue(1), _scale->getValue(2));

    transform->setPosition(position);
    transform->setOrientation(iaQuaterniond::fromEuler(orientation));
    transform->setScale(scale);
}

void UserControlComponentTransform::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");
    
    entity->destroyComponent<iTransformComponent>();
}