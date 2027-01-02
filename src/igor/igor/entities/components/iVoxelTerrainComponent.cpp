// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/texture/iTexture.h>
#include <igor/terrain/operations/iVoxelOperationBox.h>
#include <igor/terrain/operations/iVoxelOperationSphere.h>
#include <igor/threading/iTaskManager.h>

#include <iaux/system/iaConsole.h>

#include <algorithm>
#include <cmath>
using namespace iaux;

namespace igor
{

    iVoxelTerrainComponent::iVoxelTerrainComponent()
    {
        initTerrainGenerator();
        _generateVoxelsDelegate = iVoxelTerrainGenerateDelegate(_activeTerrainGenerator.get(), &iVoxelTerrainGenerator::generate);
        initBlocks();
    }

    iVoxelTerrainComponent::iVoxelTerrainComponent(iVoxelTerrainGenerateDelegate generateVoxelsDelegate,
                                                   iVoxelTerrainPlacePropsDelegate placePropsDelegate,
                                                   uint32 lodCount,
                                                   uint32 lodRingRadius,
                                                   const iaVector3I &maxDiscoveryBoundaries)
    {
        con_assert_sticky(lodCount >= 2, "lod count out of range");
        con_assert_sticky(lodCount <= 11, "lod count out of range");
        con_assert_sticky(lodRingRadius >= 1, "lod ring radius out of range");

        con_assert_sticky(maxDiscoveryBoundaries._x > 0, "discovery boundaries out of range");
        con_assert_sticky(maxDiscoveryBoundaries._y > 0, "discovery boundaries out of range");
        con_assert_sticky(maxDiscoveryBoundaries._z > 0, "discovery boundaries out of range");

        _maxDiscoveryBoundaries = maxDiscoveryBoundaries;
        _placePropsDelegate = placePropsDelegate;
        _generateVoxelsDelegate = generateVoxelsDelegate;
        initTerrainGenerator();
        _lowestLOD = lodCount - 1;
        _lodRingRadius = std::max<int64>(1, lodRingRadius);
        // top-level blocks are discovered (and their top drawable children kept) well beyond the outermost ring
        _voxelBlockDiscoveryDistance = iaVector3I(_lodRingRadius + 3, _lodRingRadius + 3, _lodRingRadius + 3);

        initBlocks();
    }

    iVoxelTerrainComponent::~iVoxelTerrainComponent()
    {
        clearBlocks(false);
    }

    void iVoxelTerrainComponent::initTerrainGenerator()
    {
        _terrainGenerator = std::make_shared<iVoxelTerrainGenerator>();
        _activeTerrainGenerator = std::make_shared<iVoxelTerrainGenerator>(*_terrainGenerator);
    }

    const iVoxelTerrainGeneratorPtr &iVoxelTerrainComponent::getTerrainGenerator() const
    {
        return _terrainGenerator;
    }

    bool iVoxelTerrainComponent::usesBuiltInTerrainGenerator() const
    {
        return _activeTerrainGenerator != nullptr &&
               _generateVoxelsDelegate.isValid() &&
               _generateVoxelsDelegate == iVoxelTerrainGenerateDelegate(_activeTerrainGenerator.get(), &iVoxelTerrainGenerator::generate);
    }

    void iVoxelTerrainComponent::applyTerrainGeneratorChanges()
    {
        const bool builtIn = usesBuiltInTerrainGenerator();
        _activeTerrainGenerator = std::make_shared<iVoxelTerrainGenerator>(*_terrainGenerator);

        if (builtIn)
        {
            _generateVoxelsDelegate = iVoxelTerrainGenerateDelegate(_activeTerrainGenerator.get(), &iVoxelTerrainGenerator::generate);
        }
    }

    void iVoxelTerrainComponent::initBlocks()
    {
        _voxelBlocks.clear();
        _voxelBlocks.resize(_lowestLOD + 1);
    }

