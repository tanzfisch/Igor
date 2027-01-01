// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "EntityOverlay.h"
#include "../../outliner/WriteProtection.h"

#include <cmath>

EntityOverlay::EntityOverlay(iViewPtr view)
    : _view(view)
{
}

void EntityOverlay::setOverlayMode(OverlayMode mode)
{
    _overlayMode = mode;

    auto scene = iEntitySystemModule::getInstance().getScene(_entitySceneID);
    if(scene == nullptr)
    {
        return;
    }

    auto entity = scene->getEntity(_entityID);
    if(entity == nullptr)
    {
        return;
    }

    const bool accepted = accepts(_overlayMode, entity);
    _hiddenByWriteProtection = accepted && WriteProtection::getInstance().isWriteProtected(entity);
    setActive(accepted && !_hiddenByWriteProtection);
}

OverlayMode EntityOverlay::getOverlayMode() const
{
    return _overlayMode;
}

void EntityOverlay::setActive(bool active)
{
    _active = active;
}

bool EntityOverlay::isActive() const
{
    return _active;
}

bool EntityOverlay::onMouseKeyDownEvent(const iEventMouseKeyDown &event)
{
    return false;
}

bool EntityOverlay::onMouseKeyUpEvent(const iEventMouseKeyUp &event)
{
    return false;
}

bool EntityOverlay::onMouseMoveEvent(const iEventMouseMove &event)
{
    return false;
}

bool EntityOverlay::onKeyDown(const iEventKeyDown &event)
{
    return false;
}

iViewPtr EntityOverlay::getView() const
{
    return _view;
}

void EntityOverlay::setEntity(const iEntitySceneID &entitySceneID, const iEntityID &entityID)
{
    _entityID = entityID;
    _entitySceneID = entitySceneID;

    auto scene = iEntitySystemModule::getInstance().getScene(_entitySceneID);
    if(scene == nullptr)
    {
        return;
    }

    auto entity = scene->getEntity(_entityID);
    if(entity == nullptr)
    {
        return;
    }

    const bool accepted = accepts(_overlayMode, entity);
    _hiddenByWriteProtection = accepted && WriteProtection::getInstance().isWriteProtected(entity);
    setActive(accepted && !_hiddenByWriteProtection);
}

void EntityOverlay::refreshWriteProtection()
{
    auto entity = WriteProtection::findEntity(_entitySceneID, _entityID);
    if (entity == nullptr)
    {
        return;
    }

    if (WriteProtection::getInstance().isWriteProtected(entity))
    {
        if (isActive())
        {
            _hiddenByWriteProtection = true;
            setActive(false);
        }
    }
    else if (_hiddenByWriteProtection)
    {
        _hiddenByWriteProtection = false;
        setActive(accepts(_overlayMode, entity));
    }
}

void EntityOverlay::resetEntity()
{
    _hiddenByWriteProtection = false;

    _entityID = iEntityID::getInvalid();
    _entitySceneID = iEntitySceneID::getInvalid();
    setActive(false);
}

const iEntityID &EntityOverlay::getEntityID() const
{
    return _entityID;
}

const iEntityID &EntityOverlay::getSceneID() const
{
    return _entitySceneID;
}

iMeshPtr EntityOverlay::createTranslateMesh()
{
    iMeshBuilder meshBuilder;
    meshBuilder.setJoinVertices(false);

    iaMatrixf matrix;

    matrix.translate(0, 1.5, 0);
    matrix.scale(0.1, 0.5, 0.1);
    meshBuilder.setMatrix(matrix);
    iMeshBuilderUtils::addCone(meshBuilder, 1, 1, 6);

    matrix.identity();
    matrix.scale(0.025, 1.5, 0.025);
    meshBuilder.setMatrix(matrix);
    iMeshBuilderUtils::addCylinder(meshBuilder, 1, 1, 6);

    meshBuilder.calcNormals(true);

    return meshBuilder.createMesh();
}

iMeshPtr EntityOverlay::createCylinder()
{
    iMeshBuilder meshBuilder;
    meshBuilder.setJoinVertices(true);

    iaMatrixf matrix;
    matrix.scale(0.025, 1.5, 0.025);
    meshBuilder.setMatrix(matrix);
    iMeshBuilderUtils::addCylinder(meshBuilder, 1, 1, 6);

    meshBuilder.calcNormals(true);

    return meshBuilder.createMesh();
}

