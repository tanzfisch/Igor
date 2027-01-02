// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/iResourceManager.h>
#include <igor/resources/shader/iShaderUtils.h>

#include <igor/resources/sound/iSoundFactory.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/resources/animation/iAnimationFactory.h>
#include <igor/resources/sprite/iSpriteFactory.h>
#include <igor/resources/script/iScriptFactory.h>
#include <igor/resources/model/iModelFactory.h>
#include <igor/resources/shader/iShaderFactory.h>
#include <igor/resources/material/iMaterialFactory.h>
#include <igor/resources/prefab/iPrefabFactory.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/iEntityScene.h>
#include <igor/resources/config/iConfig.h>
#include <igor/threading/iTaskManager.h>
#include <igor/resources/iResourceDictionary.h>

#include <iaux/system/iaFile.h>
#include <iaux/system/iaConsole.h>
using namespace iaux;

#include <iomanip>
#include <filesystem>

namespace igor
{
    static const iaString s_igorResourceDictionaryPath = "igor_resource_dictionary.json";

    static bool matchingFilename(iFactoryPtr factory, const iaString &filename)
    {
        iaFile file(filename);
        const iaString &fileExtension = file.getExtension();

        for (const auto &extension : factory->getSupportedExtensions())
        {
            if (fileExtension == extension)
            {
                return true;
            }
        }

        return false;
    }

    iResourceManager::iResourceManager()
    {
        configure();

        registerFactory(iFactoryPtr(new iTextureFactory()));
        registerFactory(iFactoryPtr(new iPrefabFactory()));
        registerFactory(iFactoryPtr(new iModelFactory()));
        registerFactory(iFactoryPtr(new iSpriteFactory()));
        registerFactory(iFactoryPtr(new iScriptFactory()));
        registerFactory(iFactoryPtr(new iAnimationFactory()));
        registerFactory(iFactoryPtr(new iMaterialFactory()));
        registerFactory(iFactoryPtr(new iShaderFactory()));
        registerFactory(iFactoryPtr(new iSoundFactory()));

        // read igor internal resource dictionary
        loadEngineResourceDictionary();
    }

    iResourceManager::~iResourceManager()
    {
        iShaderUtils::clearMaterialPreviews();

        // first remove all resources that where not loaded until now
        _mutex.lock();
        _loadingQueue.clear();

        auto iter = _resources.begin();
        while (iter != _resources.end())
        {
            if (!(*iter).second->isValid())
            {
                if ((*iter).second.use_count() == 1)
                {
                    iter = _resources.erase(iter);
                    continue;
                }
            }

            iter++;
        }
        _mutex.unlock();

        // run flush twice so resources which hold on to other resources release them too (ie sprites holding on to textures)
        flush(iResourceCacheMode::Keep);
        flush(iResourceCacheMode::Keep);

        _mutex.lock();
        // now check if it was actually released
        if (!_resources.empty())
        {
            con_warn("Possible memory leak. Not all resources were released.");

            con_endl("Unreleased resources [" << _resources.size() << "]:");
            for (auto resource : _resources)
            {
                con_endl(resource.second->getInfo() << " " << resource.second->getType() << " ref:" << resource.second.use_count());
            }
        }

        _resources.clear();
        _mutex.unlock();

        _factories.clear();
    }

    bool iResourceManager::reloadResource(const iResourceID &resourceID)
    {
        iResourcePtr resource = getResource(resourceID);
        if (resource == nullptr)
        {
            return false;
        }

        iFactoryPtr factory = getFactory(resource->getParameters());
        if (factory == nullptr)
        {
            con_err("no factory found for given resource " << resource->getInfo());
            return false;
        }

        if (resource->getType() == IGOR_RESOURCE_PREFAB)
        {
            iPrefabPtr prefab = std::dynamic_pointer_cast<iPrefab>(resource);
            iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
            if (scene != nullptr)
            {
                scene->clear();
            }
        }

        return factory->loadResource(resource);
    }

    bool iResourceManager::saveResource(iResourceID resourceID, const iaString &filename)
    {
        return saveResource(getResource(resourceID), filename);
    }

