// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentParticleSystem.h"

#include <igor/entities/components/iParticleSystemComponent.h>

UserControlComponentParticleSystem::UserControlComponentParticleSystem(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iParticleSystemComponent::getDisplayName(), parent)
{
}

void UserControlComponentParticleSystem::onInit()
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

    const iaString matTip("Material used to render particle billboards.");
    _material = new iUserControlMaterial(addRow("Material", matTip));
    _material->setTooltip(matTip);
    _material->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _material->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString emitterTip("Entity UUID of the particle emitter supplying spawn positions and directions.");
    _emitterID = new iWidgetLineTextEdit(addRow("Emitter ID", emitterTip));
    _emitterID->setTooltip(emitterTip);
    _emitterID->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _emitterID->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString maxTip("Maximum concurrent live particles (0 for unlimited).");
    _maxParticles = new iWidgetLineTextEdit(addRow("Max Count", maxTip));
    _maxParticles->setTooltip(maxTip);
    _maxParticles->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _maxParticles->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString periodTip("Duration of one emission cycle in seconds.");
    _periodTime = new iWidgetLineTextEdit(addRow("Period", periodTip));
    _periodTime->setTooltip(periodTip);
    _periodTime->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _periodTime->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString dragTip("Air drag factor slowing particle velocity over time (0.0 to 1.0).");
    _airDrag = new iWidgetLineTextEdit(addRow("Air Drag", dragTip));
    _airDrag->setTooltip(dragTip);
    _airDrag->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _airDrag->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString loopTip("When enabled, the emission cycle repeats indefinitely.");
    _loop = new iWidgetCheckBox(addRow("Loop", loopTip));
    _loop->setTooltip(loopTip);
    _loop->setHorizontalAlignment(iHorizontalAlignment::Left);
    _loop->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    const iaString velTip("Aligns particle quad orientation with particle velocity direction.");
    _velocityOriented = new iWidgetCheckBox(addRow("Vel. Orient", velTip));
    _velocityOriented->setTooltip(velTip);
    _velocityOriented->setHorizontalAlignment(iHorizontalAlignment::Left);
    _velocityOriented->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentParticleSystem::onValueChanged));

    iWidgetBoxLayoutPtr btnRow = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    btnRow->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr startBtn = new iWidgetButton(btnRow);
    startBtn->setText("Start");
    startBtn->setTooltip("Starts or resumes particle emission and simulation.");
    startBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onStartClicked));
    iWidgetButtonPtr stopBtn = new iWidgetButton(btnRow);
    stopBtn->setText("Stop");
    stopBtn->setTooltip("Pauses particle emission and simulation.");
    stopBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onStopClicked));
    iWidgetButtonPtr resetBtn = new iWidgetButton(btnRow);
    resetBtn->setText("Reset");
    resetBtn->setTooltip("Clears all active particles and resets the cycle timer.");
    resetBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentParticleSystem::onResetClicked));
}

void UserControlComponentParticleSystem::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentParticleSystem::onStartClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iParticleSystemComponent>()) comp->start();
}

void UserControlComponentParticleSystem::onStopClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iParticleSystemComponent>()) comp->stop();
}

void UserControlComponentParticleSystem::onResetClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iParticleSystemComponent>()) comp->reset();
}

void UserControlComponentParticleSystem::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iParticleSystemComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _material->setID(comp->getMaterial() != nullptr ? comp->getMaterial()->getID() : iResourceID::getInvalid());
    _emitterID->setText(comp->getEmitter().isValid() ? comp->getEmitter().toString() : iaString(""));
    _maxParticles->setText(iaString::toString(comp->getMaxParticleCount()));
    _periodTime->setText(iaString::toString(comp->getParticleSystem().getPeriodTime(), 3));
    _airDrag->setText(iaString::toString(comp->getParticleSystem().getAirDrag(), 3));
    _loop->setChecked(comp->isLooped());
    _velocityOriented->setChecked(comp->getParticleSystem().getVelocityOriented());
    _ignoreUpdate = false;
}

void UserControlComponentParticleSystem::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iParticleSystemComponent>();
    if (comp == nullptr) return;

    const iResourceID matID = _material->getID();
    comp->setMaterial(matID.isValid() ? iResourceManager::getInstance().requestResource<iMaterial>(matID) : nullptr);
    const iaString emitterText = _emitterID->getText();
    comp->setEmitter(iaUUID::isUUID(emitterText) ? iaUUID(emitterText) : iEntityID::getInvalid());
    comp->setMaxParticleCount(static_cast<uint16>(std::max<int64>(0, iaString::toInt(_maxParticles->getText()))));
    comp->getParticleSystem().setPeriodTime(static_cast<float32>(iaString::toFloat(_periodTime->getText())));
    comp->getParticleSystem().setAirDrag(static_cast<float32>(iaString::toFloat(_airDrag->getText())));
    comp->setLoop(_loop->isChecked());
    comp->getParticleSystem().setVelocityOriented(_velocityOriented->isChecked());
}

void UserControlComponentParticleSystem::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iParticleSystemComponent>();
}
