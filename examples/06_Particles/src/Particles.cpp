// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "Particles.h"

Particles::Particles(iWindowPtr window)
    : ExampleBase(window, "Particles", true, "example_texture_skybox")
{
}

void Particles::onInit()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("ParticlesScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    iEntityPtr heading = scene->createEntity("camera heading");
    heading->addComponent(new iTransformComponent(iaVector3d(), iaQuaterniond::fromEuler(iaVector3d(-0.5, 0.1, 0.0))));
    _cameraHeading = heading->getID();

    iEntityPtr pitch = scene->createEntity("camera pitch");
    pitch->setParent(heading);
    pitch->addComponent(new iTransformComponent());
    _cameraPitch = pitch->getID();

    iEntityPtr translation = scene->createEntity("camera translation");
    translation->setParent(pitch);
    translation->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 120.0)));
    _cameraTranslation = translation->getID();

    iEntityPtr camera = scene->createEntity("camera");
    camera->setParent(translation);
    camera->addComponent(new iTransformComponent());
    camera->addComponent(new iCameraComponent());

    _shader = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_particles");

    createWaveParticleSystem(scene);
    createDotParticleSystem(scene);
    createSmokeParticleSystem(scene);
    createRingParticleSystem(scene);
    createFontainParticleSystem(scene);
    createFireParticleSystem(scene);

    iEntitySystemModule::getInstance().activateScene(scene);

    _animationTimingHandle = new iTimerHandle(iTimerTickDelegate(this, &Particles::onUpdate), iaTime::fromMilliseconds(100));
    _animationTimingHandle->start();
}

