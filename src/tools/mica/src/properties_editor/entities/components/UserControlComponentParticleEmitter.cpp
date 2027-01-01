// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentParticleEmitter.h"

#include <igor/entities/components/iParticleEmitterComponent.h>

UserControlComponentParticleEmitter::UserControlComponentParticleEmitter(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iParticleEmitterComponent::getDisplayName(), parent)
{
}

void UserControlComponentParticleEmitter::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString typeTip("Geometric emission volume shape used when spawning particles.");
    iWidgetBoxLayoutPtr typeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    typeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    typeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelType = new iWidgetLabel(typeLayout);
    labelType->setText("Shape");
    labelType->setTooltip(typeTip);
    labelType->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelType->setHorizontalAlignment(iHorizontalAlignment::Left);
    _emitterType = new iWidgetSelectBox(typeLayout);
    _emitterType->setTooltip(typeTip);
    _emitterType->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _emitterType->addItem("Mesh");
    _emitterType->addItem("Point");
    _emitterType->addItem("Disc");
    _emitterType->addItem("Circle");
    _emitterType->addItem("Sphere");
    _emitterType->addItem("Square");
    _emitterType->addItem("Cube");
    _emitterType->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &UserControlComponentParticleEmitter::onValueChanged));

    const iaString sizeTip("Radius or side length of the emitter shape in world units.");
    iWidgetBoxLayoutPtr sizeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    sizeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sizeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSize = new iWidgetLabel(sizeLayout);
    labelSize->setText("Size");
    labelSize->setTooltip(sizeTip);
    labelSize->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSize->setHorizontalAlignment(iHorizontalAlignment::Left);
    _size = new iWidgetLineTextEdit(sizeLayout);
    _size->setTooltip(sizeTip);
    _size->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _size->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleEmitter::onValueChanged));
}

void UserControlComponentParticleEmitter::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentParticleEmitter::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iParticleEmitterComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _emitterType->setSelection(static_cast<uint32>(comp->getEmitterType()));
    _size->setText(iaString::toString(comp->getSize(), 3));
    _ignoreUpdate = false;
}

void UserControlComponentParticleEmitter::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iParticleEmitterComponent>();
    if (comp == nullptr) return;

    comp->setEmitterType(static_cast<iEmitterType>(_emitterType->getSelectedIndex()));
    comp->setSize(static_cast<float32>(iaString::toFloat(_size->getText())));
}

void UserControlComponentParticleEmitter::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iParticleEmitterComponent>();
}
