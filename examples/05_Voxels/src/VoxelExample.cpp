// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "VoxelExample.h"

#include <igor/resources/mesh/iMeshBuilderUtils.h>

VoxelExample::VoxelExample(iWindowPtr window)
    : ExampleBase(window, "Voxel", true, "example_texture_skybox_stars")
{
}

void VoxelExample::onInit()
{
    _rand.setSeed(static_cast<uint32>(iaTime::getNow().getMicroseconds()));
    _perlinNoise.generateBase(_rand.getNext());

    initScene();
    _lastUpdateTime = iaTime::getNow();
}

void VoxelExample::onDeinit()
{
    iEntitySystemModule::getInstance().destroyScene(_entityScene);
    _entityScene = nullptr;

    _voxelMaterial = nullptr;
    _propMesh = nullptr;
    _propMaterial = nullptr;
}

void VoxelExample::initScene()
{
    // create and activate entity scene with default Igor systems (including iVoxelTerrainSystem)
    _entityScene = iEntitySystemModule::getInstance().createScene("voxel_example", iEntitySceneID::getInvalid(), true);
    iEntitySystemModule::getInstance().activateScene(_entityScene);
    _entityScene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), iEntityScene::DEFAULT_OCTREE_HALF_EDGE),
                                    8, iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
    getView().setScene(_entityScene);

    // setup free-fly camera hierarchy (heading -> pitch -> camera), starting above the terrain
    const iaQuaterniond initialPitch = iaQuaterniond::fromEuler(iaVector3d(_cameraPitchAngle, 0.0, 0.0));
    const iaVector3d startPosition = iaVector3d(128.0, 56.0, 128.0) + initialPitch.rotate(iaVector3d(0.0, 0.0, 96.0));

    iEntityPtr cameraHeading = _entityScene->createEntity("camera_heading");
    _cameraHeading = cameraHeading->getID();
    cameraHeading->addComponent(new iTransformComponent(startPosition));

    iEntityPtr cameraPitch = _entityScene->createEntity("camera_pitch");
    _cameraPitch = cameraPitch->getID();
    cameraPitch->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0), initialPitch));

    iEntityPtr camera = _entityScene->createEntity("camera");
    _camera = camera->getID();
    camera->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));
    auto cameraComponent = camera->addComponent(new iCameraComponent());
    cameraComponent->setPerspective(45.0);
    cameraComponent->setClipPlanes(0.1, 10000.0);
    cameraComponent->setClearColorActive(true);
    cameraComponent->setClearDepthActive(true);

    cameraPitch->setParent(cameraHeading);
    camera->setParent(cameraPitch);

    // create directional light
    iEntityPtr light = _entityScene->createEntity("sun_light");
    light->addComponent(new iTransformComponent(iaVector3d(100.0, 100.0, 100.0)));
    auto lightComponent = light->addComponent(new iLightComponent());
    lightComponent->setAmbient(0.6f, 0.6f, 0.6f);
    lightComponent->setDiffuse(0.9f, 0.7f, 0.6f);
    lightComponent->setSpecular(1.0f, 0.9f, 0.87f);

    // create tri-planar voxel terrain material
    iShaderPtr terrainShader = iResourceManager::getInstance().loadResource<iShader>("example_material_voxel_terrain_directional_light");
    iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                       {IGOR_RESOURCE_PARAM_GENERATE, true},
                       {IGOR_RESOURCE_PARAM_SHADER, terrainShader},
                       {IGOR_RESOURCE_PARAM_TEXTURE0, iResourceManager::getInstance().requestResource<iTexture>("example_texture_grass")},
                       {IGOR_RESOURCE_PARAM_TEXTURE1, iResourceManager::getInstance().requestResource<iTexture>("example_texture_dirt")},
                       {IGOR_RESOURCE_PARAM_TEXTURE2, iResourceManager::getInstance().requestResource<iTexture>("example_texture_rock")},
                       {IGOR_RESOURCE_PARAM_AMBIENT, iaColor3f(0.7f, 0.7f, 0.7f)},
                       {IGOR_RESOURCE_PARAM_DIFFUSE, iaColor3f(0.9f, 0.9f, 0.9f)},
                       {IGOR_RESOURCE_PARAM_SPECULAR, iaColor3f(0.1f, 0.1f, 0.1f)},
                       {IGOR_RESOURCE_PARAM_EMISSIVE, iaColor3f(0.01f, 0.01f, 0.01f)},
                       {IGOR_RESOURCE_PARAM_SHININESS, 100.0f}});
    _voxelMaterial = iResourceManager::getInstance().loadResource<iMaterial>(param);

    // create a simple prop mesh + material for LOD 0 surface props
    iMeshBuilder meshBuilder;
    iMeshBuilderUtils::addCone(meshBuilder, 0.7f, 3.0f, 8);
    meshBuilder.calcNormals(true);
    _propMesh = meshBuilder.createMesh();
    _propMaterial = _voxelMaterial;

    // create voxel terrain entity
    iEntityPtr terrain = _entityScene->createEntity("voxel_terrain");
    _terrain = terrain->getID();
    terrain->addComponent(new iTransformComponent(iaVector3d(0.0, 0.0, 0.0)));

    auto terrainComp = terrain->addComponent(new iVoxelTerrainComponent(
        iVoxelTerrainGenerateDelegate(this, &VoxelExample::onGenerateVoxelData),
        iVoxelTerrainPlacePropsDelegate(this, &VoxelExample::onPlaceProps),
        6,
        1,
        iaVector3I(4, 2, 4)));
    terrainComp->setMaterial(_voxelMaterial);
    terrainComp->setObserver(_camera);
    terrainComp->setVoxelSizeExponent(0);
    _voxelSize = terrainComp->getVoxelSize();
}