    bool iResourceManager::saveResource(iResourcePtr resource, const iaString &filename)
    {
        if (resource != nullptr && isEngineResource(resource->getID()))
        {
            con_err("can't save read-only engine resource " << resource->getInfo());
            return false;
        }

        if (!resource->isValid())
        {
            con_err("can't save invalid resource " << resource->getInfo());
            return false;
        }

        iaString target = filename;
        if (target.isEmpty())
        {
            target = getFilename(resource->getID());
            if (target.isEmpty())
            {
                target = resource->getSource();
            }
        }
        if (!target.isEmpty() && isInEngineDataFolder(resolvePath(target)))
        {
            con_err("can't save resource into read-only engine data folder " << target);
            return false;
        }

        iFactoryPtr factory = getFactory(resource->getParameters());
        if (factory == nullptr)
        {
            con_err("no factory found for given resource " << resource->getInfo());
            return false;
        }

        if (!target.isEmpty())
        {
            const std::filesystem::path parent = std::filesystem::path(resolvePath(target).getData()).parent_path();
            if (!parent.empty())
            {
                std::error_code error;
                std::filesystem::create_directories(parent, error);
                if (error)
                {
                    con_err("can't create directory " << parent.string().c_str() << ": " << error.message().c_str());
                    return false;
                }
            }
        }

        bool result = factory->saveResource(resource, filename);

        if(!filename.isEmpty() && resource->getSource() == "")
        {
            resource->setSource(filename);
        }

        if (result)
        {
            con_info("saved " << resource->getType() << " " << resource->getInfo());
        }

        return result;
    }

    const iaString iResourceManager::getType(const iResourceID &resourceID) const
    {
        return getType(_resourceDictionary.getFilename(resourceID));
    }

    const iaString iResourceManager::getType(const iaString &filename) const
    {
        if (filename.isEmpty())
        {
            return iaString();
        }

        for (auto factory : _factories)
        {
            if (matchingFilename(factory.second, filename))
            {
                return factory.second->getType();
            }
        }

        return iaString();
    }

    void iResourceManager::loadResourceDictionary(const iaString &filename)
    {
        clearResourceDictionary();

        // now load app specifics
        _resourceDictionary.read(resolvePath(filename));
    }

    void iResourceManager::saveResourceDictionary(const iaString &filename)
    {
        const iaString resolved = resolvePath(filename);
        if (isInEngineDataFolder(resolved))
        {
            con_err("can't write resource dictionary into read-only engine data folder " << resolved);
            return;
        }
        _resourceDictionary.write(resolved);
    }

    void iResourceManager::loadEngineResourceDictionary()
    {
        const iaString dictionary = resolvePath(s_igorResourceDictionaryPath);
        _engineDataFolder = "";
        if (!dictionary.isEmpty() && iaPath::isFile(dictionary))
        {
            _engineDataFolder = iaPath::getParentPath(iaPath::fixPath(dictionary));
        }
        _resourceDictionary.read(dictionary);
    }

    const iaString &iResourceManager::getEngineDataFolder() const
    {
        return _engineDataFolder;
    }

    std::vector<iResourceID> iResourceManager::getEngineResourceIDs() const
    {
        return _resourceDictionary.getInternalResourceIDs();
    }

    bool iResourceManager::isEngineResource(const iResourceID &resourceID) const
    {
        return _resourceDictionary.isInternal(resourceID);
    }

    iResourceID iResourceManager::getEngineResourceID(const iaString &filename) const
    {
        return _resourceDictionary.getInternalResource(filename);
    }

    bool iResourceManager::isInEngineDataFolder(const iaString &path) const
    {
        if (_engineDataFolder.isEmpty() || path.isEmpty())
        {
            return false;
        }

        std::error_code error;
        const std::filesystem::path base = std::filesystem::weakly_canonical(std::filesystem::path(_engineDataFolder.getData()), error);
        if (error)
        {
            return false;
        }
        const std::filesystem::path target = std::filesystem::weakly_canonical(std::filesystem::path(iaPath::fixPath(path).getData()), error);
        if (error)
        {
            return false;
        }

        auto targetIter = target.begin();
        for (const auto &part : base)
        {
            if (part.empty())
            {
                continue;
            }
            if (targetIter == target.end() || *targetIter != part)
            {
                return false;
            }
            ++targetIter;
        }
        return true;
    }

