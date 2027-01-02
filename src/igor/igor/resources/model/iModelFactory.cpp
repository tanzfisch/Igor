// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/iModelFactory.h>

#include <igor/resources/model/loader/iModelDataIOOMPF.h>
#include <igor/resources/model/loader/iModelDataIOOBJ.h>
#include <igor/resources/iResourceManager.h>
#include <igor/entities/iEntitySystemModule.h>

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
        return true;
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
