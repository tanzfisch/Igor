// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "ExampleSound.h"

ExampleSound::ExampleSound(iWindowPtr window)
    : ExampleBase(window, "Sound", true, "igor_skybox_debug")
{
}

void ExampleSound::onInit()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("SoundScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    _soundBeep = iResourceManager::getInstance().loadResource<iSound>("example_sound_beep");
    _soundLeftRight = iResourceManager::getInstance().loadResource<iSound>("example_sound_leftright");

    iEntityPtr light = scene->createEntity("light");
    light->addComponent(new iTransformComponent(iaVector3d(100.0, 100.0, 100.0)));
    auto *lightComp = light->addComponent(new iLightComponent());
    lightComp->setAmbient(0.3f, 0.3f, 0.3f);
    lightComp->setDiffuse(0.8f, 0.8f, 0.8f);
    lightComp->setSpecular(1.0f, 1.0f, 1.0f);

    iEntityPtr camera = scene->createEntity("camera");
    camera->addComponent(new iTransformComponent());
    camera->addComponent(new iCameraComponent());
    auto *listener = camera->addComponent(new iAudioListenerComponent());
    (void)listener;

    iEntityPtr catCenter = scene->createEntity("cat center");
    catCenter->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, -8.0)));

    iEntityPtr catRotate = scene->createEntity("cat rotate");
    catRotate->setParent(catCenter);
    catRotate->addComponent(new iTransformComponent());
    _rotateEntityID = catRotate->getID();

    iEntityPtr catTranslate = scene->createEntity("cat translate");
    catTranslate->setParent(catRotate);
    catTranslate->addComponent(new iTransformComponent(
        iaVector3d(0.0, 0.0, 5.0),
        iaQuaterniond::fromEuler(iaVector3d(0.0, M_PI * 0.5, 0.0))));

    iModelPtr catModel = iResourceManager::getInstance().requestResource<iModel>("example_model_cat");
    catTranslate->addComponent(new iMeshReferenceComponent(catModel));
    catTranslate->addComponent(new iMeshRenderComponent());

    auto *audioSource = catTranslate->addComponent(new iAudioSourceComponent());
    audioSource->setSound(_soundBeep);
    audioSource->setLoop(true);
    audioSource->play();

    iEntityPtr stereoEntity = scene->createEntity("audio source leftright");
    stereoEntity->addComponent(new iTransformComponent());
    auto *audioSourceStereo = stereoEntity->addComponent(new iAudioSourceComponent());
    audioSourceStereo->setSound(_soundLeftRight);
    audioSourceStereo->setLoop(true);
    audioSourceStereo->setGain(0.3f);
    audioSourceStereo->play();

    iEntitySystemModule::getInstance().activateScene(scene);

    _timerHandle = new iTimerHandle(iTimerTickDelegate(this, &ExampleSound::onUpdate), iaTime::fromMilliseconds(10));
    _timerHandle->start();
}

void ExampleSound::onUpdate(const iaTime &time)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr rotateEntity = scene->getEntity(_rotateEntityID);
    if (rotateEntity != nullptr)
    {
        if (auto *transform = rotateEntity->getComponent<iTransformComponent>())
        {
            transform->rotate(iaQuaterniond::fromEuler(iaVector3d(0.0, 0.03, 0.0)));
        }
    }
}

void ExampleSound::onDeinit()
{
    if (_timerHandle != nullptr)
    {
        delete _timerHandle;
        _timerHandle = nullptr;
    }

    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }

    _soundBeep = nullptr;
    _soundLeftRight = nullptr;
}