void Particles::createWaveParticleSystem(iEntityScenePtr scene)
{
    iaKeyFrameGraphColor4f colorGradient;
    colorGradient.setValue(1.0f, iaColor4f(0.0f, 0.0f, 0.0f, 0.0f));
    colorGradient.setValue(0.5f, iaColor4f(1.0f, 1.0f, 0.0f, 1.0f));
    colorGradient.setValue(0.0f, iaColor4f(0.0f, 0.0f, 0.0f, 0.0f));

    iaKeyFrameGraphVector2f velocity;
    velocity.setValue(0.0f, iaVector2f(0.2f, 0.4f));

    iaKeyFrameGraphVector2f maxAge;
    maxAge.setValue(0.0f, iaVector2f(0.7f, 1.0f));

    iaKeyFrameGraphVector2f size;
    size.setValue(0.0f, iaVector2f(2.0f, 3.0f));

    iaKeyFrameGraphf emission;
    emission.setValue(0.0f, 5.0f);

    iaKeyFrameGraphVector2f startOrientation;
    startOrientation.setValue(0.0f, iaVector2f(0.0f, 2.0f * static_cast<float32>(M_PI)));

    iEntityPtr emitterEnt = scene->createEntity("wave emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(-30.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Point);
    _waveEmitterID = emitterEnt->getID();

    iEntityPtr psEnt = scene->createEntity("wave particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    auto &ps = psComp->getParticleSystem();
    ps.setColorGradient(colorGradient);
    ps.setStartVelocityGradient(velocity);
    ps.setStartAgeGradient(maxAge);
    ps.setStartSizeGradient(size);
    ps.setEmissionGradient(emission);
    ps.setStartOrientationGradient(startOrientation);
    psComp->setEmitter(emitterEnt->getID());

    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::createDotParticleSystem(iEntityScenePtr scene)
{
    iEntityPtr emitterEnt = scene->createEntity("dot emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(-15.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Point);

    iEntityPtr psEnt = scene->createEntity("dot particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEnt->getID());
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::createSmokeParticleSystem(iEntityScenePtr scene)
{
    iEntityPtr emitterEnt = scene->createEntity("smoke emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Disc);
    emitter->setSize(3.0f);

    iEntityPtr psEnt = scene->createEntity("smoke particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEnt->getID());
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::createRingParticleSystem(iEntityScenePtr scene)
{
    iEntityPtr emitterEnt = scene->createEntity("ring emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(15.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Circle);
    emitter->setSize(5.0f);
    _circleEmitterID = emitterEnt->getID();

    iEntityPtr psEnt = scene->createEntity("ring particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEnt->getID());
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::createFontainParticleSystem(iEntityScenePtr scene)
{
    iEntityPtr emitterEnt = scene->createEntity("fountain emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(30.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Sphere);
    emitter->setSize(1.5f);

    iEntityPtr psEnt = scene->createEntity("fountain particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEnt->getID());
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::createFireParticleSystem(iEntityScenePtr scene)
{
    iEntityPtr emitterEnt = scene->createEntity("fire emitter");
    emitterEnt->addComponent(new iTransformComponent(iaVector3d(45.0, 0.0, 0.0)));
    auto *emitter = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitter->setEmitterType(iEmitterType::Cube);
    emitter->setSize(2.0f);

    iEntityPtr psEnt = scene->createEntity("fire particles");
    psEnt->addComponent(new iTransformComponent());
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setEmitter(emitterEnt->getID());
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, _shader}});
    psComp->setMaterial(iResourceManager::getInstance().loadResource<iMaterial>(param));
    psComp->start();
    _particleSystemIDs.push_back(psEnt->getID());
}

void Particles::onUpdate(const iaTime &time)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    if (auto circleEnt = scene->getEntity(_circleEmitterID))
    {
        if (auto *t = circleEnt->getComponent<iTransformComponent>())
        {
            t->rotate(iaQuaterniond::fromEuler(iaVector3d(0.0, 0.05, 0.0)));
        }
    }
    if (auto waveEnt = scene->getEntity(_waveEmitterID))
    {
        if (auto *t = waveEnt->getComponent<iTransformComponent>())
        {
            t->setPosition(iaVector3d(-30.0, std::sin(time.getSeconds() * 2.0) * 5.0, 0.0));
        }
    }
}

void Particles::onDeinit()
{
    if (_animationTimingHandle != nullptr)
    {
        delete _animationTimingHandle;
        _animationTimingHandle = nullptr;
    }

    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }

    _shader = nullptr;
}

void Particles::onEvent(iEvent &event)
{
    ExampleBase::onEvent(event);
    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(Particles::onKeyDown));
    event.dispatch<iEventMouseMove>(IGOR_BIND_EVENT_FUNCTION(Particles::onMouseMoveEvent));
    event.dispatch<iEventMouseWheel>(IGOR_BIND_EVENT_FUNCTION(Particles::onMouseWheelEvent));
}

bool Particles::onKeyDown(iEventKeyDown &event)
{
    if (event.getKey() == iKeyCode::Space)
    {
        iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
        if (scene != nullptr)
        {
            for (const auto &id : _particleSystemIDs)
            {
                if (auto ent = scene->getEntity(id))
                {
                    if (auto *ps = ent->getComponent<iParticleSystemComponent>())
                    {
                        if (ps->isRunning())
                        {
                            ps->stop();
                        }
                        else
                        {
                            ps->start();
                        }
                    }
                }
            }
        }
        return true;
    }
    return false;
}

bool Particles::onMouseMoveEvent(iEventMouseMove &event)
{
    if (iMouse::getInstance().getLeftButton())
    {
        iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
        if (scene == nullptr)
        {
            return false;
        }
        const auto from = event.getLastPosition();
        const auto to = event.getPosition();
        if (auto *pitch = scene->getEntity(_cameraPitch)->getComponent<iTransformComponent>())
        {
            pitch->rotate(iaQuaterniond::fromEuler(iaVector3d((from._y - to._y) * 0.005, 0.0, 0.0)));
        }
        if (auto *heading = scene->getEntity(_cameraHeading)->getComponent<iTransformComponent>())
        {
            heading->rotate(iaQuaterniond::fromEuler(iaVector3d(0.0, (from._x - to._x) * 0.005, 0.0)));
        }
        iMouse::getInstance().setCenter();
        return true;
    }
    return false;
}

bool Particles::onMouseWheelEvent(iEventMouseWheel &event)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return false;
    }
    if (auto *trans = scene->getEntity(_cameraTranslation)->getComponent<iTransformComponent>())
    {
        trans->translate(iaVector3d(0.0, 0.0, event.getWheelDelta() < 0 ? 5.0 : -5.0));
    }
    return true;
}

iaString Particles::getHelpString()
{
    iaString help = "\n[Space] Start/Stop particle systems\n";
    iaString result = ExampleBase::getHelpString();
    result += help;
    return result;
}