    void iVoxelTerrainComponent::clearBlocks(bool destroyEntities)
    {
        iEntityPtr entity = getEntity();
        iEntityScenePtr scene = (entity != nullptr) ? entity->getScene() : nullptr;

        for (auto &pair : _voxelBlocksMap)
        {
            iVoxelBlock *block = pair.second.get();
            if (block == nullptr)
            {
                continue;
            }

            if (iTaskManager::isInstantiated())
            {
                if (block->_voxelGenerationTaskID != iTask::INVALID_TASK_ID)
                {
                    if (!iTaskManager::getInstance().cancelQueuedTask(block->_voxelGenerationTaskID))
                    {
                        auto task = iTaskManager::getInstance().getTask(block->_voxelGenerationTaskID);
                        if (task != nullptr)
                        {
                            task->abort();
                        }
                    }
                    block->_voxelGenerationTaskID = iTask::INVALID_TASK_ID;
                }

                if (block->_meshGenerationTaskID != iTask::INVALID_TASK_ID)
                {
                    if (!iTaskManager::getInstance().cancelQueuedTask(block->_meshGenerationTaskID))
                    {
                        auto task = iTaskManager::getInstance().getTask(block->_meshGenerationTaskID);
                        if (task != nullptr)
                        {
                            task->abort();
                        }
                    }
                    block->_meshGenerationTaskID = iTask::INVALID_TASK_ID;
                }
            }

            if (destroyEntities && scene != nullptr && block->_entityID.isValid())
            {
                scene->destroyEntity(block->_entityID);
            }
            block->_entityID = iEntityID::getInvalid();

            if (destroyEntities && scene != nullptr && block->_collisionEntityID.isValid())
            {
                scene->destroyEntity(block->_collisionEntityID);
            }
            block->_collisionEntityID = iEntityID::getInvalid();
        }

        _voxelBlocksToDelete.clear();
        _voxelBlocksMap.clear();
        for (auto &lodMap : _voxelBlocks)
        {
            lodMap.clear();
        }

        _dirtyDiscovery = true;

        if (destroyEntities)
        {
            applyTerrainGeneratorChanges();
            applyTexturing();
        }
    }

    void iVoxelTerrainComponent::reset()
    {
        clearBlocks(true);
        increaseVersion();
    }

    void iVoxelTerrainComponent::setIsoLevel(float64 isoLevel)
    {
        _isoLevel = isoLevel;
    }

    float64 iVoxelTerrainComponent::getIsoLevel() const
    {
        return _isoLevel;
    }

    void iVoxelTerrainComponent::setVoxelSizeExponent(int32 exponent)
    {
        con_assert(exponent >= -30 && exponent <= 30, "voxel size exponent out of range");
        if (exponent < -30 || exponent > 30 || exponent == _voxelSizeExponent)
        {
            return;
        }

        _voxelSizeExponent = exponent;

        // existing block entities were placed and scaled with the previous voxel size
        reset();
        increaseVersion();
    }

    int32 iVoxelTerrainComponent::getVoxelSizeExponent() const
    {
        return _voxelSizeExponent;
    }

    float64 iVoxelTerrainComponent::getVoxelSize() const
    {
        // power of two, exactly representable
        return std::ldexp(1.0, _voxelSizeExponent);
    }

    iEntityComponentPtr iVoxelTerrainComponent::createInstance()
    {
        return new iVoxelTerrainComponent();
    }

    const iaString &iVoxelTerrainComponent::getTypeName()
    {
        static const iaString name("igor_voxel_terrain_component");
        return name;
    }

    const iaString &iVoxelTerrainComponent::getDisplayName()
    {
        static const iaString name("Voxel Terrain");
        return name;
    }

    const iaString &iVoxelTerrainComponent::getCategory()
    {
        static const iaString category("Environment");
        return category;
    }

