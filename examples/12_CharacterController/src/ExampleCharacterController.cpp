// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "ExampleCharacterController.h"

ExampleCharacterController::ExampleCharacterController(iWindowPtr window)
    : ExampleBase(window, "Character Controller", true, "igor_skybox_debug")
{
}

void ExampleCharacterController::onInit()
{
    iPhysics::getInstance().setSimulationRate(60);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("CharacterControllerScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    iPhysicsMaterial *terrainMat = iPhysics::getInstance().createMaterial("terrain");
    _terrainMaterialID = terrainMat->getID();
    iPhysicsMaterial *entityMat = iPhysics::getInstance().createMaterial("entity");
    _entityMaterialID = entityMat->getID();

    iEntityPtr floorEnt = scene->createEntity("floor");
    floorEnt->addComponent(new iTransformComponent(iaVector3d(0.0, -0.5, 0.0)));
    auto *floorPhys = floorEnt->addComponent(new iPhysicsBodyComponent());
    floorPhys->addBox(100.0, 1.0, 100.0, iaMatrixd());
    floorPhys->finalizeCollision();
    floorPhys->setMass(0.0);
    floorPhys->setMaterial(_terrainMaterialID);

    iaMatrixd startMatrix;
    startMatrix.translate(0.0, 5.0, 0.0);
    _characterController = new CharacterController(scene, _entityMaterialID, startMatrix);

    iEntityPtr camera = scene->createEntity("camera");
    camera->setParent(_characterController->getHeadEntity());
    camera->addComponent(new iTransformComponent());
    camera->addComponent(new iCameraComponent());

    iEntityPtr light = scene->createEntity("light");
    light->addComponent(new iTransformComponent(iaVector3d(100.0, 100.0, 100.0)));
    auto *lightComp = light->addComponent(new iLightComponent());
    lightComp->setAmbient(0.3f, 0.3f, 0.3f);
    lightComp->setDiffuse(0.8f, 0.8f, 0.8f);
    lightComp->setSpecular(1.0f, 1.0f, 1.0f);

    iPhysics::getInstance().start();
    iEntitySystemModule::getInstance().activateScene(scene);
}

void ExampleCharacterController::onDeinit()
{
    delete _characterController;
    _characterController = nullptr;

    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }
}

void ExampleCharacterController::onEvent(iEvent &event)
{
    ExampleBase::onEvent(event);
    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(ExampleCharacterController::onKeyDown));
    event.dispatch<iEventKeyUp>(IGOR_BIND_EVENT_FUNCTION(ExampleCharacterController::onKeyUp));
}

bool ExampleCharacterController::onKeyDown(iEventKeyDown &event)
{
    if (_characterController == nullptr)
    {
        return false;
    }

    iaVector3d force = _characterController->getForce();
    switch (event.getKey())
    {
    case iKeyCode::W: force._z = -400.0; break;
    case iKeyCode::S: force._z = 400.0; break;
    case iKeyCode::A: force._x = -400.0; break;
    case iKeyCode::D: force._x = 400.0; break;
    default: return false;
    }
    _characterController->setForce(force);
    return true;
}

bool ExampleCharacterController::onKeyUp(iEventKeyUp &event)
{
    if (_characterController == nullptr)
    {
        return false;
    }

    iaVector3d force = _characterController->getForce();
    switch (event.getKey())
    {
    case iKeyCode::W:
    case iKeyCode::S: force._z = 0.0; break;
    case iKeyCode::A:
    case iKeyCode::D: force._x = 0.0; break;
    default: return false;
    }
    _characterController->setForce(force);
    return true;
}
