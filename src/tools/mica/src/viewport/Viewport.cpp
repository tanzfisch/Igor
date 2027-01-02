// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "Viewport.h"
#include "../outliner/WriteProtection.h"
#include "../materials/MaterialDrop.h"

#include "overlay/TransformOverlay.h"
#include "overlay/LightOverlay.h"
#include "overlay/EmitterOverlay.h"

static const float64 s_wheelSensitivity = 1.2;

Viewport::Viewport()
{
    onInitUI();

    _writeProtectionListener = WriteProtection::getInstance().addListener([this]()
        {
            for (auto overlay : _entityOverlays)
            {
                overlay->refreshWriteProtection();
            }
        });

    iProject::getInstance().getProjectLoadedEvent().add(iProjectLoadedDelegate(this, &Viewport::onProjectLoaded));
    iProject::getInstance().getProjectUnloadedEvent().add(iProjectUnloadedDelegate(this, &Viewport::onProjectUnloaded));
    iProject::getInstance().getProjectReloadedEvent().add(iProjectReloadedDelegate(this, &Viewport::onProjectReloaded), false, iaExecuteType::NextFrameMainThread);
    iProject::getInstance().getProjectReloadedEvent().add(iProjectReloadedDelegate(this, &Viewport::updateSkyBox));
}

void Viewport::onInitUI()
{
    setTitle("Viewport");
    setHeaderEnabled(false);
    setDockable(true);
    setMoveable(false);
    setIgnoreChildEventConsumption(true);
    setAcceptDrop(true);

    auto boxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    boxLayout->setVerticalAlignment(iVerticalAlignment::Stretch);
    boxLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    boxLayout->setStretchIndex(1);

    _viewportScene = new iWidgetViewport();
    _viewportScene->setVerticalAlignment(iVerticalAlignment::Stretch);
    _viewportScene->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _viewportScene->getView().setName("Scene");
    _viewportScene->getView().getRenderEvent().add(iRenderDelegate(this, &Viewport::renderScene));
    _viewportScene->getView().setClearColorActive(false);
    _viewportScene->getView().setPerspective(45.0f);

    _viewportOverlay = new iWidgetViewport();
    _viewportOverlay->setVerticalAlignment(iVerticalAlignment::Stretch);
    _viewportOverlay->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _viewportOverlay->getView().setName("Overlay");
    _viewportOverlay->getView().getRenderEvent().add(iRenderDelegate(this, &Viewport::renderOverlay));
    _viewportOverlay->getView().setClearColorActive(false);
    _viewportOverlay->getView().setClearDepthActive(true);
    _viewportOverlay->getView().setPerspective(45.0f);
    _viewportOverlay->getView().setClipPlanes(1.0f, 10000.f);
    auto overlayScene = iEntitySystemModule::getInstance().createScene("Overlay");
    overlayScene->initializeOctree(iAACubed(iaVector3d(), 1000000000));
    _overlaySceneID = overlayScene->getID();
    iEntitySystemModule::getInstance().activateScene(overlayScene);
    _viewportOverlay->getView().setScene(_overlaySceneID);
    _viewportOverlay->getContextMenuEvent().add(iContextMenuDelegate(this, &Viewport::onContextMenu));

    _entityOverlays.push_back(std::make_unique<TransformOverlay>(&_viewportOverlay->getView()));
    _entityOverlays.push_back(std::make_unique<LightOverlay>(&_viewportOverlay->getView()));
    _entityOverlays.push_back(std::make_unique<EmitterOverlay>(&_viewportOverlay->getView()));

    _materialOrientationOverlay = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_orientation_plane");

    iResourceManager::getInstance().getResourceProcessedEvent().add(iResourceProcessedDelegate(this, &Viewport::onResourceLoaded), false, iaExecuteType::NextFrameMainThread);

    _materialCelShading = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_cellshading_yellow");
    _materialBoundingBox = iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_bounding_box");

    auto buttonLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, boxLayout);
    _buttonGrid = new iWidgetButton();
    _buttonGrid->setIcon("igor_icon_grid");
    _buttonGrid->setTooltip("On/Off grid");
    _buttonGrid->setMinSize(24, 24);
    _buttonGrid->getClickEvent().add(iClickDelegate(this, &Viewport::onGridClick));
    _buttonGrid->setCheckable(true);
    _buttonGrid->setChecked(_renderOverlayGrid);
    buttonLayout->addWidget(_buttonGrid);

    _buttonXYZ = new iWidgetButton();
    _buttonXYZ->setIcon("igor_icon_xyz");
    _buttonXYZ->setTooltip("On/Off orientation cross");
    _buttonXYZ->setMinSize(24, 24);
    _buttonXYZ->getClickEvent().add(iClickDelegate(this, &Viewport::onXYZClick));
    _buttonXYZ->setCheckable(true);
    _buttonXYZ->setChecked(_renderOverlayGrid);
    buttonLayout->addWidget(_buttonXYZ);

    _buttonBounds = new iWidgetButton();
    _buttonBounds->setIcon("igor_icon_bounds");
    _buttonBounds->setTooltip("On/Off mesh bounds [F12]");
    _buttonBounds->setMinSize(24, 24);
    _buttonBounds->getClickEvent().add(iClickDelegate(this, &Viewport::onBoundsClick));
    _buttonBounds->setCheckable(true);
    _buttonBounds->setChecked(_viewportScene->getView().isBoundingBoxVisible());
    buttonLayout->addWidget(_buttonBounds);

    _buttonSkyBox = new iWidgetButton();
    _buttonSkyBox->setIcon("igor_icon_skybox");
    _buttonSkyBox->setTooltip("Show Sky Box");
    _buttonSkyBox->setMinSize(24, 24);
    _buttonSkyBox->getClickEvent().add(iClickDelegate(this, &Viewport::onSkyBoxClick));
    _buttonSkyBox->setCheckable(true);
    _buttonSkyBox->setChecked(_showSkyBox);
    buttonLayout->addWidget(_buttonSkyBox);

    boxLayout->addWidget(_viewportScene);
    _viewportScene->addWidget(_viewportOverlay);
}