    iEntityComponentPtr iVoxelTerrainComponent::getCopy()
    {
        iVoxelTerrainComponent *component = new iVoxelTerrainComponent(
            _generateVoxelsDelegate,
            _placePropsDelegate,
            _lowestLOD + 1,
            static_cast<uint32>(_lodRingRadius),
            _maxDiscoveryBoundaries);
        component->_terrainGenerator = std::make_shared<iVoxelTerrainGenerator>(*_terrainGenerator);
        component->_activeTerrainGenerator = std::make_shared<iVoxelTerrainGenerator>(*_activeTerrainGenerator);
        if (usesBuiltInTerrainGenerator())
        {
            component->_generateVoxelsDelegate = iVoxelTerrainGenerateDelegate(component->_activeTerrainGenerator.get(), &iVoxelTerrainGenerator::generate);
        }

        component->_observer = _observer;
        component->_material = _material;
        component->_texturingMode = _texturingMode;
        for (uint32 i = 0; i < LAYER_TEXTURE_COUNT; ++i)
        {
            component->_layerTextures[i] = _layerTextures[i];
        }
        component->_physicsMaterialID = _physicsMaterialID;
        component->_collisionEnabled = _collisionEnabled;
        component->_collisionRadius = _collisionRadius;
        component->_collisionAnchors = _collisionAnchors;
        component->_isoLevel = _isoLevel;
        component->_voxelSizeExponent = _voxelSizeExponent;
        component->_voxelBlockDiscoveryDistance = _voxelBlockDiscoveryDistance;
        component->_minDiscoveryBoundaries = _minDiscoveryBoundaries;
        component->_customDiscoveryDistance = _customDiscoveryDistance;
        return component;
    }

    bool iVoxelTerrainComponent::onLoad(iEntityPtr entity, bool &asyncLoad)
    {
        asyncLoad = false;

        if (_material != nullptr && iResourceManager::isInstantiated() && !_material->isProcessed())
        {
            asyncLoad = true;
            return false;
        }

        const bool materialUnusable = _material == nullptr ||
                                      !_material->isValid() ||
                                      _material->getShader() == nullptr ||
                                      !_material->getShader()->isValid();

        if (materialUnusable && iResourceManager::isInstantiated())
        {
            _material = nullptr;
            createDefaultMaterial();
        }

        applyTexturing();
        applyTerrainGeneratorChanges();

        return true;
    }

    void iVoxelTerrainComponent::onUnLoad(iEntityPtr entity)
    {
        clearBlocks(true);
    }

    void iVoxelTerrainComponent::setObserver(const iEntityID &observerID)
    {
        if (_observer != observerID)
        {
            _observer = observerID;
            _dirtyDiscovery = true;
            increaseVersion();
        }
    }

    const iEntityID &iVoxelTerrainComponent::getObserver() const
    {
        return _observer;
    }

    void iVoxelTerrainComponent::setMaterial(iMaterialPtr material)
    {
        _material = material;
        increaseVersion();
    }

    iMaterialPtr iVoxelTerrainComponent::getMaterial() const
    {
        return _material;
    }

    void iVoxelTerrainComponent::setTexturingMode(iVoxelTerrainTexturingMode mode)
    {
        if (_texturingMode != mode)
        {
            _texturingMode = mode;
            increaseVersion();
        }
    }

    iVoxelTerrainTexturingMode iVoxelTerrainComponent::getTexturingMode() const
    {
        return _texturingMode;
    }

    void iVoxelTerrainComponent::setLayerTexture(uint32 layer, const iResourceID &textureID)
    {
        con_assert(layer < LAYER_TEXTURE_COUNT, "layer index out of range");
        if (layer >= LAYER_TEXTURE_COUNT)
        {
            return;
        }

        if (_layerTextures[layer] != textureID)
        {
            _layerTextures[layer] = textureID;
            increaseVersion();
        }
    }

    const iResourceID &iVoxelTerrainComponent::getLayerTexture(uint32 layer) const
    {
        con_assert(layer < LAYER_TEXTURE_COUNT, "layer index out of range");
        if (layer >= LAYER_TEXTURE_COUNT)
        {
            static const iResourceID invalid = iResourceID::getInvalid();
            return invalid;
        }

        return _layerTextures[layer];
    }

