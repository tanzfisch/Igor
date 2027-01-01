// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "LSystems.h"
#include "PlantMeshGenerator.h"

LSystems::LSystems(iWindowPtr window)
    : ExampleBase(window, "L-Systems", true, "igor_skybox_debug")
{
}

void LSystems::onInit()
{
    iModelFactory::registerModelDataIO("pmg", &PlantMeshGenerator::createInstance);

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("LSystemsScene");
    _sceneID = scene->getID();
    getView().setScene(_sceneID);

    iEntityPtr heading = scene->createEntity("camera heading");
    heading->addComponent(new iTransformComponent(iaVector3d(), iaQuaterniond::fromEuler(iaVector3d(0.0, 0.3, 0.0))));
    _cameraHeading = heading->getID();

    iEntityPtr pitch = scene->createEntity("camera pitch");
    pitch->setParent(heading);
    pitch->addComponent(new iTransformComponent(iaVector3d(), iaQuaterniond::fromEuler(iaVector3d(-0.3, 0.0, 0.0))));
    _cameraPitch = pitch->getID();

    iEntityPtr translation = scene->createEntity("camera translation");
    translation->setParent(pitch);
    translation->addComponent(new iTransformComponent(iaVector3d(0.0, 3.0, 15.0)));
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

    _shader = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_default");
    _trunkColor.set(0.35f, 0.25f, 0.15f);
    _branchColor.set(0.35f, 0.25f, 0.15f);
    _budColor.set(0.8f, 0.6f, 0.2f);
    _flowerColor.set(0.9f, 0.2f, 0.3f);
    _leafColor.set(0.2f, 0.6f, 0.2f);

    _lSystem.clear();
    _lSystem.setRule('A', "F[+AL][-AL]FA");
    _axiom = "A";
    _iterations = 4;

    generatePlant();
    iEntitySystemModule::getInstance().activateScene(scene);
}

void LSystems::generatePlant()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    if (_plantEntity.isValid())
    {
        scene->destroyEntity(_plantEntity);
        _plantEntity = iEntityID::getInvalid();
    }

    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                       {IGOR_RESOURCE_PARAM_SUB_TYPE, iaString("pmg")},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SEED, static_cast<uint64>(_incarnation++)},
                       {IGOR_RESOURCE_SHADER, _shader},
                       {"name", iaString("plant")},
                       {"lsystem", &_lSystem},
                       {"axiom", _axiom},
                       {"iterations", _iterations},
                       {"trunkColor", _trunkColor},
                       {"branchColor", _branchColor},
                       {"budColor", _budColor},
                       {"flowerColor", _flowerColor},
                       {"leafColor", _leafColor},
                       {"segmentLength", _segmentLength},
                       {"segmentAngle", _angle}});

    iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(param);
    iEntityPtr plant = scene->createEntity("plant");
    plant->addComponent(new iTransformComponent());
    plant->addComponent(new iMeshReferenceComponent(model));
    plant->addComponent(new iMeshRenderComponent());
    _plantEntity = plant->getID();
}

void LSystems::onDeinit()
{
    if (_sceneID.isValid())
    {
        iEntitySystemModule::getInstance().destroyScene(_sceneID);
        _sceneID = iEntitySceneID::getInvalid();
    }

    iModelFactory::unregisterModelDataIO("pmg");
    _shader = nullptr;
}

void LSystems::onEvent(iEvent &event)
{
    ExampleBase::onEvent(event);
    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(LSystems::onKeyDown));
    event.dispatch<iEventMouseMove>(IGOR_BIND_EVENT_FUNCTION(LSystems::onMouseMoveEvent));
    event.dispatch<iEventMouseWheel>(IGOR_BIND_EVENT_FUNCTION(LSystems::onMouseWheelEvent));
}

bool LSystems::onKeyDown(iEventKeyDown &event)
{
    if (event.getKey() == iKeyCode::Space)
    {
        generatePlant();
        return true;
    }
    return false;
}

bool LSystems::onMouseMoveEvent(iEventMouseMove &event)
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

bool LSystems::onMouseWheelEvent(iEventMouseWheel &event)
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return false;
    }
    if (auto *trans = scene->getEntity(_cameraTranslation)->getComponent<iTransformComponent>())
    {
        trans->translate(iaVector3d(0.0, 0.0, event.getWheelDelta() < 0 ? 1.0 : -1.0));
    }
    return true;
}

iaString LSystems::getHelpString()
{
    iaString help = "\n[Space] Regenerate plant\n";
    iaString result = ExampleBase::getHelpString();
    result += help;
    return result;
}