Viewport::~Viewport()
{
    WriteProtection::getInstance().removeListener(_writeProtectionListener);

    _viewportScene->getView().getRenderEvent().remove(iRenderDelegate(this, &Viewport::renderScene));
    _viewportOverlay->getView().getRenderEvent().remove(iRenderDelegate(this, &Viewport::renderOverlay));
    iEntitySystemModule::getInstance().destroyScene(_overlaySceneID);
}

void Viewport::onGridClick(iWidgetPtr source)
{
    _renderOverlayGrid = !_renderOverlayGrid;
    _buttonGrid->setChecked(_renderOverlayGrid);
}

void Viewport::onXYZClick(iWidgetPtr source)
{
    _renderOverlayXYZ = !_renderOverlayXYZ;
    _buttonXYZ->setChecked(_renderOverlayXYZ);
}

void Viewport::onBoundsClick(iWidgetPtr source)
{
    _viewportScene->getView().setBoundingBoxVisible(!_viewportScene->getView().isBoundingBoxVisible());
    _buttonBounds->setChecked(_viewportScene->getView().isBoundingBoxVisible());
}

void Viewport::onSkyBoxClick(iWidgetPtr source)
{
    _showSkyBox = !_showSkyBox;
    _buttonSkyBox->setChecked(_showSkyBox);
    updateSkyBox();
}

void Viewport::updateSkyBox()
{
    const bool runtime = iProject::getInstance().getMode() == iProject::iMode::Runtime;
    _viewportScene->getView().setSkyBoxVisible(_showSkyBox || runtime);
}