    void iVoxelTerrainComponent::createDefaultMaterial()
    {
        if (!iResourceManager::isInstantiated())
        {
            return;
        }

        const iResourceID shaderID = iResourceManager::getInstance().getResourceID("igor_voxel_terrain_directional_light");
        if (!shaderID.isValid())
        {
            return;
        }

        iParameters param({
            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
            {IGOR_RESOURCE_PARAM_GENERATE, true},
            {IGOR_RESOURCE_PARAM_SHADER, iResourceManager::getInstance().loadResource<iShader>(shaderID)},
            {IGOR_RESOURCE_PARAM_AMBIENT, iaColor3f(0.7f, 0.7f, 0.7f)},
            {IGOR_RESOURCE_PARAM_DIFFUSE, iaColor3f(0.9f, 0.9f, 0.9f)},
            {IGOR_RESOURCE_PARAM_SPECULAR, iaColor3f(0.1f, 0.1f, 0.1f)},
            {IGOR_RESOURCE_PARAM_EMISSIVE, iaColor3f(0.05f, 0.05f, 0.05f)},
            {IGOR_RESOURCE_PARAM_SHININESS, 100.0f},
        });
        _material = iResourceManager::getInstance().loadResource<iMaterial>(param);
    }

    void iVoxelTerrainComponent::applyTexturing()
    {
        if (!iResourceManager::isInstantiated())
        {
            return;
        }

        if (_material == nullptr && getState() == iEntityComponentState::Active)
        {
            createDefaultMaterial();
        }

        if (_material == nullptr)
        {
            return;
        }

        const bool persistent = _material->getID().isValid() &&
                                (!iResourceManager::getInstance().getFilename(_material->getID()).isEmpty() ||
                                 !iResourceManager::getInstance().getAlias(_material->getID()).isEmpty() ||
                                 !_material->getSource().isEmpty());

        switch (_texturingMode)
        {
        case iVoxelTerrainTexturingMode::Triplanar:
        {
            const iResourceID whiteID = iResourceManager::getInstance().getResourceID("igor_texture_white");
            for (uint32 layer = 0; layer < LAYER_TEXTURE_COUNT; ++layer)
            {
                if (_layerTextures[layer].isValid())
                {
                    _material->setTexture(iResourceManager::getInstance().requestResource<iTexture>(_layerTextures[layer]), layer);
                }
                else if (!persistent || !_material->hasTextureUnit(layer) || _material->getTexture(layer) == nullptr)
                {
                    if (whiteID.isValid())
                    {
                        _material->setTexture(iResourceManager::getInstance().requestResource<iTexture>(whiteID), layer);
                    }
                }
            }
            break;
        }
        }
    }

    void iVoxelTerrainComponent::setCollisionEnabled(bool enabled)
    {
        _collisionEnabled = enabled;
    }

    bool iVoxelTerrainComponent::isCollisionEnabled() const
    {
        return _collisionEnabled;
    }

    void iVoxelTerrainComponent::setCollisionRadius(uint32 radius)
    {
        _collisionRadius = std::max<uint32>(1, radius);
    }

    uint32 iVoxelTerrainComponent::getCollisionRadius() const
    {
        return _collisionRadius;
    }

    void iVoxelTerrainComponent::addCollisionAnchor(const iEntityID &entityID)
    {
        if (!entityID.isValid() || std::find(_collisionAnchors.begin(), _collisionAnchors.end(), entityID) != _collisionAnchors.end())
        {
            return;
        }

        _collisionAnchors.push_back(entityID);
        increaseVersion();
    }

    void iVoxelTerrainComponent::removeCollisionAnchor(const iEntityID &entityID)
    {
        auto iter = std::find(_collisionAnchors.begin(), _collisionAnchors.end(), entityID);
        if (iter != _collisionAnchors.end())
        {
            _collisionAnchors.erase(iter);
            increaseVersion();
        }
    }

    void iVoxelTerrainComponent::clearCollisionAnchors()
    {
        if (!_collisionAnchors.empty())
        {
            _collisionAnchors.clear();
            increaseVersion();
        }
    }

