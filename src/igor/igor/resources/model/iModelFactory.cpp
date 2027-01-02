// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/iModelFactory.h>

#include <igor/resources/model/loader/iModelDataIOOMPF.h>
#include <igor/resources/model/loader/iModelDataIOOBJ.h>
#include <igor/resources/iResourceManager.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iMeshRenderComponent.h>

#include <iaux/system/iaFile.h>

#include <sstream>

namespace igor
{
    iModelFactory::iModelFactory()
        : iFactory(IGOR_RESOURCE_MODEL, IGOR_SUPPORTED_MODEL_EXTENSIONS)
    {
    }

    class iModelDeleter
    {
    public:
        void operator()(iModel *p) { delete p; }
    };

    static iaMutex s_mutex;

    static std::map<iaString, iCreateModelDataIOInstance> s_modelDataIOInstances =
        {
            {iaString("ompf"), &iModelDataIOOMPF::createInstance},
            {iaString("obj"), &iModelDataIOOBJ::createInstance}};

    iResourcePtr iModelFactory::createResource(const iParameters &parameters)
    {
        return iResourcePtr(new iModel(parameters), iModelDeleter());
    }

    namespace
    {
        void collectModelMeshes(iEntityPtr entity, std::vector<iMeshPtr> &meshes)
        {
            if (entity == nullptr)
            {
                return;
            }

            auto *meshRender = entity->getComponent<iMeshRenderComponent>();
            if (meshRender != nullptr)
            {
                for (const auto &ref : meshRender->getMeshReferences())
                {
                    meshes.push_back(ref._mesh);
                }
            }

            for (auto child : entity->getChildren())
            {
                collectModelMeshes(child, meshes);
            }
        }

        std::vector<iMeshPtr> collectSceneMeshes(const iEntitySceneID &sceneID)
        {
            std::vector<iMeshPtr> meshes;
            iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(sceneID);
            if (scene != nullptr)
            {
                collectModelMeshes(scene->getRootEntity(), meshes);
            }
            return meshes;
        }
    }

    bool iModelFactory::loadResource(iResourcePtr resource)
    {
        iParameters parameters = resource->getParameters();
        iaString formatIdentifier = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SUB_TYPE, "");

        if (formatIdentifier.isEmpty())
        {
            iaString filepath = iResourceManager::getInstance().getFilename(resource->getID());
            if (filepath.isEmpty())
            {
                filepath = resource->getSource();
            }

            if (filepath.isEmpty())
            {
                con_err("not a valid source path "" << filepath << "" for ID " << resource->getID());
                return false;
            }

            const iaString fullFilepath = iResourceManager::getInstance().resolveResourcePath(resource->getID(), filepath);
            parameters.setParameter(IGOR_RESOURCE_PARAM_SOURCE, fullFilepath);

            iaFile file(fullFilepath);
            formatIdentifier = file.getExtension();
        }

        if (formatIdentifier.isEmpty())
        {
            con_err("unknown format");
            return false;
        }

        auto modelDataIO = getModelDataIO(formatIdentifier);
        if (modelDataIO == nullptr)
        {
            con_err("can't find loader for "" << formatIdentifier << """);
            return false;
        }

        iEntitySceneID sceneID = modelDataIO->importData(parameters);
        if (!sceneID.isValid())
        {
            con_err("failed to load model "" << parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "") << """);
            return false;
        }

        iModelPtr model = std::dynamic_pointer_cast<iModel>(resource);
        model->setSceneID(sceneID);

        const auto meshes = collectSceneMeshes(sceneID);
        const size_t meshCount = meshes.size();
        for (size_t i = 0; i < meshCount; ++i)
        {
            if (meshes[i] != nullptr && !meshes[i]->_restoreRawData)
            {
                meshes[i]->_restoreRawData = [parameters, formatIdentifier, i, meshCount](iMesh &mesh)
                {
                    return iModelFactory::restoreMeshData(mesh, parameters, formatIdentifier, i, meshCount);
                };
            }
        }