void Viewport::onChangeCamera(iWidgetPtr source)
{
    iWidgetButtonPtr button = static_cast<iWidgetButtonPtr>(source);
    const iEntityActionContext *actionContext = static_cast<const iEntityActionContext *>(&*button->getActionContext());
    if (actionContext->getEntities().empty())
    {
        return;
    }

    auto viewportScene = iEntitySystemModule::getInstance().getScene(_viewportScene->getView().getSceneID());
    if (viewportScene == nullptr)
    {
        return;
    }

    _viewportScene->getView().setOverrideCamera(nullptr);
    if (auto terrainSystem = viewportScene->getSystem<iVoxelTerrainSystem>())
    {
        terrainSystem->clearOverrideObserver();
    }

    auto viewportCameras = viewportScene->getCameras();
    for (const auto &camera : viewportCameras)
    {
        if (camera->getID() == actionContext->getEntities()[0])
        {
            camera->setActive(true);
        }
        else
        {
            camera->setActive(false);
        }
    }

    auto overlayScene = iEntitySystemModule::getInstance().getScene(_viewportOverlay->getView().getSceneID());
    if (overlayScene == nullptr)
    {
        return;
    }

    auto overlayCameras = overlayScene->getCameras();
    for (const auto &camera : overlayCameras)
    {
        if (camera->getID() == actionContext->getEntities()[0])
        {
            camera->setActive(true);
            _viewportScene->getView().setOverrideCamera(camera);
            if (auto terrainSystem = viewportScene->getSystem<iVoxelTerrainSystem>())
            {
                terrainSystem->setOverrideObserver(overlayScene->getID(), camera->getID());
            }
        }
        else
        {
            camera->setActive(false);
        }
    }
}

void Viewport::onContextMenu(iWidgetPtr source)
{
    _contextMenu.clear();
    _contextMenu.setPos(iMouse::getInstance().getPosition());

    const auto &entitySceneID = _viewportScene->getView().getSceneID();
    auto entityScene = iEntitySystemModule::getInstance().getScene(entitySceneID);
    if (entityScene == nullptr)
    {
        return;
    }

    auto cameras = entityScene->getCameras();

    auto overlayScene = iEntitySystemModule::getInstance().getScene(_cameraArc->getEntitySceneID());
    auto arcCamera = overlayScene->getEntity(_cameraArc->getCameraID());
    cameras.push_back(arcCamera);

    if (cameras.size() > 1)
    {
        iWidgetMenuPtr camMenu = new iWidgetMenu("Camera");
        _contextMenu.addMenu(camMenu);

        for (const auto &camera : cameras)
        {
            std::vector<iEntityID> cameraID = {camera->getID()};
            const auto &cameraSceneID = camera->getScene()->getID();
            iActionContextPtr actionContext = std::make_shared<iEntityActionContext>(cameraSceneID, cameraID);
            iaString description = iaString("Switch to ") + camera->getName() + " camera";
            camMenu->addCallback(iClickDelegate(this, &Viewport::onChangeCamera), camera->getName(), description, "", true, actionContext);
        }
    }

    if (_contextMenu.hasEntries())
    {
        _contextMenu.open();
    }
}

void Viewport::onSelectionChanged(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities)
{
    for (auto overlay : _entityOverlays)
    {
        if (entities.size() != 1)
        {
            overlay->resetEntity();
        }
        else
        {
            overlay->setEntity(sceneID, entities[0]);
        }
    }
}

void Viewport::onProjectLoaded(const iaString &projectfile)
{
    auto projectScene = iProject::getInstance().getRootScene();
    projectScene->getEntitySelectionChangeEvent().add(iEntitySelectionChangeDelegate(this, &Viewport::onSelectionChanged));

    _viewportScene->getView().setScene(projectScene->getID());

    _cameraArc = std::make_unique<CameraArc>(_viewportOverlay->getView().getSceneID());
    _viewportScene->getView().setOverrideCamera(_cameraArc->getEntitySceneID(), _cameraArc->getCameraID());
    if (auto terrainSystem = projectScene->getSystem<iVoxelTerrainSystem>())
    {
        terrainSystem->setOverrideObserver(_cameraArc->getEntitySceneID(), _cameraArc->getCameraID());
    }

    setOverlayMode(OverlayMode::None);
}

void Viewport::onProjectUnloaded()
{
    _viewportScene->getView().setScene(iEntitySceneID::getInvalid());
    _cameraArc = nullptr;

    setOverlayMode(OverlayMode::None);
}