    const std::vector<iEntityID> &iVoxelTerrainComponent::getCollisionAnchors() const
    {
        return _collisionAnchors;
    }

    void iVoxelTerrainComponent::setPhysicsMaterialID(uint64 materialID)
    {
        _physicsMaterialID = materialID;
        increaseVersion();
    }

    uint64 iVoxelTerrainComponent::getPhysicsMaterialID() const
    {
        return _physicsMaterialID;
    }

    void iVoxelTerrainComponent::setGenerateVoxelsDelegate(iVoxelTerrainGenerateDelegate delegate)
    {
        _generateVoxelsDelegate = delegate;
        increaseVersion();
    }

    const iVoxelTerrainGenerateDelegate &iVoxelTerrainComponent::getGenerateVoxelsDelegate() const
    {
        return _generateVoxelsDelegate;
    }

    void iVoxelTerrainComponent::setPlacePropsDelegate(iVoxelTerrainPlacePropsDelegate delegate)
    {
        _placePropsDelegate = delegate;
        increaseVersion();
    }

    const iVoxelTerrainPlacePropsDelegate &iVoxelTerrainComponent::getPlacePropsDelegate() const
    {
        return _placePropsDelegate;
    }

    void iVoxelTerrainComponent::setLODCount(uint32 lodCount)
    {
        con_assert(lodCount >= MIN_LOD_COUNT && lodCount <= MAX_LOD_COUNT, "lod count out of range");
        if (lodCount < MIN_LOD_COUNT || lodCount > MAX_LOD_COUNT || lodCount == _lowestLOD + 1)
        {
            return;
        }

        _lowestLOD = lodCount - 1;
        clearBlocks(true);
        initBlocks();
        increaseVersion();
    }

    uint32 iVoxelTerrainComponent::getLODCount() const
    {
        return _lowestLOD + 1;
    }

    void iVoxelTerrainComponent::setLODRingRadius(uint32 lodRingRadius)
    {
        con_assert(lodRingRadius >= 1, "lod ring radius out of range");
        const int64 clamped = std::max<int64>(1, lodRingRadius);
        if (clamped == _lodRingRadius)
        {
            return;
        }

        _lodRingRadius = clamped;
        if (!_customDiscoveryDistance)
        {
            _voxelBlockDiscoveryDistance = iaVector3I(_lodRingRadius + 3, _lodRingRadius + 3, _lodRingRadius + 3);
        }
        _dirtyDiscovery = true;
        increaseVersion();
    }

    uint32 iVoxelTerrainComponent::getLODRingRadius() const
    {
        return static_cast<uint32>(_lodRingRadius);
    }

    void iVoxelTerrainComponent::setDiscoveryDistance(const iaVector3I &discoveryDistance)
    {
        const iaVector3I clamped(
            std::clamp<int64>(discoveryDistance._x, 1, INFINITE_DISCOVERY_BOUNDARY),
            std::clamp<int64>(discoveryDistance._y, 1, INFINITE_DISCOVERY_BOUNDARY),
            std::clamp<int64>(discoveryDistance._z, 1, INFINITE_DISCOVERY_BOUNDARY));
        const bool changed = !(clamped == _voxelBlockDiscoveryDistance);
        _customDiscoveryDistance = true;
        if (!changed)
        {
            return;
        }

        _voxelBlockDiscoveryDistance = clamped;
        _dirtyDiscovery = true;
        increaseVersion();
    }

    const iaVector3I &iVoxelTerrainComponent::getDiscoveryDistance() const
    {
        return _voxelBlockDiscoveryDistance;
    }

    void iVoxelTerrainComponent::setMaxDiscoveryBoundaries(const iaVector3I &maxDiscoveryBoundaries)
    {
        con_assert(maxDiscoveryBoundaries._x > 0 && maxDiscoveryBoundaries._y > 0 && maxDiscoveryBoundaries._z > 0,
                   "discovery boundaries out of range");
        if (maxDiscoveryBoundaries._x <= 0 || maxDiscoveryBoundaries._y <= 0 || maxDiscoveryBoundaries._z <= 0 ||
            maxDiscoveryBoundaries._x <= _minDiscoveryBoundaries._x || maxDiscoveryBoundaries._y <= _minDiscoveryBoundaries._y ||
            maxDiscoveryBoundaries._z <= _minDiscoveryBoundaries._z ||
            maxDiscoveryBoundaries == _maxDiscoveryBoundaries)
        {
            return;
        }

        _maxDiscoveryBoundaries = maxDiscoveryBoundaries;
        reset();
        increaseVersion();
    }