void VoxelExample::onGenerateVoxelData(iVoxelBlockInfo *voxelBlockInfo)
{
    const uint32 lodFactor = 1u << voxelBlockInfo->_lod;

    iVoxelData *voxelData = voxelBlockInfo->_voxelData;
    const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * static_cast<int64>(lodFactor));
    const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;
    const uint64 size = voxelBlockInfo->_size;

    voxelData->setClearValue(0);
    voxelData->initData(size, size, size);

    bool hasSolid = false;
    bool hasAir = false;

    for (int64 x = 0; x < voxelData->getWidth(); ++x)
    {
        for (int64 z = 0; z < voxelData->getDepth(); ++z)
        {
            const float64 worldX = _voxelSize * (x * static_cast<float64>(lodFactor) + offset._x + lodOffset._x);
            const float64 worldZ = _voxelSize * (z * static_cast<float64>(lodFactor) + offset._z + lodOffset._z);

            // rolling terrain height from 2D Perlin noise
            const float64 hills = _perlinNoise.getValue(iaVector3d(worldX * 0.008, 0.0, worldZ * 0.008), 4, 0.5);
            const float64 terrainHeight = 16.0 + hills * 70.0;

            for (int64 y = 0; y < voxelData->getHeight(); ++y)
            {
                const float64 worldY = _voxelSize * (y * static_cast<float64>(lodFactor) + offset._y + lodOffset._y);

                float64 density = 0.0;
                const float64 diff = terrainHeight - worldY;
                if (diff > 2.0 * _voxelSize)
                {
                    density = 1.0;
                }
                else if (diff > -2.0 * _voxelSize)
                {
                    density = (diff + 2.0 * _voxelSize) / (4.0 * _voxelSize);
                }

                // carve caves with 3D Perlin noise
                if (density > 0.0)
                {
                    const float64 cave = _perlinNoise.getValue(iaVector3d(worldX * 0.03, worldY * 0.03, worldZ * 0.03), 3, 0.5);
                    if (cave < 0.32)
                    {
                        density = 0.0;
                    }
                }

                if (density > 0.0)
                {
                    if (density > 1.0)
                    {
                        density = 1.0;
                    }
                    voxelData->setVoxelDensity(iaVector3I(x, y, z), static_cast<uint8>(density * 254.0) + 1);
                    hasSolid = true;
                }
                else
                {
                    hasAir = true;
                }
            }
        }
    }

    voxelBlockInfo->_transition = hasSolid && hasAir;
}