void Viewport::onProjectReloaded()
{
    auto projectScene = iProject::getInstance().getRootScene();
    _viewportScene->getView().setScene(projectScene->getID());

    if (iProject::getInstance().getMode() == iProject::iMode::Runtime)
    {
        _viewportScene->getView().setOverrideCamera(nullptr);
        if (auto terrainSystem = projectScene->getSystem<iVoxelTerrainSystem>())
        {
            terrainSystem->clearOverrideObserver();
        }
    }
    else
    {
        projectScene->getEntitySelectionChangeEvent().add(iEntitySelectionChangeDelegate(this, &Viewport::onSelectionChanged));

        _cameraArc = std::make_unique<CameraArc>(_viewportOverlay->getView().getSceneID());
        _viewportScene->getView().setOverrideCamera(_cameraArc->getEntitySceneID(), _cameraArc->getCameraID());
        if (auto terrainSystem = projectScene->getSystem<iVoxelTerrainSystem>())
        {
            terrainSystem->setOverrideObserver(_cameraArc->getEntitySceneID(), _cameraArc->getCameraID());
        }
    }

    setOverlayMode(OverlayMode::None);
}

void Viewport::onResourceLoaded(const iResourceID resourceID)
{
    // TODO remove?
}

void Viewport::setOverlayMode(OverlayMode overlayMode)
{
    _overlayMode = overlayMode;

    for (auto overlay : _entityOverlays)
    {
        overlay->setOverlayMode(_overlayMode);
    }
}

OverlayMode Viewport::getOverlayMode() const
{
    return _overlayMode;
}

void Viewport::frameOnSelection()
{
    if (_cameraArc == nullptr)
    {
        return;
    }

    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        return;
    }

    const auto &selection = projectScene->getSelection();

    iEntityBoundsTraverser traverser;
    iaSphered selectionSphere;
    bool firstSphere = true;

    for (auto entityID : selection)
    {
        auto entity = projectScene->getEntity(entityID);

        traverser.traverse(entity);
        if (firstSphere)
        {
            selectionSphere = traverser.getSphere();
            firstSphere = false;
        }
        else
        {
            selectionSphere.merge(traverser.getSphere());
        }
    }

    _cameraArc->setCenterOfInterest(selectionSphere._center);

    if (selectionSphere._radius > 0.0f)
    {
        _cameraArc->setDistance(selectionSphere._radius * 3.0f);
    }
    else
    {
        _cameraArc->setDistance(10.0);
    }
}

void Viewport::renderScene()
{
    renderSelection();

    if (iProject::getInstance().isLoaded())
    {
        auto cam = iProject::getInstance().getRootScene()->getActiveCamera();
    }
}

void Viewport::renderSelection()
{
    auto projectScene = iProject::getInstance().getRootScene();
    if (projectScene == nullptr)
    {
        return;
    }

    for (const auto &entityID : projectScene->getSelection())
    {
        const auto entity = projectScene->getEntity(entityID);
        if (entity == nullptr)
        {
            continue;
        }

        const auto transformComponent = entity->getComponent<iTransformComponent>();
        if (transformComponent == nullptr)
        {
            continue;
        }
        const auto meshRenderComponent = entity->getComponent<iMeshRenderComponent>();
        if (meshRenderComponent == nullptr)
        {
            continue;
        }

        iRenderer::getInstance().setShader(_materialCelShading);
        iRenderer::getInstance().setLineWidth(4);

        for (const auto &meshRef : meshRenderComponent->getMeshReferences())
        {
            auto matrix = transformComponent->getWorldMatrix();
            matrix *= meshRef._offset;

            iRenderer::getInstance().setModelMatrix(matrix);
            iRenderer::getInstance().drawMesh(meshRef._mesh, nullptr);
        }
    }
}

void Viewport::renderOverlay()
{
    if (iProject::getInstance().getMode() == iProject::iMode::Runtime)
    {
        return;
    }

    if (_renderOverlayGrid)
    {
        renderOverlayGrid();
    }

    if (_renderOverlayXYZ)
    {
        renderOverlayXYZ();
    }
}