iMeshPtr EntityOverlay::createRingMesh()
{
    iMeshBuilder meshBuilder;
    iMeshBuilderUtils::addTorus(meshBuilder, 2.0f, 0.04f, 0.04f, 64, 8);
    meshBuilder.calcNormals(true);
    return meshBuilder.createMesh();
}

float64 EntityOverlay::calcRotationAngle(const iaVector3d &center, const iaVector3d &axis, float64 radius,
    const iaVector3d &fromOrigin, const iaVector3d &fromDirection,
    const iaVector3d &toOrigin, const iaVector3d &toDirection)
{
    if (fromDirection.length2() < 1e-20 ||
        toDirection.length2() < 1e-20 ||
        radius <= 0.0)
    {
        return 0.0;
    }

    iaVector3d dirFrom = fromDirection;
    dirFrom.normalize();
    iaVector3d dirTo = toDirection;
    dirTo.normalize();

    const float64 denomFrom = dirFrom.dot(axis);
    const float64 denomTo = dirTo.dot(axis);

    // a ring seen edge-on can't be intersected reliably, use movement across the ring plane instead
    const float64 edgeOnThreshold = 0.2;
    if (std::abs(denomFrom) >= edgeOnThreshold &&
        std::abs(denomTo) >= edgeOnThreshold)
    {
        const float64 tFrom = (center - fromOrigin).dot(axis) / denomFrom;
        const float64 tTo = (center - toOrigin).dot(axis) / denomTo;

        if (tFrom >= 0.0 &&
            tTo >= 0.0)
        {
            iaVector3d a = fromOrigin + dirFrom * tFrom - center;
            iaVector3d b = toOrigin + dirTo * tTo - center;
            a -= axis * a.dot(axis);
            b -= axis * b.dot(axis);

            const float64 minLength = radius * 0.05;
            if (a.length() < minLength ||
                b.length() < minLength)
            {
                return 0.0;
            }

            return std::atan2((a % b).dot(axis), a.dot(b));
        }
    }

    iaVector3d towardCamera = fromOrigin - center;
    if (towardCamera.length2() < 1e-20)
    {
        towardCamera = dirFrom * -1.0;
    }
    towardCamera.normalize();

    iaVector3d tangent = axis % towardCamera;
    if (tangent.length2() < 1e-20)
    {
        return 0.0;
    }
    tangent.normalize();

    const float64 fFrom = dirFrom.dot(towardCamera);
    const float64 fTo = dirTo.dot(towardCamera);
    if (std::abs(fFrom) < 1e-12 ||
        std::abs(fTo) < 1e-12)
    {
        return 0.0;
    }

    const iaVector3d pFrom = fromOrigin + dirFrom * ((center - fromOrigin).dot(towardCamera) / fFrom);
    const iaVector3d pTo = toOrigin + dirTo * ((center - toOrigin).dot(towardCamera) / fTo);

    const float64 angle = (pTo - pFrom).dot(tangent) / radius;
    return std::isfinite(angle) ? angle : 0.0;
}

void EntityOverlay::rotateByMouse(const iEventMouseMove &event, const iaVector3d &center, float64 scale,
    const iaVector3d &localAxis, iTransformComponentPtr transform)
{
    const iaVector2d from = event.getLastPosition().convert<float64>();
    const iaVector2d to = event.getPosition().convert<float64>();

    const iaVector3d fromNear = getView()->unProject(iaVector3d(from._x, from._y, 0.0));
    const iaVector3d fromFar = getView()->unProject(iaVector3d(from._x, from._y, 1.0));
    const iaVector3d toNear = getView()->unProject(iaVector3d(to._x, to._y, 0.0));
    const iaVector3d toFar = getView()->unProject(iaVector3d(to._x, to._y, 1.0));

    const iaVector3d worldAxis = transform->getWorldOrientation().rotate(localAxis);
    const float64 angle = calcRotationAngle(center, worldAxis, 2.0 * scale,
        fromNear, fromFar - fromNear, toNear, toFar - toNear);

    if (angle != 0.0 &&
        std::isfinite(angle))
    {
        const iaQuaterniond q = iaQuaterniond::fromAxisAngle(localAxis, angle);
        transform->setOrientation(transform->getOrientation() * q);
    }
}