void VoxelExample::onPlaceProps(iVoxelBlockPropsInfo propsInfo)
{
    if (_entityScene == nullptr || _propMesh == nullptr || !propsInfo._blockEntityID.isValid())
    {
        return;
    }

    iEntityPtr blockEntity = _entityScene->getEntity(propsInfo._blockEntityID);
    iEntityPtr terrainEntity = _entityScene->getEntity(propsInfo._terrainEntityID);
    if (blockEntity == nullptr || terrainEntity == nullptr)
    {
        return;
    }

    auto terrainComp = terrainEntity->getComponent<iVoxelTerrainComponent>();
    if (terrainComp == nullptr)
    {
        return;
    }

    iaRandomNumberGenerator localRand;
    localRand.setSeed(static_cast<uint32>(propsInfo._min._x * 73856093 ^ propsInfo._min._y * 19349663 ^ propsInfo._min._z * 83492791));

    const int64 spanX = propsInfo._max._x - propsInfo._min._x;
    const int64 spanZ = propsInfo._max._z - propsInfo._min._z;
    if (spanX <= 0 || spanZ <= 0)
    {
        return;
    }

    // place up to 2 props per LOD 0 block on solid surface voxels
    for (int i = 0; i < 2; ++i)
    {
        const int64 lx = static_cast<int64>(localRand.getNext() % static_cast<uint64>(spanX));
        const int64 lz = static_cast<int64>(localRand.getNext() % static_cast<uint64>(spanZ));

        iaVector3I outside;
        iaVector3I inside;
        const iaVector3I from(propsInfo._min._x + lx, propsInfo._max._y - 1, propsInfo._min._z + lz);
        const iaVector3I to(propsInfo._min._x + lx, propsInfo._min._y, propsInfo._min._z + lz);

        if (terrainComp->castRay(from, to, outside, inside))
        {
            const iaVector3d localPos(static_cast<float64>(outside._x - propsInfo._min._x),
                                      static_cast<float64>(outside._y - propsInfo._min._y),
                                      static_cast<float64>(outside._z - propsInfo._min._z));

            iEntityPtr prop = _entityScene->createEntity("voxel_prop");
            prop->setParent(blockEntity);
            prop->addComponent(new iTransformComponent(localPos));
            prop->addComponent(new iSphereComponent(2.0));
            prop->addComponent(new iOctreeComponent());
            auto meshRender = prop->addComponent(new iMeshRenderComponent());
            meshRender->addMesh(_propMesh, _propMaterial);
            prop->setActive(blockEntity->isLocallyActive());
        }
    }
}

void VoxelExample::regenerateTerrain()
{
    if (_entityScene == nullptr)
    {
        return;
    }

    iEntityPtr terrain = _entityScene->getEntity(_terrain);
    if (terrain == nullptr)
    {
        return;
    }

    auto terrainComp = terrain->getComponent<iVoxelTerrainComponent>();
    if (terrainComp == nullptr)
    {
        return;
    }

    _perlinNoise.generateBase(_rand.getNext());
    terrainComp->reset();
}