void Viewport::renderOverlayXYZ()
{
    const auto camera = _viewportScene->getView().getCamera();
    if (camera == nullptr)
    {
        return;
    }
    const auto transformComp = camera->getComponent<iTransformComponent>();

    const auto &rect = _viewportScene->getView().getViewport();
    const auto screenPos = iaVector2f(rect._x + rect._width - 100, rect._y);

    iRenderer::getInstance().setViewport(iaRectanglei(screenPos._x, screenPos._y, 100, 100));
    iRenderer::getInstance().setViewMatrixFromCam(iaMatrixd());
    iRenderer::getInstance().setLineWidth(2);

    float32 lineLength = 1;
    iRenderer::getInstance().setOrtho(-lineLength * 2, lineLength * 2, -lineLength * 2, lineLength * 2, 0.0, 100.0);

    iaMatrixd modelMatrix;
    modelMatrix.translate(0, 0, -lineLength);
    modelMatrix *= transformComp->getWorldOrientation().inverse().toMatrix();
    iRenderer::getInstance().setModelMatrix(modelMatrix);

    iRenderer::getInstance().drawLine(iaVector3f(0.0f, 0.0f, 0.0f), iaVector3f(lineLength, 0.0f, 0.0f), iaColor4f::red);
    iRenderer::getInstance().drawLine(iaVector3f(0.0f, 0.0f, 0.0f), iaVector3f(0.0f, lineLength, 0.0f), iaColor4f::green);
    iRenderer::getInstance().drawLine(iaVector3f(0.0f, 0.0f, 0.0f), iaVector3f(0.0f, 0.0f, lineLength), iaColor4f::blue);
}

void Viewport::renderOverlayGrid()
{
    iaMatrixd modelMatrix;
    iRenderer::getInstance().setModelMatrix(modelMatrix);

    iRenderer::getInstance().setShader(_materialOrientationOverlay);
    iRenderer::getInstance().setLineWidth(1);

    const iaColor4f color1(1.0f, 1.0f, 1.0f, 0.08f);
    const iaColor4f color2(1.0f, 1.0f, 1.0f, 0.04f);

    for (int i = -20; i < 21; ++i)
    {
        iRenderer::getInstance().drawLine(iaVector3f(-20.0f, 0.0f, i), iaVector3f(20.0f, 0.0f, i), i % 2 == 0 ? color1 : color2);
        iRenderer::getInstance().drawLine(iaVector3f(i, 0.0f, 20.0f), iaVector3f(i, 0.0f, -20.0f), i % 2 == 0 ? color1 : color2);
    }
}

bool Viewport::onKeyDown(const iEventKeyDown &event)
{
    if (iWidget::onKeyDown(event))
    {
        return true;
    }

    for (auto &overlay : _entityOverlays)
    {
        if (!overlay->isActive())
        {
            continue;
        }

        if (overlay->onKeyDown(event))
        {
            return true;
        }
    }

    switch (event.getKey())
    {
    case iKeyCode::Q:
        setOverlayMode(OverlayMode::None);
        return true;

    case iKeyCode::W:
        setOverlayMode(OverlayMode::Translate);
        return true;

    case iKeyCode::E:
        setOverlayMode(OverlayMode::Rotate);
        return true;

    case iKeyCode::R:
        setOverlayMode(OverlayMode::Scale);
        return true;

    case iKeyCode::F:
        frameOnSelection();
        return true;

    case iKeyCode::F9:
        _viewportScene->getView().setPhysicsCollidersVisible(!_viewportScene->getView().isPhysicsCollidersVisible());
        return true;

    case iKeyCode::F10:
        _viewportScene->getView().setWireframeVisible(!_viewportScene->getView().isWireframeVisible());
        return true;

    case iKeyCode::F11:
        _viewportScene->getView().setOctreeVisible(!_viewportScene->getView().isOctreeVisible());
        return true;

    case iKeyCode::F12:
        _viewportScene->getView().setBoundingBoxVisible(!_viewportScene->getView().isBoundingBoxVisible());
        _buttonBounds->setChecked(_viewportScene->getView().isBoundingBoxVisible());
        return true;
    }

    return false;
}

