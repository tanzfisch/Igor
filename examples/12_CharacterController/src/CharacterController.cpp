// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "CharacterController.h"
#include <igor/physics/iPhysicsJoint.h>

CharacterController::CharacterController(iEntityScenePtr scene, int64 materialID, const iaMatrixd &matrix)
{
    _sceneID = scene->getID();

    iaMatrixd transformCollision;
    transformCollision.translate(_stepHeight, 0, 0);
    transformCollision.rotate(M_PI * 0.5, iaAxis::Z);
    iPhysicsCollision *collision = iPhysics::getInstance().createCapsule(_characterRadius, _characterRadius, _characterHeight - _stepHeight, transformCollision);
    iPhysicsBody *charBody = iPhysics::getInstance().createBody(collision);
    _bodyID = charBody->getID();
    charBody->setMass(_mass);
    charBody->registerForceAndTorqueDelegate(iApplyForceAndTorqueDelegate(this, &CharacterController::onApplyForceAndTorque));
    charBody->setMaterial(materialID);
    charBody->setLinearDamping(0);
    iPhysics::getInstance().destroyCollision(collision);

    _collisionCast = iPhysics::getInstance().createCapsule(_characterRadius, _characterRadius, _characterHeight - _stepHeight, transformCollision);

    iEntityPtr rootEnt = scene->createEntity("character_root");
    auto *rootXform = rootEnt->addComponent(new iTransformComponent());
    rootXform->setMatrix(matrix);
    _rootEntityID = rootEnt->getID();

    iEntityPtr headingEnt = scene->createEntity("character_heading");
    headingEnt->setParent(rootEnt);
    headingEnt->addComponent(new iTransformComponent());
    _headingEntityID = headingEnt->getID();

    iEntityPtr pitchEnt = scene->createEntity("character_pitch");
    pitchEnt->setParent(headingEnt);
    pitchEnt->addComponent(new iTransformComponent(iaVector3d(0.0, _headHeight, 0.0)));
    _pitchEntityID = pitchEnt->getID();

    iEntityPtr headEnt = scene->createEntity("character_head");
    headEnt->setParent(pitchEnt);
    headEnt->addComponent(new iTransformComponent(iaVector3d(0.0, 0.1, 0.0)));
    _headEntityID = headEnt->getID();

    iPhysics::getInstance().bindEntity(charBody, rootEnt);

    iPhysicsJoint *joint = iPhysics::getInstance().createJoint(charBody, nullptr, 4);
    joint->registerSubmitConstraintsDelegate(iSubmitConstraintsDelegate(this, &CharacterController::onSubmitConstraints));
}

CharacterController::~CharacterController()
{
    iPhysics::getInstance().destroyBody(_bodyID);
    iPhysics::getInstance().destroyCollision(_collisionCast);
}

void CharacterController::setForce(const iaVector3d &force)
{
    _force = force;
}

iaVector3d CharacterController::getForce() const
{
    return _force;
}

iEntityPtr CharacterController::getRootEntity() const
{
    auto scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    return scene != nullptr ? scene->getEntity(_rootEntityID) : nullptr;
}

iEntityPtr CharacterController::getHeadingEntity() const
{
    auto scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    return scene != nullptr ? scene->getEntity(_headingEntityID) : nullptr;
}

iEntityPtr CharacterController::getPitchEntity() const
{
    auto scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    return scene != nullptr ? scene->getEntity(_pitchEntityID) : nullptr;
}

iEntityPtr CharacterController::getHeadEntity() const
{
    auto scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    return scene != nullptr ? scene->getEntity(_headEntityID) : nullptr;
}

CharacterController::State CharacterController::getState() const
{
    return _state;
}

void CharacterController::onApplyForceAndTorque(iPhysicsBody *body, float64 timestep)
{
    iaVector3d totalForce = _force;
    totalForce._y -= _mass * IGOR_EARTH_GRAVITY;
    body->setForce(totalForce);
}

void CharacterController::onSubmitConstraints(iPhysicsJoint *joint, float64 timestep)
{
    (void)joint;
    (void)timestep;
}
