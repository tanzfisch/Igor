// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "Example3D.h"

Example3D::Example3D(iWindowPtr window)
    : ExampleBase(window, "3D Scene", true, "igor_skybox_debug")
{
}

void Example3D::onInit()
{
    getView().setScene(iProject::getInstance().getRootScene());

    _cameraPitch = iEntityID("1cab-7c99-336d-bea8");
    _cameraHeading = iEntityID("4947-14df-579b-f91e");
    _camera = iEntityID("5519-2542-cbb0-c27d");
}

void Example3D::onEvent(iEvent &event)
{
    // first call example base
    ExampleBase::onEvent(event);

    event.dispatch<iEventMouseMove>(IGOR_BIND_EVENT_FUNCTION(Example3D::onMouseMoveEvent));
    event.dispatch<iEventMouseWheel>(IGOR_BIND_EVENT_FUNCTION(Example3D::onMouseWheelEvent));
    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(Example3D::onKeyDown));
    event.dispatch<iEventMouseKeyDown>(IGOR_BIND_EVENT_FUNCTION(Example3D::onMouseKeyDownEvent));
    event.dispatch<iEventMouseKeyUp>(IGOR_BIND_EVENT_FUNCTION(Example3D::onMouseKeyUpEvent));
}

bool Example3D::onMouseKeyDownEvent(iEventMouseKeyDown &event)
{
    if (event.getKey() == iKeyCode::MouseLeft)
    {
        // hidden cursor is needed for pointer warps to work under XWayland
        iMouse::getInstance().hideCursor(true);
        iMouse::getInstance().setCenter();
        return true;
    }

    return false;
}

bool Example3D::onMouseKeyUpEvent(iEventMouseKeyUp &event)
{
    if (event.getKey() == iKeyCode::MouseLeft)
    {
        iMouse::getInstance().hideCursor(false);
        return true;
    }

    return false;
}

bool Example3D::onKeyDown(iEventKeyDown &event)
{
    return false;
}

bool Example3D::onMouseMoveEvent(iEventMouseMove &event)
{
    auto scene = iProject::getInstance().getRootScene();

    const auto from = event.getLastPosition();
    const auto to = event.getPosition();

    if (iMouse::getInstance().getLeftButton())
    {
        auto pitch = scene->getEntity(_cameraPitch)->getComponent<iTransformComponent>();
        auto heading = scene->getEntity(_cameraHeading)->getComponent<iTransformComponent>();

        pitch->rotate(iaQuaterniond::fromEuler(iaVector3d((to._y - from._y) * 0.005f, 0.0, 0.0)));
        heading->rotate(iaQuaterniond::fromEuler(iaVector3d(0.0, (to._x - from._x) * 0.005f, 0.0)));

        iMouse::getInstance().setCenter();
    }

    return true;
}

bool Example3D::onMouseWheelEvent(iEventMouseWheel &event)
{
    auto scene = iProject::getInstance().getRootScene();
    auto translation = scene->getEntity(_camera)->getComponent<iTransformComponent>();

    if (event.getWheelDelta() < 0)
    {
        translation->translate(iaVector3d(0, 0, 1));
    }
    else
    {
        translation->translate(iaVector3d(0, 0, -1));
    }

    return true;
}

iaString Example3D::getHelpString()
{
    iaString help = "\n"
                    "[MouseWheel] Zoom\n"
                    "[LeftMouseDrag] Rotate cam\n";

    iaString result = ExampleBase::getHelpString();
    result += help;

    return result;
}