bool Viewport::onMouseKeyDown(const iEventMouseKeyDown &event)
{
    iDialog::onMouseKeyDown(event);

    bool result = false;
    for (auto &overlay : _entityOverlays)
    {
        if (!overlay->isActive())
        {
            continue;
        }

        if (overlay->onMouseKeyDownEvent(event))
        {
            result = true;
            break;
        }
    }

    return result;
}

bool Viewport::onMouseKeyUp(const iEventMouseKeyUp &event)
{
    iDialog::onMouseKeyUp(event);

    if (!isMouseOver())
    {
        return false;
    }

    bool result = false;
    for (auto &overlay : _entityOverlays)
    {
        if (!overlay->isActive())
        {
            continue;
        }

        if (overlay->onMouseKeyUpEvent(event))
        {
            result = true;
            break;
        }
    }

    if (result)
    {
        return true;
    }

    switch (event.getKey())
    {
    case iKeyCode::MouseLeft:
        if (!iKeyboard::getInstance().keyPressed(iKeyCode::Alt))
        {
            const auto &entitySceneID = _viewportScene->getView().getSceneID();
            auto entityScene = iEntitySystemModule::getInstance().getScene(entitySceneID);
            if (entityScene != nullptr)
            {
                auto entityID = getEntityIDAt(iMouse::getInstance().getPosition()._x, iMouse::getInstance().getPosition()._y);
                auto entity = entityScene->getEntity(entityID);
                if (entity == nullptr)
                {
                    entityScene->clearSelection();
                }

                if (!iKeyboard::getInstance().keyPressed(iKeyCode::LControl))
                {
                    entityScene->setSelection({entityID});
                }
                else
                {
                    auto selection = entityScene->getSelection();
                    auto iter = std::find(selection.begin(), selection.end(), entityID);
                    if (iter != selection.end())
                    {
                        selection.erase(iter);
                    }
                    else
                    {
                        selection.push_back(entityID);
                    }
                    entityScene->setSelection(selection);
                }
            }
        }
        return true;
    }

    return false;
}

iEntityID Viewport::getEntityIDAt(int32 x, int32 y)
{
    iView &view = _viewportScene->getView();
    const auto &rect = _viewportScene->getActualRect();
    return iEntityID(view.pickEntityID(x - rect._x, y - rect._y));
}

void Viewport::onMouseMove(const iEventMouseMove &event)
{
    iWidget::onMouseMove(event);

    bool result = false;
    for (auto &overlay : _entityOverlays)
    {
        if (!overlay->isActive())
        {
            continue;
        }

        if (overlay->onMouseMoveEvent(event))
        {
            result = true;
            break;
        }
    }

    if (result)
    {
        return;
    }

    const float64 rotateSensitivity = 0.0075;
    const auto from = event.getLastPosition();
    const auto to = event.getPosition();

    // TODO this needs to move in to camera arc
    if (_cameraArc != nullptr)
    {
        if (iMouse::getInstance().getLeftButton())
        {
            if (iKeyboard::getInstance().keyPressed(iKeyCode::Alt))
            {
                _cameraArc->setPitch(_cameraArc->getPitch() + (from._y - to._y) * rotateSensitivity);
                _cameraArc->setHeading(_cameraArc->getHeading() + (from._x - to._x) * rotateSensitivity);
            }
        }

        if (iMouse::getInstance().getMiddleButton())
        {
            if (iKeyboard::getInstance().keyPressed(iKeyCode::Alt))
            {
                iView &view = _viewportScene->getView();
                const iEntityPtr camera = view.getCamera();
                const float64 viewportHeight = view.getViewport().getHeight();
                const float64 worldUnitsPerPixel = CameraArc::calcWorldUnitsPerPixel(camera, _cameraArc->getDistance(), viewportHeight);

                if (camera != nullptr && worldUnitsPerPixel > 0.0)
                {
                    iaMatrixd cameraMatrix;
                    _cameraArc->getWorldTransformation(cameraMatrix);

                    // move the center of interest opposite to the drag so the point under the cursor stays under the cursor
                    iaVector3d right(cameraMatrix._right._x, cameraMatrix._right._y, cameraMatrix._right._z);
                    iaVector3d top(cameraMatrix._top._x, cameraMatrix._top._y, cameraMatrix._top._z);
                    right.normalize();
                    top.normalize();
                    const float64 deltaX = static_cast<float64>(from._x - to._x) * worldUnitsPerPixel;
                    const float64 deltaY = static_cast<float64>(to._y - from._y) * worldUnitsPerPixel;

                    auto coi = _cameraArc->getCenterOfInterest();
                    coi += right * deltaX + top * deltaY;
                    _cameraArc->setCenterOfInterest(coi);
                }
            }
        }
    }
}

