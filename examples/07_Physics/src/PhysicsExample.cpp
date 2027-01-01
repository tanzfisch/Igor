// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "PhysicsExample.h"

PhysicsExample::PhysicsExample(iWindowPtr window)
    : ExampleBase(window, "Physics", true, "igor_skybox_debug")
{
}

void PhysicsExample::onInit()
{
    iApplication::getInstance().pause(true);
    iPhysics::getInstance().setSimulationRate(60);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("PhysicsScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    iaMatrixd offsetFloor;
    std::vector<iPhysicsCollision *> collisions;
    collisions.push_back(iPhysics::getInstance().createBox(10, 1, 50, offsetFloor));
    collisions.push_back(iPhysics::getInstance().createBox(50, 1, 10, offsetFloor));
    offsetFloor.translate(0, -5, 0);
    collisions.push_back(iPhysics::getInstance().createBox(50, 1, 50, offsetFloor));
    iPhysicsCollision *floorCollision = iPhysics::getInstance().createCompound(collisions);
    iPhysicsBody *floorBody = iPhysics::getInstance().createBody(floorCollision);
    floorBody->setMass(0);
    iaMatrixd floorMatrix;
    floorMatrix.translate(0, -1, 0);
    floorBody->setMatrix(floorMatrix);
    _bodyIDs.push_back(floorBody->getID());

    iaMatrixd offsetBox;
    iPhysicsCollision *boxCollision = iPhysics::getInstance().createBox(1, 1, 1, offsetBox);
    iModelPtr crateModel = iResourceManager::getInstance().requestResource<iModel>("example_model_crate");

    iaRandomNumberGenerator rand;
    rand.setSeed(1337);

    for (int x = -6; x < 7; x += 3)
    {
        for (int z = -6; z < 7; z += 3)
        {
            for (int y = 20; y < 30; y += 3)
            {
                iEntityPtr crate = scene->createEntity("crate");
                crate->addComponent(new iTransformComponent(
                    iaVector3d(x, y, z),
                    iaQuaterniond::fromEuler(iaVector3d(rand.getNext(), rand.getNext(), rand.getNext()))));
                crate->addComponent(new iMeshReferenceComponent(crateModel));
                crate->addComponent(new iMeshRenderComponent());

                iPhysicsBody *boxBody = iPhysics::getInstance().createBody(boxCollision);
                boxBody->setMass(1000);
                boxBody->registerForceAndTorqueDelegate(iApplyForceAndTorqueDelegate(this, &PhysicsExample::onApplyForceAndTorque));
                iPhysics::getInstance().bindEntity(boxBody, crate);
                _bodyIDs.push_back(boxBody->getID());
            }
        }
    }

    for (int z = -24; z < 25; z += 4)
    {
        for (int x = -24; x < 25; x += 4)
        {
            for (int i = 0; i < 5; ++i)
            {
                iEntityPtr cube = scene->createEntity("cube");
                cube->addComponent(new iTransformComponent(iaVector3d(x, i, z)));
                cube->addComponent(new iMeshReferenceComponent(crateModel));
                cube->addComponent(new iMeshRenderComponent());

                auto *physicsComp = cube->addComponent(new iPhysicsBodyComponent());
                physicsComp->addBox(1, 1, 1, offsetBox);
                physicsComp->finalizeCollision();
                physicsComp->setMass(100);
                physicsComp->setForceAndTorqueDelegate(iApplyForceAndTorqueDelegate(this, &PhysicsExample::onApplyForceAndTorque));
            }
        }
    }

    iPhysics::getInstance().destroyCollision(floorCollision);
    iPhysics::getInstance().destroyCollision(boxCollision);
    for (auto collision : collisions)
    {
        iPhysics::getInstance().destroyCollision(collision);
    }

    iEntityPtr heading = scene->createEntity("cameraHeading");
    heading->addComponent(new iTransformComponent(iaVector3d(), iaQuaterniond::fromEuler(iaVector3d(0.0, 0.4, 0.0))));
    _cameraHeading = heading->getID();

    iEntityPtr pitch = scene->createEntity("cameraPitch");
    pitch->setParent(heading);
    pitch->addComponent(new iTransformComponent(iaVector3d(), iaQuaterniond::fromEuler(iaVector3d(-0.4, 0.0, 0.0))));
    _cameraPitch = pitch->getID();

    iEntityPtr translation = scene->createEntity("cameraTranslation");
    translation->setParent(pitch);
    translation->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 80.0)));
    _cameraTranslation = translation->getID();

    iEntityPtr camera = scene->createEntity("camera");
    camera->setParent(translation);
    camera->addComponent(new iTransformComponent());
    camera->addComponent(new iCameraComponent());

    iEntityPtr light = scene->createEntity("light");
    light->addComponent(new iTransformComponent(iaVector3d(100.0, 100.0, 100.0)));
    auto *lightComp = light->addComponent(new iLightComponent());
    lightComp->setAmbient(0.3f, 0.3f, 0.3f);
    lightComp->setDiffuse(0.8f, 0.8f, 0.8f);
    lightComp->setSpecular(1.0f, 1.0f, 1.0f);

    iEntitySystemModule::getInstance().activateScene(scene);
}