void VoxelExample::modifyTerrainInFrontOfCamera(bool sphere)
{
    if (_entityScene == nullptr)
    {
        return;
    }

    iEntityPtr terrain = _entityScene->getEntity(_terrain);
    iEntityPtr camera = _entityScene->getEntity(_camera);
    if (terrain == nullptr || camera == nullptr)
    {
        return;
    }

    auto terrainComp = terrain->getComponent<iVoxelTerrainComponent>();
    auto cameraTransform = camera->getComponent<iTransformComponent>();
    if (terrainComp == nullptr || cameraTransform == nullptr)
    {
        return;
    }

    const iaVector3d position = cameraTransform->getWorldPosition();
    const iaVector3d direction = cameraTransform->getWorldOrientation().rotate(iaVector3d(0.0, 0.0, -1.0));
    const float64 maxDistance = 256.0;
    const float64 fallbackDistance = 32.0;

    // castRay and modify work in terrain-local voxel coordinates: transform the camera ray into
    // terrain-local space and divide by the voxel size
    iaMatrixd worldToTerrain;
    auto terrainTransform = terrain->getComponent<iTransformComponent>();
    if (terrainTransform != nullptr)
    {
        worldToTerrain = terrainTransform->getWorldMatrix();
        if (!worldToTerrain.invert())
        {
            worldToTerrain.identity();
        }
    }
    const float64 voxelSize = terrainComp->getVoxelSize();
    const iaVector3d from = (worldToTerrain * position) / voxelSize;
    const iaVector3d to = (worldToTerrain * (position + direction * maxDistance)) / voxelSize;

    iaVector3I outside;
    iaVector3I inside;
    iaVector3I center;
    if (terrainComp->castRay(from.convert<int64>(), to.convert<int64>(), outside, inside))
    {
        center = sphere ? inside : outside;
    }
    else
    {
        center = ((worldToTerrain * (position + direction * fallbackDistance)) / voxelSize).convert<int64>();
    }

    // edit sizes are in voxels, so they scale with the voxel size in the world
    if (sphere)
    {
        terrainComp->modify(iaSphereI(center, 12), 0);
    }
    else
    {
        terrainComp->modify(iAABoxI(center, iaVector3I(8, 8, 8)), 255);
    }
}

void VoxelExample::onUpdate()
{
    ExampleBase::onUpdate();

    const iaTime now = iaTime::getNow();
    const float64 elapsed = (now - _lastUpdateTime).getSeconds();
    _lastUpdateTime = now;

    if (_entityScene == nullptr || elapsed <= 0.0)
    {
        return;
    }

    iEntityPtr heading = _entityScene->getEntity(_cameraHeading);
    iEntityPtr pitch = _entityScene->getEntity(_cameraPitch);
    if (heading == nullptr || pitch == nullptr)
    {
        return;
    }

    auto headingTransform = heading->getComponent<iTransformComponent>();
    auto pitchTransform = pitch->getComponent<iTransformComponent>();
    if (headingTransform == nullptr || pitchTransform == nullptr)
    {
        return;
    }

    iaVector3d localMove;
    if (_moveForward)
    {
        localMove._z -= 1.0;
    }
    if (_moveBackward)
    {
        localMove._z += 1.0;
    }
    if (_moveLeft)
    {
        localMove._x -= 1.0;
    }
    if (_moveRight)
    {
        localMove._x += 1.0;
    }

    // forward and strafe follow the current view direction, ascent and descent follow world up
    const iaQuaterniond orientation = headingTransform->getOrientation() * pitchTransform->getOrientation();
    iaVector3d move = orientation.rotate(localMove);
    if (_moveDown)
    {
        move._y -= 1.0;
    }
    if (_moveUp)
    {
        move._y += 1.0;
    }

    if (move.zero())
    {
        return;
    }

    move.normalize();

    float64 speed = 30.0; // units per second
    if (_leftShift || _rightShift)
    {
        speed *= 4.0;
    }

    headingTransform->translate(move * (speed * elapsed));
}

void VoxelExample::onEvent(iEvent &event)
{
    // first call example base
    ExampleBase::onEvent(event);

    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(VoxelExample::onKeyDown));
    event.dispatch<iEventKeyUp>(IGOR_BIND_EVENT_FUNCTION(VoxelExample::onKeyUp));
    event.dispatch<iEventMouseKeyDown>(IGOR_BIND_EVENT_FUNCTION(VoxelExample::onMouseKeyDownEvent));
    event.dispatch<iEventMouseKeyUp>(IGOR_BIND_EVENT_FUNCTION(VoxelExample::onMouseKeyUpEvent));
    event.dispatch<iEventMouseMove>(IGOR_BIND_EVENT_FUNCTION(VoxelExample::onMouseMoveEvent));
}