bool Viewport::onMouseWheel(const iEventMouseWheel &event)
{
    if (!isEnabled() ||
        !isMouseOver())
    {
        return false;
    }

    if (iWidget::onMouseWheel(event) &&
        !_ignoreChildEventConsumption)
    {
        return true;
    }

    if (_cameraArc != nullptr)
    {
        if (event.getWheelDelta() < 0)
        {
            _cameraArc->setDistance(_cameraArc->getDistance() * s_wheelSensitivity);
        }
        else
        {
            _cameraArc->setDistance(_cameraArc->getDistance() * (1.0 / s_wheelSensitivity));
        }
    }

    return true;
}

void Viewport::draw()
{
    if (!isVisible())
    {
        return;
    }

    updateSkyBox();

    iRenderer::getInstance().drawFilledRectangleColored(getActualRect(), iaColor4f::black, iaColor4f::gray, iaColor4f::gray, iaColor4f::black);

    for (const auto child : _children)
    {
        child->draw();
    }
}

iEntityPtr Viewport::getEntityAt(const iaVector2f &mousePos)
{
    const iaRectanglef rect = _viewportScene->getActualRect();
    if (mousePos._x < rect._x || mousePos._x >= rect._x + rect._width ||
        mousePos._y < rect._y || mousePos._y >= rect._y + rect._height)
    {
        return nullptr;
    }

    iEntityID entityID = getEntityIDAt(static_cast<int32>(mousePos._x), static_cast<int32>(mousePos._y));
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_viewportScene->getView().getSceneID());
    if (entityID.isValid() && scene != nullptr)
    {
        return scene->getEntity(entityID);
    }
    return nullptr;
}

void Viewport::onDragMove(iDrag &drag, const iaVector2f &mousePos)
{
    const iMimeData &mimeData = drag.getMimeData();
    if (!mimeData.hasResourceID())
    {
        drag.reject();
        return;
    }

    iResourceID id = mimeData.getResourceID();

    const iaString resourceType = iResourceManager::getInstance().getType(id);
    if (resourceType == IGOR_RESOURCE_MODEL)
    {
        drag.accept();
        return;
    }

    if (resourceType == IGOR_RESOURCE_MATERIAL)
    {
        if (MaterialDrop::canDrop(getEntityAt(mousePos), id))
        {
            drag.accept();
        }
        else
        {
            drag.reject();
        }
        return;
    }

    if (resourceType == IGOR_RESOURCE_TEXTURE)
    {
        iEntityID entityID = _viewportScene->getView().pickEntityID(iaVector2i(mousePos._x - getActualPosX(),
                                                                               mousePos._y - getActualPosY()));
        iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_viewportScene->getView().getSceneID());
        if (entityID.isValid() && scene != nullptr)
        {
            iEntityPtr entity = scene->getEntity(entityID);
            if (entity != nullptr && entity->getComponent<iMeshRenderComponent>() != nullptr)
            {
                drag.accept();
                return;
            }
        }
    }

    drag.reject();
}

void Viewport::onDrop(const iDrag &drag, const iaVector2f &mousePos)
{
    const iMimeData &mimeData = drag.getMimeData();
    if (!mimeData.hasResourceID())
    {
        return;
    }

    const iResourceID id = mimeData.getResourceID();
    if (iResourceManager::getInstance().getType(id) == IGOR_RESOURCE_MATERIAL)
    {
        MaterialDrop::drop(getEntityAt(mousePos), id);
    }
}