    const iaString iResourceManager::resolveResourcePath(const iResourceID &resourceID, const iaString &filepath)
    {
        if (!_engineDataFolder.isEmpty() && isEngineResource(resourceID))
        {
            const iaString enginePath = iaPath::fixPath(_engineDataFolder + IGOR_PATHSEPARATOR + _resourceDictionary.getFilename(resourceID));
            if (iaPath::exists(enginePath))
            {
                return enginePath;
            }
        }
        return resolvePath(filepath);
    }

    iaString iResourceManager::serializeResourceDictionary()
    {
        return _resourceDictionary.serialize();
    }

    std::vector<iResourceID> iResourceManager::getDictionaryResourceIDs() const
    {
        return _resourceDictionary.getResourceIDs();
    }

    void iResourceManager::clearResourceDictionary()
    {
        // make sure igor resources are always in the dictionary
        _resourceDictionary.clear();
        con_info("cleared resource dictionary");
        loadEngineResourceDictionary();
    }

    void iResourceManager::configure()
    {
        if (iConfig::getInstance().hasValue("igor.loadMode"))
        {
            const iaString loadMode = iConfig::getInstance().getValue("igor.loadMode");

            if (loadMode == "Sync")
            {
                setLoadMode(iResourceManagerLoadMode::Synchronized);
            }
        }

        if (iConfig::getInstance().hasValue("igor.searchPaths"))
        {
            const std::vector<iaString> searchPaths = iConfig::getInstance().getValueAsArray("igor.searchPaths");

            for (const auto &path : searchPaths)
            {
                addSearchPath(path);
            }
        }
    }

    template <typename ParameterType>
    void writeParam(const iParameters &parameters, const iaString &key, std::wofstream &stream)
    {
        if (parameters.hasParameter(key))
        {
            stream << "\t\t\t\t<Parameter key=\"" << key << "\" value=\"";
            stream << parameters.getParameterValue<ParameterType>(key) << "\"/>\n";
        }
    }

    void iResourceManager::registerFactory(iFactoryPtr factory)
    {
        auto iter = _factories.find(factory->getType());
        if (iter != _factories.end())
        {
            con_warn("factory \"" << factory->getType() << "\" already registered");
            return;
        }

        _factories[factory->getType()] = factory;
        factory->init();
    }

    void iResourceManager::unregisterFactory(iFactoryPtr factory)
    {
        auto iter = _factories.find(factory->getType());
        if (iter == _factories.end())
        {
            con_warn("factory \"" << factory->getType() << "\" is not registered");
            return;
        }

        factory->deinit();
        _factories.erase(iter);
    }