        return true;
    }

    bool iModelFactory::restoreMeshData(iMesh &mesh, const iParameters &parameters, const iaString &formatIdentifier, size_t meshIndex, size_t meshCount)
    {
        if (!iEntitySystemModule::isInstantiated() || !iResourceManager::isInstantiated())
        {
            return false;
        }

        auto modelDataIO = getModelDataIO(formatIdentifier);
        if (modelDataIO == nullptr)
        {
            con_err("can't restore mesh data, unknown loader " << formatIdentifier);
            return false;
        }

        iParameters reloadParameters = parameters;
        reloadParameters.setParameter(IGOR_RESOURCE_PARAM_KEEP_MESH, true);

        iEntitySceneID sceneID = modelDataIO->importData(reloadParameters);
        if (!sceneID.isValid())
        {
            con_err("can't restore mesh data from " << parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, ""));
            return false;
        }

        bool restored = false;
        const auto meshes = collectSceneMeshes(sceneID);
        if (meshes.size() == meshCount && meshIndex < meshes.size() && meshes[meshIndex] != nullptr && meshes[meshIndex]->hasRawData())
        {
            const iMeshPtr &source = meshes[meshIndex];
            if (source->_indexDataSize == mesh._indexDataSize &&
                source->_vertexDataSize == mesh._vertexDataSize &&
                source->getIndexCount() == mesh.getIndexCount() &&
                source->getLayout().getStride() == mesh.getLayout().getStride())
            {
                delete[] mesh._indexData;
                delete[] mesh._vertexData;
                mesh._indexData = source->_indexData;
                mesh._vertexData = source->_vertexData;
                source->_indexData = nullptr;
                source->_vertexData = nullptr;
                restored = true;
            }
        }

        if (!restored)
        {
            con_err("can't restore mesh data, model changed: " << parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, ""));
        }

        iEntitySystemModule::getInstance().destroyScene(sceneID);
        return restored;
    }

    void iModelFactory::unloadResource(iResourcePtr resource)
    {
        iModelPtr model = std::dynamic_pointer_cast<iModel>(resource);
        if (model != nullptr && model->getSceneID().isValid())
        {
            iEntitySystemModule::getInstance().destroyScene(model->getSceneID());
        }
    }

    iaString iModelFactory::getHashData(const iParameters &parameters) const
    {
        iaString hashData;

        hashData += parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SUB_TYPE, "");
        hashData += iaString::toString(parameters.getParameterValue<bool>(IGOR_RESOURCE_PARAM_JOIN_VERTICES, true));
        hashData += iaString::toString(parameters.getParameterValue<bool>(IGOR_RESOURCE_PARAM_KEEP_MESH, false));

        return hashData;
    }

    void iModelFactory::registerModelDataIO(const iaString &identifier, iCreateModelDataIOInstance functionPointer)
    {
        s_mutex.lock();

        auto iter = s_modelDataIOInstances.find(identifier);
        if (iter == s_modelDataIOInstances.end())
        {
            s_modelDataIOInstances[identifier] = functionPointer;
        }
        else
        {
            con_err("model data io with identifier "" << identifier << "" already registered");
        }

        s_mutex.unlock();
    }

    void iModelFactory::unregisterModelDataIO(const iaString &identifier)
    {
        s_mutex.lock();

        auto iter = s_modelDataIOInstances.find(identifier);
        if (iter != s_modelDataIOInstances.end())
        {
            s_modelDataIOInstances.erase(iter);
        }
        else
        {
            con_err("model data io with identifier "" << identifier << "" not registered");
        }

        s_mutex.unlock();
    }

    std::unique_ptr<iModelDataIO> iModelFactory::getModelDataIO(const iaString &identifier)
    {
        iModelDataIO *result = nullptr;

        s_mutex.lock();
        auto iter = s_modelDataIOInstances.find(identifier);
        if (iter != s_modelDataIOInstances.end())
        {
            result = iter->second();
        }
        s_mutex.unlock();

        return std::unique_ptr<iModelDataIO>(result);
    }

    void iModelFactory::exportToFile(const iaString &filename, iEntityPtr entity, iSaveMode saveMode, const iaString &formatIdentifier)
    {
        iaString format = formatIdentifier;
        if (format.isEmpty())
        {
            iaFile file(filename);
            format = file.getExtension();
        }

        auto modelDataIO = getModelDataIO(format);
        if (modelDataIO != nullptr)
        {
            modelDataIO->exportData(filename, entity, saveMode);
        }
        else
        {
            con_err("unknown format "" << format << """);
        }
    }

}; // namespace igor
