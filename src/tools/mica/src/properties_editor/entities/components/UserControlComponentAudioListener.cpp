// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentAudioListener.h"

#include <igor/entities/components/iAudioListenerComponent.h>

UserControlComponentAudioListener::UserControlComponentAudioListener(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iAudioListenerComponent::getDisplayName(), parent)
{
}

void UserControlComponentAudioListener::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString tip("When enabled, this entity serves as the active 3D audio listener for OpenAL.");
    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setStretchIndex(1);
    iWidgetLabelPtr label = new iWidgetLabel(layout);
    label->setText("Active");
    label->setTooltip(tip);
    label->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    label->setHorizontalAlignment(iHorizontalAlignment::Left);
    _activeListener = new iWidgetCheckBox(layout);
    _activeListener->setTooltip(tip);
    _activeListener->setHorizontalAlignment(iHorizontalAlignment::Left);
    _activeListener->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentAudioListener::onValueChanged));
}

void UserControlComponentAudioListener::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentAudioListener::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iAudioListenerComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _activeListener->setChecked(comp->isActiveListener());
    _ignoreUpdate = false;
}

void UserControlComponentAudioListener::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iAudioListenerComponent>();
    if (comp == nullptr) return;

    comp->setActiveListener(_activeListener->isChecked());
}

void UserControlComponentAudioListener::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iAudioListenerComponent>();
}