bool VoxelExample::setCameraKey(iKeyCode key, bool pressed)
{
    switch (key)
    {
    case iKeyCode::W:
        _moveForward = pressed;
        return true;
    case iKeyCode::S:
        _moveBackward = pressed;
        return true;
    case iKeyCode::A:
        _moveLeft = pressed;
        return true;
    case iKeyCode::D:
        _moveRight = pressed;
        return true;
    case iKeyCode::E:
        _moveDown = pressed;
        return true;
    case iKeyCode::Q:
        _moveUp = pressed;
        return true;
    case iKeyCode::LShift:
        _leftShift = pressed;
        return true;
    case iKeyCode::RShift:
        _rightShift = pressed;
        return true;
    default:
        return false;
    }
}

bool VoxelExample::onKeyDown(iEventKeyDown &event)
{
    if (setCameraKey(event.getKey(), true))
    {
        return true;
    }

    switch (event.getKey())
    {
    case iKeyCode::Space:
        regenerateTerrain();
        return true;

    case iKeyCode::C:
        modifyTerrainInFrontOfCamera(true);
        return true;

    case iKeyCode::B:
        modifyTerrainInFrontOfCamera(false);
        return true;

    default:
        break;
    }

    return false;
}

bool VoxelExample::onKeyUp(iEventKeyUp &event)
{
    return setCameraKey(event.getKey(), false);
}

bool VoxelExample::onMouseKeyDownEvent(iEventMouseKeyDown &event)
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

bool VoxelExample::onMouseKeyUpEvent(iEventMouseKeyUp &event)
{
    if (event.getKey() == iKeyCode::MouseLeft)
    {
        iMouse::getInstance().hideCursor(false);
        return true;
    }

    return false;
}

bool VoxelExample::onMouseMoveEvent(iEventMouseMove &event)
{
    if (_entityScene == nullptr)
    {
        return false;
    }

    const auto from = event.getLastPosition();
    const auto to = event.getPosition();

    if (iMouse::getInstance().getLeftButton())
    {
        auto pitch = _entityScene->getEntity(_cameraPitch)->getComponent<iTransformComponent>();
        auto heading = _entityScene->getEntity(_cameraHeading)->getComponent<iTransformComponent>();

        const float64 sensitivity = 0.001; // radians per pixel
        const float64 maxPitch = 89.0 * M_PI / 180.0;

        // screen origin is top left: moving the mouse right looks right, moving it up looks up
        _cameraYaw += static_cast<float64>(from._x - to._x) * sensitivity;
        _cameraPitchAngle += static_cast<float64>(from._y - to._y) * sensitivity;

        if (_cameraPitchAngle < -maxPitch)
        {
            _cameraPitchAngle = -maxPitch;
        }
        else if (_cameraPitchAngle > maxPitch)
        {
            _cameraPitchAngle = maxPitch;
        }

        pitch->setOrientation(iaVector3d(_cameraPitchAngle, 0.0, 0.0));
        heading->setOrientation(iaVector3d(0.0, _cameraYaw, 0.0));

        iMouse::getInstance().setCenter();
        return true;
    }

    return false;
}

iaString VoxelExample::getHelpString()
{
    iaString help = "\n"
                    "[LeftMouseDrag] Look around\n"
                    "[W/S] Fly forward/backward\n"
                    "[A/D] Strafe left/right\n"
                    "[Q/E] Fly down/up\n"
                    "[Shift] Fly faster\n"
                    "[Space] Regenerate terrain\n"
                    "[C] Carve sphere at camera target\n"
                    "[B] Add box at camera target\n";

    iaString result = ExampleBase::getHelpString();
    result += help;

    return result;
}