    const iaVector3I &iVoxelTerrainComponent::getMaxDiscoveryBoundaries() const
    {
        return _maxDiscoveryBoundaries;
    }

    void iVoxelTerrainComponent::setMinDiscoveryBoundaries(const iaVector3I &minDiscoveryBoundaries)
    {
        con_assert(minDiscoveryBoundaries._x >= -INFINITE_DISCOVERY_BOUNDARY && minDiscoveryBoundaries._x < _maxDiscoveryBoundaries._x &&
                       minDiscoveryBoundaries._y >= -INFINITE_DISCOVERY_BOUNDARY && minDiscoveryBoundaries._y < _maxDiscoveryBoundaries._y &&
                       minDiscoveryBoundaries._z >= -INFINITE_DISCOVERY_BOUNDARY && minDiscoveryBoundaries._z < _maxDiscoveryBoundaries._z,
                   "lower discovery boundaries out of range");
        if (minDiscoveryBoundaries._x < -INFINITE_DISCOVERY_BOUNDARY || minDiscoveryBoundaries._x >= _maxDiscoveryBoundaries._x ||
            minDiscoveryBoundaries._y < -INFINITE_DISCOVERY_BOUNDARY || minDiscoveryBoundaries._y >= _maxDiscoveryBoundaries._y ||
            minDiscoveryBoundaries._z < -INFINITE_DISCOVERY_BOUNDARY || minDiscoveryBoundaries._z >= _maxDiscoveryBoundaries._z ||
            minDiscoveryBoundaries == _minDiscoveryBoundaries)
        {
            return;
        }

        _minDiscoveryBoundaries = minDiscoveryBoundaries;
        reset();
        increaseVersion();
    }

    const iaVector3I &iVoxelTerrainComponent::getMinDiscoveryBoundaries() const
    {
        return _minDiscoveryBoundaries;
    }

    bool iVoxelTerrainComponent::isBlockEntity(const iEntityID &entityID) const
    {
        if (!entityID.isValid())
        {
            return false;
        }

        for (const auto &pair : _voxelBlocksMap)
        {
            if (pair.second != nullptr && (pair.second->_entityID == entityID || pair.second->_collisionEntityID == entityID))
            {
                return true;
            }
        }

        return false;
    }

    void iVoxelTerrainComponent::modify(const iaSphereI &sphere, uint8 density)
    {
        auto op = std::make_shared<iVoxelOperationSphere>(sphere, density);
        _operationsQueueMutex.lock();
        _operationsQueue.push_back(std::move(op));
        _operationsQueueMutex.unlock();
    }

    void iVoxelTerrainComponent::modify(const iAABoxI &box, uint8 density)
    {
        auto op = std::make_shared<iVoxelOperationBox>(box, density);
        _operationsQueueMutex.lock();
        _operationsQueue.push_back(std::move(op));
        _operationsQueueMutex.unlock();
    }

