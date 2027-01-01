// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "Ascent.h"

Ascent::Ascent(iWindowPtr window)
    : ExampleBase(window, "Ascent")
{
}

void Ascent::onInit()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("AscentScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    iPhysicsMaterial *materialTerrain = iPhysics::getInstance().createMaterial("terrain");
    _terrainMaterialID = materialTerrain->getID();
    iPhysics::getInstance().start();

    iEntityPtr camera = scene->createEntity("camera");
    camera->addComponent(new iTransformComponent(iaVector3d(0.0, 50.0, 50.0)));
    camera->addComponent(new iCameraComponent());
    camera->addComponent(new iLODTriggerComponent());
    _cameraEntityID = camera->getID();

    iEntityPtr light = scene->createEntity("light");
    light->addComponent(new iTransformComponent(iaVector3d(100.0, 200.0, 100.0)));
    auto *lightComp = light->addComponent(new iLightComponent());
    lightComp->setAmbient(0.3f, 0.3f, 0.3f);
    lightComp->setDiffuse(0.8f, 0.8f, 0.8f);
    lightComp->setSpecular(1.0f, 1.0f, 1.0f);

    iEntityPtr terrain = scene->createEntity("terrain");
    terrain->addComponent(new iTransformComponent());
    auto *voxelTerrain = terrain->addComponent(new iVoxelTerrainComponent());
    voxelTerrain->setPhysicsMaterialID(_terrainMaterialID);
    _terrainEntityID = terrain->getID();

    iEntitySystemModule::getInstance().activateScene(scene);
}

void Ascent::onDeinit()
{
    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }
}

void Ascent::onUpdate()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr cam = scene->getEntity(_cameraEntityID);
    if (cam == nullptr)
    {
        return;
    }

    auto *transform = cam->getComponent<iTransformComponent>();
    if (transform == nullptr)
    {
        return;
    }

    iaVector3d delta;
    if (_front) delta._z -= 1.0;
    if (_back) delta._z += 1.0;
    if (_left) delta._x -= 1.0;
    if (_right) delta._x += 1.0;
    if (_up) delta._y += 1.0;
    if (_down) delta._y -= 1.0;

    if (delta.length2() > 0.0)
    {
        delta.normalize();
        delta *= 2.0;
        transform->translate(delta);
    }
}

void Ascent::onEvent(iEvent &event)
{
    ExampleBase::onEvent(event);
    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(Ascent::onKeyDown));
    event.dispatch<iEventKeyUp>(IGOR_BIND_EVENT_FUNCTION(Ascent::onKeyUp));
}

bool Ascent::onKeyDown(iEventKeyDown &event)
{
    switch (event.getKey())
    {
    case iKeyCode::W: _front = true; return true;
    case iKeyCode::S: _back = true; return true;
    case iKeyCode::A: _left = true; return true;
    case iKeyCode::D: _right = true; return true;
    case iKeyCode::Q: _up = true; return true;
    case iKeyCode::E: _down = true; return true;
    default: return false;
    }
}

bool Ascent::onKeyUp(iEventKeyUp &event)
{
    switch (event.getKey())
    {
    case iKeyCode::W: _front = false; return true;
    case iKeyCode::S: _back = false; return true;
    case iKeyCode::A: _left = false; return true;
    case iKeyCode::D: _right = false; return true;
    case iKeyCode::Q: _up = false; return true;
    case iKeyCode::E: _down = false; return true;
    default: return false;
    }
}