void PhysicsExample::onDeinit()
{
    for (auto bodyID : _bodyIDs)
    {
        iPhysics::getInstance().destroyBody(bodyID);
    }
    _bodyIDs.clear();

    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }
}

void PhysicsExample::onApplyForceAndTorque(iPhysicsBody *body, float64 timestep)
{
    float64 Ixx;
    float64 Iyy;
    float64 Izz;
    float64 mass;
    iaVector3d force;

    iPhysics::getInstance().getMassMatrix(body->getNewtonBody(), mass, Ixx, Iyy, Izz);
    force.set(0.0, -mass * IGOR_EARTH_GRAVITY, 0.0);
    body->setForce(force);
}

void PhysicsExample::onEvent(iEvent &event)
{
    ExampleBase::onEvent(event);

    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(PhysicsExample::onKeyDown));
    event.dispatch<iEventMouseMove>(IGOR_BIND_EVENT_FUNCTION(PhysicsExample::onMouseMoveEvent));
    event.dispatch<iEventMouseWheel>(IGOR_BIND_EVENT_FUNCTION(PhysicsExample::onMouseWheelEvent));
}

bool PhysicsExample::onKeyDown(iEventKeyDown &event)
{
    switch (event.getKey())
    {
    case iKeyCode::Space:
        iApplication::getInstance().pause(!iApplication::getInstance().isPaused());
        return true;
    }

    return false;
}

bool PhysicsExample::onMouseMoveEvent(iEventMouseMove &event)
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

        float64 headingDelta = static_cast<float64>(from._x - to._x) * 0.0005;
        float64 pitchDelta = static_cast<float64>(from._y - to._y) * 0.0005;

        if (auto *pitch = scene->getEntity(_cameraPitch)->getComponent<iTransformComponent>())
        {
            pitch->rotate(iaQuaterniond::fromEuler(iaVector3d(pitchDelta, 0.0, 0.0)));
        }
        if (auto *heading = scene->getEntity(_cameraHeading)->getComponent<iTransformComponent>())
        {
            heading->rotate(iaQuaterniond::fromEuler(iaVector3d(0.0, headingDelta, 0.0)));
        }

        iMouse::getInstance().setCenter();
        return true;
    }

    return false;
}

bool PhysicsExample::onMouseWheelEvent(iEventMouseWheel &event)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return false;
    }

    if (auto *trans = scene->getEntity(_cameraTranslation)->getComponent<iTransformComponent>())
    {
        if (event.getWheelDelta() < 0)
        {
            trans->translate(iaVector3d(0.0, 0.0, 10.0));
        }
        else
        {
            trans->translate(iaVector3d(0.0, 0.0, -10.0));
        }
    }

    return true;
}

iaString PhysicsExample::getHelpString()
{
    iaString help = "\n[Space] Toggle physics on/off\n";
    iaString result = ExampleBase::getHelpString();
    result += help;
    return result;
}