    static bool matchingType(iFactoryPtr factory, const iParameters &parameters)
    {
        if (parameters.getParameterValue<iaString>("type") == factory->getType())
        {
            return true;
        }

        if (matchingFilename(factory, parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE)) ||
            matchingFilename(factory, parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_ALIAS)))
        {
            return true;
        }

        return false;
    }

    iFactoryPtr iResourceManager::getFactory(const iParameters &parameters)
    {
        const iaString type = parameters.getParameterValue<iaString>("type", "");

        if (type.isEmpty())
        {
            con_err("empty type parameter");
            return nullptr;
        }

        auto iter = _factories.find(type);
        if (iter == _factories.end())
        {
            con_err("No factory registered for given type \"" << type << "\"");
            return nullptr;
        }

        if (!matchingType(iter->second, parameters))
        {
            con_err("Factory incompatible with given parameters");
            return nullptr;
        }

        return iter->second;
    }

    iResourcePtr iResourceManager::getResource(const iParameters &parameters)
    {
        iFactoryPtr factory = getFactory(parameters);
        if (factory == nullptr)
        {
            return nullptr;
        }

        const iResourceID id = parameters.getParameterValue<iResourceID>(IGOR_RESOURCE_PARAM_ID, IGOR_INVALID_ID);

        return getResource(id);
    }

    const iResourceID iResourceManager::getResourceID(const iaString &aliasOrFilename) const
    {
        return _resourceDictionary.getResource(aliasOrFilename);
    }

    iResourcePtr iResourceManager::getResource(const iResourceID &id)
    {
        iResourcePtr result;

        _mutex.lock();
        auto resourceIter = _resources.find(id);
        if (resourceIter != _resources.end())
        {
            result = resourceIter->second;

            con_trace("cache hit " << result->getType() << " " << result->getInfo());
        }
        _mutex.unlock();

        return result;
    }

    iResourcePtr iResourceManager::createResource(iFactoryPtr factory, const iParameters &parameters)
    {
        iResourcePtr result = factory->createResource(parameters);

        con_assert(result != nullptr, "failed to create resource");
        con_trace("created resource " << result->getType() << " " << result->getInfo());
        return result;
    }

    iResourcePtr iResourceManager::requestResource(const iParameters &parameters)
    {
        if (_loadMode == iResourceManagerLoadMode::Synchronized)
        {
            return loadResource(parameters);
        }

        iResourcePtr result;
        iFactoryPtr factory = getFactory(parameters);

        if (factory == nullptr)
        {
            return result;
        }

        iResourceID id;
        if (!iResource::extractID(parameters, id))
        {
            const iaString id = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_ID, "");
            const iaString alias = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_ALIAS, "");
            const iaString filename = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "");
            con_err("can't get resource for id:\"" << id << "\" alias:\"" << alias << "\" filename:\"" << filename << "\"");
            return nullptr;
        }

        _mutex.lock();
        auto resourceIter = _resources.find(id);
        if (resourceIter != _resources.end())
        {
            result = resourceIter->second;

            con_trace("cache hit " << result->getType() << " " << result->getInfo());
        }
        else
        {
            result = createResource(factory, parameters);
            _resources[result->getID()] = result;
            _loadingQueue.push_back(result);
        }

        const iResourceCacheMode currentCacheMode = result->_parameters.getParameterValue<iResourceCacheMode>(IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free);
        const iResourceCacheMode cacheMode = parameters.getParameterValue<iResourceCacheMode>(IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free);

        if (currentCacheMode < cacheMode)
        {
            result->_parameters.setParameter(IGOR_RESOURCE_PARAM_CACHE_MODE, cacheMode);
        }
        _mutex.unlock();

        return result;
    }

    iResourcePtr iResourceManager::createResource(const iParameters &parameters)
    {
        iFactoryPtr factory = getFactory(parameters);
        if (factory == nullptr)
        {
            return nullptr;
        }

        // ignoring other parameters and just create an empty resource (of what ever the factory decides this will be)
        iResourcePtr result = factory->createResource();
        if (result == nullptr)
        {
            return nullptr;
        }

        const iResourceCacheMode requestedCacheMode = parameters.getParameterValue<iResourceCacheMode>(IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Cache);
        if (requestedCacheMode > iResourceCacheMode::DontCache)
        {
            _resources[result->getID()] = result;
        }

        result->setProcessed(true);
        result->setValid(true);
        _resourceProcessedEvent(result->getID());

        return result;
    }

    iResourcePtr iResourceManager::loadResource(const iParameters &parameters)
    {
        iFactoryPtr factory = getFactory(parameters);
        if (factory == nullptr)
        {
            return nullptr;
        }

        iResourceID id;
         if (!iResource::extractID(parameters, id))
        {
            const iaString id = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_ID, "");
            const iaString alias = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_ALIAS, "");
            const iaString source = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE, "");
            con_err("can't get resource for id:\"" << id << "\" alias:\"" << alias << "\" source:\"" << source << "\"");
            return nullptr;
        }

        const iResourceCacheMode requestedCacheMode = parameters.getParameterValue<iResourceCacheMode>(IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free);
        bool loadNow = false;
        iResourcePtr result;

        _mutex.lock();
        auto resourceIter = _resources.find(id);
        if (resourceIter != _resources.end())
        {
            result = resourceIter->second;

            // remove from load queue because we will load it right away
            auto iter = std::find(_loadingQueue.begin(), _loadingQueue.end(), result);
            if (iter != _loadingQueue.end())
            {
                _loadingQueue.erase(iter);
                loadNow = true;
            }
            else
            {
                con_trace("cache hit " << result->getType() << " " << result->getInfo());

                const iaString type = parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_TYPE, "");
                if(result->getType() != type)
                {
                    con_err("resource id collision " << result->getID() << " " << type << " vs " << result->getType());
                }
            }
        }
        else
        {
            result = createResource(factory, parameters);
            if (requestedCacheMode > iResourceCacheMode::DontCache)
            {
                _resources[result->getID()] = result;
            }
            loadNow = true;
        }
        _mutex.unlock();

        if (loadNow)
        {
            bool valid = factory->loadResource(result);

            if (valid &&
                result->getSource().isEmpty())
            {
                result->setSource(iResourceManager::getInstance().getFilename(result->getID()));
            }

            result->setProcessed(true);
            result->setValid(valid);
            
            _resourceProcessedEvent(result->getID());
        }

        const iResourceCacheMode currentCacheMode = result->_parameters.getParameterValue<iResourceCacheMode>(IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::Free);
        if (currentCacheMode < requestedCacheMode)
        {
            result->_parameters.setParameter(IGOR_RESOURCE_PARAM_CACHE_MODE, requestedCacheMode);
        }

        if (loadNow &&
            !result->isQuiet() &&
            result->isValid())
        {
            con_info("loaded " << result->getType() << " " << result->getInfo());
        }

        return result;
    }

    void iResourceManager::flush(iResourceCacheMode cacheModeLevel)
    {
        std::vector<iResourcePtr> toUnload;

        _mutex.lock();
        auto iter = _resources.begin();

        while (iter != _resources.end())
        {
            iResourcePtr resource = iter->second;

            if (resource.use_count() == 2 &&
                resource->getCacheMode() <= cacheModeLevel)
            {
                toUnload.push_back(resource);
                iter = _resources.erase(iter);

                // remove from loading queue as well
                auto iterLoad = std::find(_loadingQueue.begin(), _loadingQueue.end(), resource);
                if (iterLoad != _loadingQueue.end())
                {
                    _loadingQueue.erase(iterLoad);
                }
                continue;
            }

            iter++;
        }
        _mutex.unlock();

        // telling the factories about it
        for (auto resource : toUnload)
        {
            iFactoryPtr factory;
            if ((factory = getFactory(resource->getParameters())) != nullptr)
            {
                factory->unloadResource(resource);
                if (!resource->isQuiet())
                {
                    con_debug("released " << resource->getType() << " " << resource->getInfo());
                }
            }
        }

        _mutex.lock();
        std::deque<iResourcePtr> toLoad = std::move(_loadingQueue);
        _mutex.unlock();

        for (auto resource : toLoad)
        {
            if (_interruptLoading)
            {
                break;
            }

            // should never fail
            iFactoryPtr factory = getFactory(resource->getParameters());

            bool valid = factory->loadResource(resource);

            if (valid &&
                resource->getSource().isEmpty())
            {
                resource->setSource(iResourceManager::getInstance().getFilename(resource->getID()));
            }

            resource->setProcessed(true);
            resource->setValid(valid);
            _resourceProcessedEvent(resource->getID());
        }

        _interruptLoading = false;
    }

    void iResourceManager::interruptFlush()
    {
        _interruptLoading = true;
    }

    void iResourceManager::addSearchPath(const iaString &searchPath)
    {
        _mutex.lock();
        auto iter = std::find(_searchPaths.begin(), _searchPaths.end(), searchPath);
        if (iter == _searchPaths.end())
        {
            _searchPaths.insert(_searchPaths.begin(), searchPath);
        }
        _mutex.unlock();
    }

    void iResourceManager::removeSearchPath(const iaString &searchPath)
    {
        _mutex.lock();
        auto iter = std::find(_searchPaths.begin(), _searchPaths.end(), searchPath);
        if (iter != _searchPaths.end())
        {
            _searchPaths.erase(iter);
        }
        _mutex.unlock();
    }

    void iResourceManager::clearSearchPaths()
    {
        _mutex.lock();
        _searchPaths.clear();
        _mutex.unlock();
    }

    const iaString iResourceManager::getFilename(const iResourceID &id)
    {
        return _resourceDictionary.getFilename(id);
    }

    const iaString iResourceManager::getAlias(const iResourceID &id)
    {
        return _resourceDictionary.getAlias(id);
    }

    void iResourceManager::setAlias(const iResourceID &id, const iaString &alias)
    {
        if (isEngineResource(id))
        {
            con_warn("can't change alias of read-only engine resource " << id);
            return;
        }

        _resourceDictionary.setAlias(id, alias);
    }

    const iaString iResourceManager::resolvePath(const iaString &filepath)
    {
        if(filepath.isEmpty())
        {
            return "";
        }

        const iaPath checkDir(filepath);
        if (checkDir.exists())
        {
            return checkDir.getAbsolutePath();
        }

        iaPath checkFile(filepath);
        if (checkFile.exists())
        {
            return checkFile.getAbsolutePath();
        }

        const iaString currentDir = iaPath::getCurrentDirectory();

        _mutex.lock();
        const auto searchPaths = _searchPaths;
        _mutex.unlock();

        for (auto searchPath : searchPaths)
        {
            iaString path;
            const iaPath searchDir(searchPath);
            if (searchDir.exists())
            {
                path = iaPath::fixPath(searchPath + IGOR_PATHSEPARATOR + filepath);
            }
            else
            {
                // if it does not exists assume it's relative to current dir
                path = iaPath::fixPath(currentDir + IGOR_PATHSEPARATOR + searchPath + IGOR_PATHSEPARATOR + filepath);
            }

            iaPath file(path);
            if (file.exists())
            {
                return file.getAbsolutePath();
            }

            const iaPath dir(path);
            if (dir.exists())
            {
                return dir.getAbsolutePath();
            }
        }

        return filepath;
    }

    iaString iResourceManager::getRelativePath(const iaString &filename)
    {
        iaString result = filename;
        for (auto path : _searchPaths)
        {
            iaPath dir(path);

            std::vector<iaString> matches;
            iaString::searchRegex(filename, dir.getAbsolutePath(), matches);
            if (!matches.empty())
            {
                result = iaPath::getRelativePath(dir.getAbsolutePath(), filename);
                break;
            }
        }

        return result;
    }

    bool iResourceManager::fileExists(const iaString &filename)
    {
        if (iaPath::exists(filename))
        {
            return true;
        }

        bool result = false;
        _mutex.lock();

        for (auto path : _searchPaths)
        {
            iaPath composed(path + IGOR_PATHSEPARATOR + filename);
            if (composed.exists())
            {
                result = true;
            }
        }

        _mutex.unlock();

        return result;
    }

    void iResourceManager::setLoadMode(iResourceManagerLoadMode loadMode)
    {
        _loadMode = loadMode;

        con_info("Resource Manager Load Mode: " << loadMode);
    }

    iResourceManagerLoadMode iResourceManager::getLoadMode() const
    {
        return _loadMode;
    }

    std::wostream &operator<<(std::wostream &stream, iResourceManagerLoadMode mode)
    {
        const static std::wstring text[] = {
            L"Application",
            L"Synchronized"};

        stream << text[static_cast<int>(mode)];

        return stream;
    }

    std::wostream &operator<<(std::wostream &stream, iResourceCacheMode cacheMode)
    {
        const static std::wstring text[] = {
            L"DontCache",
            L"Free",
            L"Cache",
            L"Keep"};

        stream << text[static_cast<int>(cacheMode)];

        return stream;
    }

    void iResourceManager::getMaterials(std::vector<iShaderPtr> &materials)
    {
        materials.clear();

        // TODO this is way too slow. need to cache materials

        _mutex.lock();
        for (const auto &pair : _resources)
        {
            if (pair.second->getType() != IGOR_RESOURCE_SHADER)
            {
                continue;
            }

            materials.push_back(std::dynamic_pointer_cast<iShader>(pair.second));
        }
        _mutex.unlock();

        sort(materials.begin(), materials.end(),
             [](const iShaderPtr a, const iShaderPtr b) -> bool
             {
                 return a->getOrder() < b->getOrder();
             });
    }

    iParameters iResourceManager::buildParam(const iaString &type, const iaString &alias, iResourceCacheMode cacheMode)
    {
        iParameters param({{IGOR_RESOURCE_PARAM_TYPE, type},
                           {IGOR_RESOURCE_PARAM_CACHE_MODE, cacheMode}});

        if (!alias.isEmpty())
        {
            param.setParameter(IGOR_RESOURCE_PARAM_ALIAS, alias);
        }

        const iaUUID id = _resourceDictionary.getResource(alias);
        if (id.isValid())
        {
            param.setParameter(IGOR_RESOURCE_PARAM_ID, id);
            return param;
        }

        if (iaUUID::isUUID(alias))
        {
            param.setParameter(IGOR_RESOURCE_PARAM_ID, iaUUID(alias));
            return param;
        }

        return param;
    }

    iParameters iResourceManager::buildParam(const iaString &type, const iResourceID &id, iResourceCacheMode cacheMode)
    {
        iParameters param({{IGOR_RESOURCE_PARAM_TYPE, type},
                           {IGOR_RESOURCE_PARAM_CACHE_MODE, cacheMode}});

        if (id.isValid())
        {
            param.setParameter(IGOR_RESOURCE_PARAM_ID, id);
            return param;
        }

        return param;
    }

    void iResourceManager::setFilenameInDictionary(const iResourceID &resourceID, const iaString &filename)
    {
        if (isEngineResource(resourceID))
        {
            con_warn("can't change filename of read-only engine resource " << resourceID);
            return;
        }

        const iaString previous = _resourceDictionary.getFilename(resourceID);
        if (previous.isEmpty())
        {
            return;
        }

        const iaString oldFilename = previous;
        const std::filesystem::path oldPath(oldFilename.getData());
        const std::filesystem::path newPath(filename.getData());
        _resourceDictionary.setFilename(resourceID, filename);

        auto resource = getResource(resourceID);
        if (resource != nullptr)
        {
            auto remap = [&](const iaString &source) -> iaString
            {
                if (source == oldFilename || source.isEmpty())
                {
                    return filename;
                }
                const std::filesystem::path sourcePath(source.getData());
                if (sourcePath.is_absolute() && !oldPath.is_absolute())
                {
                    const std::wstring fullText = sourcePath.wstring();
                    const std::wstring suffix = L"/" + oldPath.wstring();
                    if (fullText.size() >= suffix.size() &&
                        fullText.compare(fullText.size() - suffix.size(), suffix.size(), suffix) == 0)
                    {
                        return iaString((fullText.substr(0, fullText.size() - oldPath.wstring().size()) + newPath.wstring()).c_str());
                    }
                }
                return filename;
            };

            resource->setSource(remap(resource->getSource()));
            if (resource->_parameters.hasParameter(IGOR_RESOURCE_PARAM_SOURCE))
            {
                resource->_parameters.setParameter(IGOR_RESOURCE_PARAM_SOURCE,
                    remap(resource->_parameters.getParameterValue<iaString>(IGOR_RESOURCE_PARAM_SOURCE)));
            }
        }
    }

    void iResourceManager::removeFromDictionary(const iResourceID &resourceID)
    {
        if (isEngineResource(resourceID))
        {
            con_warn("can't remove read-only engine resource " << resourceID);
            return;
        }

        _resourceDictionary.removeResource(resourceID);

        auto resource = getResource(resourceID);
        if(resource != nullptr)
        {
            con_warn("resource removed form dictionary is still allocated " << resource->getInfo());
        }
    }

    void iResourceManager::addToDictionary(const iaString &filename, const iaString &alias, const iaUUID &uuid)
    {
        if (uuid.isValid() && isEngineResource(uuid))
        {
            con_warn("can't overwrite read-only engine resource " << uuid);
            return;
        }

        iaUUID id = uuid.isValid() ? uuid : iaUUID();
        _resourceDictionary.addResource(id, filename, alias, false);
    }

    iResourceProcessedEvent &iResourceManager::getResourceProcessedEvent()
    {
        return _resourceProcessedEvent;
    }

} // namespace igor