    uint8 iVoxelTerrainComponent::getVoxelDensity(iaVector3I pos) const
    {
        uint8 result = 0;

        if (_voxelBlocks.empty())
        {
            return result;
        }

        iaVector3I voxelBlockPos(pos);
        voxelBlockPos._x = voxelBlockPos._x >= 0 ? voxelBlockPos._x / static_cast<int64>(VOXEL_BLOCK_SIZE) : -((-voxelBlockPos._x + static_cast<int64>(VOXEL_BLOCK_SIZE) - 1) / static_cast<int64>(VOXEL_BLOCK_SIZE));
        voxelBlockPos._y = voxelBlockPos._y >= 0 ? voxelBlockPos._y / static_cast<int64>(VOXEL_BLOCK_SIZE) : -((-voxelBlockPos._y + static_cast<int64>(VOXEL_BLOCK_SIZE) - 1) / static_cast<int64>(VOXEL_BLOCK_SIZE));
        voxelBlockPos._z = voxelBlockPos._z >= 0 ? voxelBlockPos._z / static_cast<int64>(VOXEL_BLOCK_SIZE) : -((-voxelBlockPos._z + static_cast<int64>(VOXEL_BLOCK_SIZE) - 1) / static_cast<int64>(VOXEL_BLOCK_SIZE));

        const auto &voxelBlocksLOD0 = _voxelBlocks[0];
        auto blockIter = voxelBlocksLOD0.find(voxelBlockPos);
        if (blockIter != voxelBlocksLOD0.end())
        {
            auto block = (*blockIter).second;
            if (block->_voxelData != nullptr &&
                block->_voxelData->hasData())
            {
                iaVector3I voxelRelativePos(pos);

                voxelRelativePos._x = voxelRelativePos._x % static_cast<int64>(VOXEL_BLOCK_SIZE);
                voxelRelativePos._y = voxelRelativePos._y % static_cast<int64>(VOXEL_BLOCK_SIZE);
                voxelRelativePos._z = voxelRelativePos._z % static_cast<int64>(VOXEL_BLOCK_SIZE);

                if (voxelRelativePos._x < 0)
                {
                    voxelRelativePos._x += VOXEL_BLOCK_SIZE;
                }
                if (voxelRelativePos._y < 0)
                {
                    voxelRelativePos._y += VOXEL_BLOCK_SIZE;
                }
                if (voxelRelativePos._z < 0)
                {
                    voxelRelativePos._z += VOXEL_BLOCK_SIZE;
                }

                result = block->_voxelData->getVoxelDensity(voxelRelativePos);
            }
        }

        return result;
    }

    bool iVoxelTerrainComponent::castRay(const iaVector3I &from, const iaVector3I &to, iaVector3I &outside, iaVector3I &inside) const
    {
        iaVector3I u(from);
        iaVector3I delta(to);
        delta -= from;
        iaVector3I step;

        step._x = (delta._x > 0) ? 1 : -1;
        step._y = (delta._y > 0) ? 1 : -1;
        step._z = (delta._z > 0) ? 1 : -1;

        if (delta._x < 0)
        {
            delta._x = -delta._x;
        }
        if (delta._y < 0)
        {
            delta._y = -delta._y;
        }
        if (delta._z < 0)
        {
            delta._z = -delta._z;
        }

        int64 dist = (delta._x > delta._y) ? delta._x : delta._y;
        dist = (dist > delta._z) ? dist : delta._z;

        iaVector3I err(delta._x, delta._y, delta._z);

        outside = u;

        for (int64 i = 0; i < dist; ++i)
        {
            if (getVoxelDensity(iaVector3I(u._x, u._y, u._z)) != 0)
            {
                inside = u;
                return true;
            }

            outside = u;

            err += delta;

            if (err._x > dist)
            {
                err._x -= dist;
                u._x += step._x;
            }

            if (err._y > dist)
            {
                err._y -= dist;
                u._y += step._y;
            }

            if (err._z > dist)
            {
                err._z -= dist;
                u._z += step._z;
            }
        }

        return false;
    }


