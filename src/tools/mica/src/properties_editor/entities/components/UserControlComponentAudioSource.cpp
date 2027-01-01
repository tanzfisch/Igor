// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentAudioSource.h"

#include <igor/entities/components/iAudioSourceComponent.h>

UserControlComponentAudioSource::UserControlComponentAudioSource(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iAudioSourceComponent::getDisplayName(), parent)
{
}

void UserControlComponentAudioSource::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString soundTip("Sound resource UUID or alias to play from this audio source.");
    iWidgetBoxLayoutPtr soundLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    soundLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    soundLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSound = new iWidgetLabel(soundLayout);
    labelSound->setText("Sound");
    labelSound->setTooltip(soundTip);
    labelSound->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSound->setHorizontalAlignment(iHorizontalAlignment::Left);
    _soundID = new iWidgetLineTextEdit(soundLayout);
    _soundID->setTooltip(soundTip);
    _soundID->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _soundID->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentAudioSource::onValueChanged));

    const iaString loopTip("When enabled, playback repeats continuously until stopped.");
    iWidgetBoxLayoutPtr loopLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    loopLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    loopLayout->setStretchIndex(1);
    iWidgetLabelPtr labelLoop = new iWidgetLabel(loopLayout);
    labelLoop->setText("Loop");
    labelLoop->setTooltip(loopTip);
    labelLoop->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelLoop->setHorizontalAlignment(iHorizontalAlignment::Left);
    _loop = new iWidgetCheckBox(loopLayout);
    _loop->setTooltip(loopTip);
    _loop->setHorizontalAlignment(iHorizontalAlignment::Left);
    _loop->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentAudioSource::onValueChanged));

    const iaString pitchTip("Playback pitch multiplier (1.0 is normal speed/pitch).");
    iWidgetBoxLayoutPtr pitchLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    pitchLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    pitchLayout->setStretchIndex(1);
    iWidgetLabelPtr labelPitch = new iWidgetLabel(pitchLayout);
    labelPitch->setText("Pitch");
    labelPitch->setTooltip(pitchTip);
    labelPitch->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelPitch->setHorizontalAlignment(iHorizontalAlignment::Left);
    _pitch = new iWidgetLineTextEdit(pitchLayout);
    _pitch->setTooltip(pitchTip);
    _pitch->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _pitch->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentAudioSource::onValueChanged));

    const iaString gainTip("Volume gain multiplier (1.0 is full volume, 0.0 is muted).");
    iWidgetBoxLayoutPtr gainLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    gainLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    gainLayout->setStretchIndex(1);
    iWidgetLabelPtr labelGain = new iWidgetLabel(gainLayout);
    labelGain->setText("Gain");
    labelGain->setTooltip(gainTip);
    labelGain->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelGain->setHorizontalAlignment(iHorizontalAlignment::Left);
    _gain = new iWidgetLineTextEdit(gainLayout);
    _gain->setTooltip(gainTip);
    _gain->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _gain->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentAudioSource::onValueChanged));

    iWidgetBoxLayoutPtr btnLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    btnLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    iWidgetButtonPtr playBtn = new iWidgetButton(btnLayout);
    playBtn->setText("Play");
    playBtn->setTooltip("Starts audio playback on this source.");
    playBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentAudioSource::onPlayClicked));
    iWidgetButtonPtr stopBtn = new iWidgetButton(btnLayout);
    stopBtn->setText("Stop");
    stopBtn->setTooltip("Stops audio playback on this source.");
    stopBtn->getClickEvent().add(iClickDelegate(this, &UserControlComponentAudioSource::onStopClicked));
}

void UserControlComponentAudioSource::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentAudioSource::onPlayClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iAudioSourceComponent>())
    {
        comp->play();
    }
}

void UserControlComponentAudioSource::onStopClicked(iWidgetPtr source)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    if (auto *comp = entity->getComponent<iAudioSourceComponent>())
    {
        comp->stop();
    }
}

void UserControlComponentAudioSource::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iAudioSourceComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _soundID->setText(comp->getSound() != nullptr ? comp->getSound()->getID().toString() : iaString(""));
    _loop->setChecked(comp->isLooped());
    _pitch->setText(iaString::toString(comp->getPitch(), 3));
    _gain->setText(iaString::toString(comp->getGain(), 3));
    _ignoreUpdate = false;
}

void UserControlComponentAudioSource::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iAudioSourceComponent>();
    if (comp == nullptr) return;

    const iaString soundText = _soundID->getText();
    if (!soundText.isEmpty())
    {
        if (iaUUID::isUUID(soundText))
        {
            comp->setSound(iResourceManager::getInstance().requestResource<iSound>(iaUUID(soundText)));
        }
        else
        {
            comp->setSound(iResourceManager::getInstance().requestResource<iSound>(soundText));
        }
    }
    comp->setLoop(_loop->isChecked());
    comp->setPitch(static_cast<float32>(iaString::toFloat(_pitch->getText())));
    comp->setGain(static_cast<float32>(iaString::toFloat(_gain->getText())));
}

void UserControlComponentAudioSource::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iAudioSourceComponent>();
}
