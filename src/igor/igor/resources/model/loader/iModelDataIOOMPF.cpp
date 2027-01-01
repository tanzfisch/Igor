// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/loader/iModelDataIOOMPF.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iParticleEmitterComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/model/iModel.h>

#include <ompf/ompf.h>
#include <ompf/chunks/ompfTransformChunk.h>
#include <ompf/chunks/ompfMeshChunk.h>
#include <ompf/chunks/ompfGroupChunk.h>
#include <ompf/chunks/ompfExternalReferenceChunk.h>
#include <ompf/chunks/ompfEmitterChunk.h>
#include <ompf/chunks/ompfParticleSystemChunk.h>
#include <ompf/chunks/ompfMaterialReferenceChunk.h>

#include <iaux/system/iaConsole.h>
#include <iaux/system/iaFile.h>
#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    iModelDataIOOMPF::iModelDataIOOMPF()
    {
        _ompf = new OMPF::OMPF();
        _name = "Open Model Package Format";
        _identifier = "ompf";
    }

    iModelDataIOOMPF::~iModelDataIOOMPF()
    {
        clearMaterials();
        delete _ompf;
    }

    iModelDataIO *iModelDataIOOMPF::createInstance()
    {
        return static_cast<iModelDataIO *>(new iModelDataIOOMPF());
    }

    static void calculateBoundingBox(const float32 *vertexData, uint32 vertexSize, uint32 vertexCount, iaVector3d &minPos, iaVector3d &maxPos)
    {
        for (uint32 vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
        {
            uint32 offset = vertexIndex * vertexSize;

            if (vertexIndex == 0)
            {
                minPos.set(vertexData[offset + 0], vertexData[offset + 1], vertexData[offset + 2]);
                maxPos = minPos;
            }
            else
            {
                if (vertexData[offset + 0] < minPos._x)
                {
                    minPos._x = vertexData[offset + 0];
                }
                if (vertexData[offset + 1] < minPos._y)
                {
                    minPos._y = vertexData[offset + 1];
                }
                if (vertexData[offset + 2] < minPos._z)
                {
                    minPos._z = vertexData[offset + 2];
                }
                if (vertexData[offset + 0] > maxPos._x)
                {
                    maxPos._x = vertexData[offset + 0];
                }
                if (vertexData[offset + 1] > maxPos._y)
                {
                    maxPos._y = vertexData[offset + 1];
                }
                if (vertexData[offset + 2] > maxPos._z)
                {
                    maxPos._z = vertexData[offset + 2];
                }
            }
        }
    }

    void iModelDataIOOMPF::populateMeshEntity(iEntityPtr entity, OMPF::ompfBaseChunk *chunk)
    {
        OMPF::ompfMeshChunk *meshChunk = static_cast<OMPF::ompfMeshChunk *>(chunk);

        con_assert(meshChunk->getVertexDataSize() >= 3, "invalid data");
        con_assert(meshChunk->getIndexDataSize() >= 3, "invalid data");

        const bool keepMesh = _parameters.getParameterValue<bool>(IGOR_RESOURCE_PARAM_KEEP_MESH, false);

        iMeshPtr mesh = iMesh::create();

        iBufferLayout layout;
        layout.addElement({iShaderDataType::Float3});
        if (meshChunk->getNormalsPerVertex() != 0)
        {
            layout.addElement({iShaderDataType::Float3});
        }
        if (meshChunk->getColorsPerVertex() != 0)
        {
            layout.addElement({iShaderDataType::Float4});
        }
        for (int i = 0; i < meshChunk->getTexCoordPerVertex(); ++i)
        {
            layout.addElement({iShaderDataType::Float2});
        }

        mesh->setData(meshChunk->getIndexData(), meshChunk->getIndexDataSize(), meshChunk->getVertexData(), meshChunk->getVertexDataSize(), layout, keepMesh);

        mesh->setVertexCount(meshChunk->getVertexCount());
        mesh->setIndexCount(meshChunk->getIndexCount());
        mesh->setTrianglesCount(meshChunk->getIndexCount() / 3);

        mesh->setHasNormals(meshChunk->getNormalsPerVertex() != 0);
        mesh->setHasColors(meshChunk->getColorsPerVertex() != 0);
        mesh->setTextureCoordinatesCount(meshChunk->getTexCoordPerVertex());

        iaVector3d minPos;
        iaVector3d maxPos;
        calculateBoundingBox(reinterpret_cast<const float32 *>(meshChunk->getVertexData()), layout.getStride() / 4, meshChunk->getVertexCount(), minPos, maxPos);

        iAABoxd bbox;
        bbox.setMinMax(minPos, maxPos);
        mesh->setBoundingBox(bbox);

        iMaterialID materialID = getMaterialID(meshChunk->getMaterialChunkID());
        iMaterialPtr material = iResourceManager::getInstance().getResource<iMaterial>(materialID);

        auto *meshComp = entity->addComponent(new iMeshRenderComponent());
        meshComp->addMesh(mesh, material);
    }

    void iModelDataIOOMPF::populateParticleSystemEntity(iEntityPtr entity, OMPF::ompfBaseChunk *chunk)
    {
        OMPF::ompfParticleSystemChunk *psChunk = static_cast<OMPF::ompfParticleSystemChunk *>(chunk);
        auto *psComp = entity->addComponent(new iParticleSystemComponent());
        iParticleSystem &ps = psComp->getParticleSystem();

        psComp->setMaxParticleCount(psChunk->getMaxParticleCount());
        psComp->setLoop(psChunk->isLooped());

        iaKeyFrameGraphColor4f colorGradient;
        psChunk->getColorGradient(colorGradient);
        ps.setColorGradient(colorGradient);

        iaKeyFrameGraphf emissionGradient;
        psChunk->getEmissionGradient(emissionGradient);
        ps.setEmissionGradient(emissionGradient);

        ps.setVortexTorque(psChunk->getVortexTorqueMin(), psChunk->getVortexTorqueMax());
        ps.setVortexRange(psChunk->getVortexRangeMin(), psChunk->getVortexRangeMax());
        ps.setVortexCheckRange(psChunk->getVortexCheckRange());
        ps.setTextureTiling(psChunk->getTextureColumns(), psChunk->getTextureRows());

        iaKeyFrameGraphVector2f startSizeGradient;
        psChunk->getStartSizeGradient(startSizeGradient);
        ps.setStartSizeGradient(startSizeGradient);

        iaKeyFrameGraphf sizeScaleGradient;
        psChunk->getSizeScaleGradient(sizeScaleGradient);
        ps.setSizeScaleGradient(sizeScaleGradient);

        iaKeyFrameGraphVector2f startAgeGradient;
        psChunk->getStartAgeGradient(startAgeGradient);
        ps.setStartAgeGradient(startAgeGradient);

        iaKeyFrameGraphVector2f orientationRateGradient;
        psChunk->getStartOrientationRateGradient(orientationRateGradient);
        ps.setStartOrientationRateGradient(orientationRateGradient);

        iaKeyFrameGraphVector2f orientationGradient;
        psChunk->getStartOrientationGradient(orientationGradient);
        ps.setStartOrientationGradient(orientationGradient);

        iaKeyFrameGraphVector2f liftGradient;
        psChunk->getStartLiftGradient(liftGradient);
        ps.setStartLiftGradient(liftGradient);

        iaKeyFrameGraphVector2f velocityGradient;
        psChunk->getStartVelocityGradient(velocityGradient);
        ps.setStartVelocityGradient(velocityGradient);

        ps.setVortexToParticleRate(psChunk->getVortexToParticleRate());
        ps.setVorticityConfinement(psChunk->getVorticityConfinement());
        ps.setAirDrag(psChunk->getAirDrag());
        ps.setPeriodTime(psChunk->getPeriodTime());
        ps.setVelocityOriented(psChunk->getVelocityOriented());

        iMaterialID materialID = getMaterialID(psChunk->getMaterialChunkID());
        psComp->setMaterial(iResourceManager::getInstance().getResource<iMaterial>(materialID));
    }

    iEntityPtr iModelDataIOOMPF::createEntityTree(iEntityScenePtr scene, iEntityPtr parent, OMPF::ompfBaseChunk *currentChunk)
    {
        iEntityPtr result = nullptr;

        switch (currentChunk->getType())
        {
        case OMPF::OMPFChunkType::Transform:
        {
            OMPF::ompfTransformChunk *transformChunk = static_cast<OMPF::ompfTransformChunk *>(currentChunk);
            result = scene->createEntity(currentChunk->getName());
            auto *transform = result->addComponent(new iTransformComponent());
            iaMatrixd matrix;
            transformChunk->getMatrix(matrix);
            transform->setMatrix(matrix);
            break;
        }

        case OMPF::OMPFChunkType::External:
        {
            OMPF::ompfExternalReferenceChunk *externalRefChunk = static_cast<OMPF::ompfExternalReferenceChunk *>(currentChunk);
            result = scene->createEntity(currentChunk->getName());
            iModelPtr extModel = iResourceManager::getInstance().requestResource<iModel>(externalRefChunk->getReference());
            result->addComponent(new iMeshReferenceComponent(extModel));
            break;
        }

        case OMPF::OMPFChunkType::Group:
        {
            result = scene->createEntity(currentChunk->getName());
            break;
        }

        case OMPF::OMPFChunkType::Emitter:
        {
            OMPF::ompfEmitterChunk *emitterChunk = static_cast<OMPF::ompfEmitterChunk *>(currentChunk);
            result = scene->createEntity(currentChunk->getName());
            auto *emitter = result->addComponent(new iParticleEmitterComponent());
            emitter->setSize(emitterChunk->getSize());
            emitter->setEmitterType(static_cast<iEmitterType>(emitterChunk->getType()));
            break;
        }

        case OMPF::OMPFChunkType::ParticleSystem:
        {
            result = scene->createEntity(currentChunk->getName());
            populateParticleSystemEntity(result, currentChunk);
            break;
        }

        case OMPF::OMPFChunkType::Mesh:
        {
            result = scene->createEntity(currentChunk->getName());
            populateMeshEntity(result, currentChunk);
            break;
        }

        case OMPF::OMPFChunkType::Header:
        case OMPF::OMPFChunkType::Invalid:
            con_err("unexpected chunk type with id 0x" << std::hex << static_cast<uint64>(currentChunk->getType()) << std::dec);
            return nullptr;

        default:
            con_err("unknown chunk type with id 0x" << std::hex << static_cast<uint64>(currentChunk->getType()) << std::dec);
            return nullptr;
        }

        if (result != nullptr)
        {
            _entityToChunk[result->getID()] = currentChunk->getID();
            _chunkToEntity[currentChunk->getID()] = result;

            if (parent != nullptr)
            {
                result->setParent(parent);
            }

            for (auto childChunk : currentChunk->getChildren())
            {
                createEntityTree(scene, result, childChunk);
            }
        }

        return result;
    }

    void iModelDataIOOMPF::linkEntities(OMPF::ompfBaseChunk *currentChunk)
    {
        if (currentChunk->getType() == OMPF::OMPFChunkType::ParticleSystem)
        {
            OMPF::ompfParticleSystemChunk *psChunk = static_cast<OMPF::ompfParticleSystemChunk *>(currentChunk);
            iEntityPtr psEntity = getEntityByChunkID(psChunk->getID());
            iEntityPtr emitterEntity = getEntityByChunkID(psChunk->getEmitterChunkID());
            if (psEntity != nullptr && emitterEntity != nullptr)
            {
                auto *psComp = psEntity->getComponent<iParticleSystemComponent>();
                if (psComp != nullptr)
                {
                    psComp->setEmitter(emitterEntity->getID());
                }
            }
        }

        for (auto child : currentChunk->getChildren())
        {
            linkEntities(child);
        }
    }

    iEntitySceneID iModelDataIOOMPF::importData(const iParameters &parameters)
    {
        _parameters = parameters;

        const iaString filename = _parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "");
        _ompf->loadFile(filename);

        if (_ompf->getRoot()->getChildren().empty())
        {
            return iEntitySceneID::getInvalid();
        }

        iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("ompf_model", iEntitySceneID::getInvalid(), false);
        createMaterials();
        createEntityTree(scene, nullptr, _ompf->getRoot()->getChildren()[0]);
        linkEntities(_ompf->getRoot()->getChildren()[0]);

        return scene->getID();
    }

    void iModelDataIOOMPF::createMaterials()
    {
        for (const auto materialReferenceChunk : _ompf->getMaterialReferenceChunks())
        {
            createMaterial(materialReferenceChunk);
        }
    }

    void iModelDataIOOMPF::createMaterial(OMPF::ompfMaterialReferenceChunk *materialReferenceChunk)
    {
        iParameters param({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MATERIAL},
                           {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Cache}});

        if (iaUUID::isUUID(materialReferenceChunk->getReference()))
        {
            iaUUID uuid(materialReferenceChunk->getReference());
            param.setParameter(IGOR_RESOURCE_PARAM_ID, uuid);
        }
        else
        {
            param.setParameter(IGOR_RESOURCE_PARAM_SOURCE, materialReferenceChunk->getReference());
        }

        iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(param);
        if (material == nullptr)
        {
            return;
        }

        _materialMapping[materialReferenceChunk->getID()] = material->getID();
    }

    void iModelDataIOOMPF::exportData(const iParameters &parameters)
    {
        iEntityPtr entity = parameters.getParameterValue<iEntityPtr>(IGOR_RESOURCE_PARAM_ENTITY, nullptr);
        const iaString filename = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "");
        const iSaveMode saveMode = parameters.getParameterValue<iSaveMode>(IGOR_RESOURCE_PARAM_EXPORT_MODE, iSaveMode::KeepExternals);

        con_assert(entity != nullptr, "zero pointer");
        con_assert(!filename.isEmpty(), "empty string");

        if (entity != nullptr && !filename.isEmpty())
        {
            _saveMode = saveMode;
            _filename = filename;

            exportEntityTree(entity, static_cast<OMPF::ompfBaseChunk *>(_ompf->getRoot()));

            if (!_ompf->getRoot()->getChildren().empty())
            {
                linkChunks(_ompf->getRoot()->getChildren()[0]);
            }

            _ompf->saveFile(filename);
        }
        else
        {
            con_err("invalid parameter");
        }
    }

    void iModelDataIOOMPF::exportEntityTree(iEntityPtr entity, OMPF::ompfBaseChunk *parentChunk)
    {
        if (entity == nullptr || parentChunk == nullptr)
        {
            return;
        }

        auto *transform = entity->getComponent<iTransformComponent>();
        auto *meshRender = entity->getComponent<iMeshRenderComponent>();
        auto *meshRef = entity->getComponent<iMeshReferenceComponent>();
        auto *emitter = entity->getComponent<iParticleEmitterComponent>();
        auto *particleSystem = entity->getComponent<iParticleSystemComponent>();

        OMPF::ompfBaseChunk *primaryChunk = nullptr;
        bool recurseChildren = true;

        if (meshRef != nullptr && _saveMode == iSaveMode::KeepExternals)
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(createExternalReferenceChunk(meshRef));
            recurseChildren = false;
        }
        else if (meshRender != nullptr && !meshRender->getMeshReferences().empty())
        {
            const auto &refs = meshRender->getMeshReferences();
            if (refs.size() == 1)
            {
                primaryChunk = static_cast<OMPF::ompfBaseChunk *>(createMeshChunk(refs[0]._mesh, refs[0]._material));
            }
            else
            {
                primaryChunk = static_cast<OMPF::ompfBaseChunk *>(_ompf->createGroupChunk());
                for (size_t i = 0; i < refs.size(); ++i)
                {
                    OMPF::ompfMeshChunk *mc = createMeshChunk(refs[i]._mesh, refs[i]._material);
                    if (mc != nullptr)
                    {
                        mc->setName(entity->getName() + "_" + iaString::toString(i));
                        primaryChunk->insertChunk(mc);
                    }
                }
            }
        }
        else if (emitter != nullptr)
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(createEmitterChunk(emitter));
        }
        else if (particleSystem != nullptr)
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(createParticleSystemChunk(particleSystem));
        }
        else if (transform != nullptr)
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(createTransformChunk(transform));
            transform = nullptr;
        }
        else
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(_ompf->createGroupChunk());
        }

        if (primaryChunk == nullptr)
        {
            primaryChunk = static_cast<OMPF::ompfBaseChunk *>(_ompf->createGroupChunk());
        }

        OMPF::ompfBaseChunk *attachChunk = primaryChunk;
        if (transform != nullptr)
        {
            OMPF::ompfTransformChunk *xformChunk = createTransformChunk(transform);
            xformChunk->setName(entity->getName());
            parentChunk->insertChunk(xformChunk);
            primaryChunk->setName(entity->getName());
            xformChunk->insertChunk(primaryChunk);
            attachChunk = xformChunk;
        }
        else
        {
            primaryChunk->setName(entity->getName());
            parentChunk->insertChunk(primaryChunk);
        }

        _entityToChunk[entity->getID()] = primaryChunk->getID();
        _chunkToEntity[primaryChunk->getID()] = entity;

        if (recurseChildren)
        {
            for (auto child : entity->getChildren())
            {
                exportEntityTree(child, attachChunk);
            }
        }
    }

    void iModelDataIOOMPF::linkChunks(OMPF::ompfBaseChunk *currentChunk)
    {
        if (currentChunk->getType() == OMPF::OMPFChunkType::ParticleSystem)
        {
            OMPF::ompfParticleSystemChunk *psChunk = static_cast<OMPF::ompfParticleSystemChunk *>(currentChunk);
            iEntityPtr psEntity = getEntityByChunkID(psChunk->getID());
            if (psEntity != nullptr)
            {
                auto *psComp = psEntity->getComponent<iParticleSystemComponent>();
                if (psComp != nullptr && psComp->getEmitter().isValid())
                {
                    uint32 emitterChunkID = getChunkIDByEntityID(psComp->getEmitter());
                    psChunk->setEmitterChunkID(emitterChunkID);
                }
            }
        }

        for (auto child : currentChunk->getChildren())
        {
            linkChunks(child);
        }
    }

    OMPF::ompfTransformChunk *iModelDataIOOMPF::createTransformChunk(iTransformComponent *component)
    {
        OMPF::ompfTransformChunk *result = _ompf->createTransformChunk();
        iaMatrixd matrix = component->getTransform().getMatrix();
        result->setMatrix(matrix);
        return result;
    }

    OMPF::ompfExternalReferenceChunk *iModelDataIOOMPF::createExternalReferenceChunk(iMeshReferenceComponent *component)
    {
        OMPF::ompfExternalReferenceChunk *result = _ompf->createExternalReferenceChunk();
        if (component->getModel() != nullptr)
        {
            result->setReference(iResourceManager::getInstance().getRelativePath(component->getModel()->getSource()));
        }
        return result;
    }

    OMPF::ompfEmitterChunk *iModelDataIOOMPF::createEmitterChunk(iParticleEmitterComponent *component)
    {
        OMPF::ompfEmitterChunk *result = _ompf->createEmitterChunk();
        result->setSize(component->getSize());
        result->setType(static_cast<OMPF::OMPFEmitterType>(component->getEmitterType()));
        return result;
    }

    OMPF::ompfParticleSystemChunk *iModelDataIOOMPF::createParticleSystemChunk(iParticleSystemComponent *component)
    {
        OMPF::ompfParticleSystemChunk *result = _ompf->createParticleSystemChunk();
        iParticleSystem &ps = component->getParticleSystem();
        result->setMaxParticleCount(component->getMaxParticleCount());
        result->setLoop(component->isLooped());

        iaKeyFrameGraphColor4f colorGradient;
        ps.getColorGradient(colorGradient);
        result->setColorGradient(colorGradient);

        iaKeyFrameGraphf emissionGradient;
        ps.getEmissionGradient(emissionGradient);
        result->setEmissionGradient(emissionGradient);

        result->setVortexTorque(ps.getVortexTorqueMin(), ps.getVortexTorqueMax());
        result->setVortexRange(ps.getVortexRangeMin(), ps.getVortexRangeMax());
        result->setVortexCheckRange(ps.getVortexCheckRange());
        result->setTextureTiling(ps.getTextureColumns(), ps.getTextureRows());

        iaKeyFrameGraphVector2f startSizeGradient;
        ps.getStartSizeGradient(startSizeGradient);
        result->setStartSizeGradient(startSizeGradient);

        iaKeyFrameGraphf sizeScaleGradient;
        ps.getSizeScaleGradient(sizeScaleGradient);
        result->setSizeScaleGradient(sizeScaleGradient);

        iaKeyFrameGraphVector2f startAgeGradient;
        ps.getStartAgeGradient(startAgeGradient);
        result->setStartAgeGradient(startAgeGradient);

        iaKeyFrameGraphVector2f orientationRateGradient;
        ps.getStartOrientationRateGradient(orientationRateGradient);
        result->setStartOrientationRateGradient(orientationRateGradient);

        iaKeyFrameGraphVector2f orientationGradient;
        ps.getStartOrientationGradient(orientationGradient);
        result->setStartOrientationGradient(orientationGradient);

        iaKeyFrameGraphVector2f liftGradient;
        ps.getStartLiftGradient(liftGradient);
        result->setStartLiftGradient(liftGradient);

        iaKeyFrameGraphVector2f velocityGradient;
        ps.getStartVelocityGradient(velocityGradient);
        result->setStartVelocityGradient(velocityGradient);

        result->setVortexToParticleRate(ps.getVortexToParticleRate());
        result->setVorticityConfinement(ps.getVorticityConfinement());
        result->setAirDrag(ps.getAirDrag());
        result->setPeriodTime(ps.getPeriodTime());
        result->setVelocityOriented(ps.getVelocityOriented());

        if (component->getMaterial() != nullptr)
        {
            uint32 materialChunkID = getMaterialChunkID(component->getMaterial()->getID());
            result->setMaterialChunkID(materialChunkID);
        }

        return result;
    }

    OMPF::ompfMeshChunk *iModelDataIOOMPF::createMeshChunk(const iMeshPtr &mesh, const iMaterialPtr &material)
    {
        if (mesh == nullptr || !mesh->hasRawData())
        {
            con_err("no mesh data to export");
            return nullptr;
        }

        OMPF::ompfMeshChunk *result = _ompf->createMeshChunk();

        void *indexData;
        uint32 indexDataSize;
        void *vertexData;
        uint32 vertexDataSize;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);

        result->setNormalsPerVertex(mesh->hasNormals() ? 1 : 0);
        result->setColorsPerVertex(mesh->hasColors() ? 1 : 0);
        result->setTexCoordPerVertex(mesh->getTextureCoordinatesCount());
        result->setVertexCount(mesh->getVertexCount());
        result->setIndexCount(mesh->getIndexCount());
        result->setVertexData(reinterpret_cast<char *>(vertexData), vertexDataSize);
        result->setIndexData(reinterpret_cast<char *>(indexData), indexDataSize);

        if (material != nullptr)
        {
            uint32 materialChunkID = getMaterialChunkID(material->getID());
            result->setMaterialChunkID(materialChunkID);
        }

        return result;
    }

    OMPF::ompfMaterialReferenceChunk *iModelDataIOOMPF::createMaterialReferenceChunk(iMaterialPtr material)
    {
        OMPF::ompfMaterialReferenceChunk *result = _ompf->createMaterialReferenceChunk();
        result->setReference(material->getID().toString());
        return result;
    }

    uint32 iModelDataIOOMPF::getMaterialChunkID(const iMaterialID &materialID)
    {
        iMaterialPtr material = iResourceManager::getInstance().getResource<iMaterial>(materialID);
        if (material == nullptr)
        {
            con_err("material id "" << materialID << "" not found");
            return 0;
        }

        auto iter = _materialReferencesInUse.find(materialID);
        if (iter == _materialReferencesInUse.end())
        {
            _materialReferencesInUse[materialID] = createMaterialReferenceChunk(material);
        }

        return _materialReferencesInUse[materialID]->getID();
    }

    iEntityPtr iModelDataIOOMPF::getEntityByChunkID(uint32 chunkID)
    {
        if (chunkID == 0)
        {
            return nullptr;
        }

        auto iter = _chunkToEntity.find(chunkID);
        if (iter != _chunkToEntity.end())
        {
            return iter->second;
        }

        return nullptr;
    }

    uint32 iModelDataIOOMPF::getChunkIDByEntityID(const iEntityID &entityID)
    {
        if (!entityID.isValid())
        {
            return 0;
        }

        auto iter = _entityToChunk.find(entityID);
        if (iter != _entityToChunk.end())
        {
            return iter->second;
        }

        return 0;
    }

    iMaterialID iModelDataIOOMPF::getMaterialID(uint32 materialChunkID)
    {
        iMaterialID result;

        if (materialChunkID != 0)
        {
            auto iter = _materialMapping.find(materialChunkID);
            if (iter != _materialMapping.end())
            {
                result = iter->second;
            }
            else
            {
                con_err("material chunk with ID " << materialChunkID << " not found");
            }
        }

        return result;
    }

    void iModelDataIOOMPF::clearMaterials()
    {
        _materialReferencesInUse.clear();
    }

} // namespace igor