    bool iVoxelTerrainComponent::getWorldBounds(iaSphered &sphere) const
    {
        if (getEntity() == nullptr)
        {
            return false;
        }

        iaMatrixd worldMatrix;
        worldMatrix.identity();
        for (iEntityPtr current = getEntity(); current != nullptr; current = current->getParent())
        {
            auto transform = current->getComponent<iTransformComponent>();
            if (transform == nullptr)
            {
                continue;
            }

            // compose from local transforms so the bounds do not depend on a pending hierarchy update
            worldMatrix = transform->getTransform().getMatrix() * worldMatrix;
        }

        const float64 voxelSize = getVoxelSize();
        iaVector3d localMin;
        iaVector3d localMax;
        bool hasBounds = false;

        const bool infinite = _maxDiscoveryBoundaries._x >= INFINITE_DISCOVERY_BOUNDARY &&
                              _maxDiscoveryBoundaries._y >= INFINITE_DISCOVERY_BOUNDARY &&
                              _maxDiscoveryBoundaries._z >= INFINITE_DISCOVERY_BOUNDARY;

        if (!infinite)
        {
            const float64 lowestLODBlockSize = static_cast<float64>(iVoxelBlock::VOXEL_BLOCK_SIZE) *
                                               static_cast<float64>(1u << _lowestLOD) * voxelSize;
            localMin.set(static_cast<float64>(_minDiscoveryBoundaries._x) * lowestLODBlockSize,
                         static_cast<float64>(_minDiscoveryBoundaries._y) * lowestLODBlockSize,
                         static_cast<float64>(_minDiscoveryBoundaries._z) * lowestLODBlockSize);
            localMax.set(static_cast<float64>(_maxDiscoveryBoundaries._x) * lowestLODBlockSize,
                         static_cast<float64>(_maxDiscoveryBoundaries._y) * lowestLODBlockSize,
                         static_cast<float64>(_maxDiscoveryBoundaries._z) * lowestLODBlockSize);
            hasBounds = true;
        }
        else
        {
            for (const auto &pair : _voxelBlocksMap)
            {
                const iVoxelBlock *block = pair.second.get();
                if (block == nullptr)
                {
                    continue;
                }

                const float64 blockSize = static_cast<float64>(block->_size) * voxelSize;
                const iaVector3d blockMin(static_cast<float64>(block->_positionInLOD._x) * blockSize,
                                          static_cast<float64>(block->_positionInLOD._y) * blockSize,
                                          static_cast<float64>(block->_positionInLOD._z) * blockSize);
                const iaVector3d blockMax = blockMin + iaVector3d(blockSize, blockSize, blockSize);

                if (!hasBounds)
                {
                    localMin = blockMin;
                    localMax = blockMax;
                    hasBounds = true;
                }
                else
                {
                    localMin._x = std::min(localMin._x, blockMin._x);
                    localMin._y = std::min(localMin._y, blockMin._y);
                    localMin._z = std::min(localMin._z, blockMin._z);
                    localMax._x = std::max(localMax._x, blockMax._x);
                    localMax._y = std::max(localMax._y, blockMax._y);
                    localMax._z = std::max(localMax._z, blockMax._z);
                }
            }
        }

        if (!hasBounds)
        {
            return false;
        }

        iaVector3d worldMin;
        iaVector3d worldMax;
        bool firstCorner = true;
        for (int i = 0; i < 8; ++i)
        {
            const iaVector3d corner((i & 1) ? localMax._x : localMin._x,
                                    (i & 2) ? localMax._y : localMin._y,
                                    (i & 4) ? localMax._z : localMin._z);
            const iaVector3d worldCorner = worldMatrix * corner;
            if (firstCorner)
            {
                worldMin = worldCorner;
                worldMax = worldCorner;
                firstCorner = false;
            }
            else
            {
                worldMin._x = std::min(worldMin._x, worldCorner._x);
                worldMin._y = std::min(worldMin._y, worldCorner._y);
                worldMin._z = std::min(worldMin._z, worldCorner._z);
                worldMax._x = std::max(worldMax._x, worldCorner._x);
                worldMax._y = std::max(worldMax._y, worldCorner._y);
                worldMax._z = std::max(worldMax._z, worldCorner._z);
            }
        }

        sphere._center = (worldMin + worldMax) * 0.5;
        sphere._radius = (worldMax - worldMin).length() * 0.5;
        return true;
    }

    std::vector<iaString> iVoxelTerrainComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("LODs: ") + iaString::toString(_lowestLOD + 1) +
                         " Blocks: " + iaString::toString(_voxelBlocksMap.size()));

        return result;
    }

} // namespace igor
