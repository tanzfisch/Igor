// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/project/iProject.h>

#include <igor/utils/iJsonUtil.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iPrefabComponent.h>
#include <igor/entities/systems/iCameraSystem.h>
#include <igor/entities/systems/iPhysicsDebugRenderSystem.h>
#include <igor/entities/systems/iSkyBoxSystem.h>
#include <igor/entities/traversal/iEntityCopyTraverser.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/material/loader/iMaterialIO.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/shader/loader/iShaderIO.h>
#include <igor/resources/sprite/iSprite.h>
#include <igor/resources/sprite/loader/iSpriteIO.h>
#include <igor/resources/script/iScript.h>

#include <iaux/system/iaPath.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace igor
{


    static bool readFileText(const iaString &filename, iaString &text)
    {
        char temp[2048];
        filename.getData(temp, 2048);

        std::ifstream stream(temp, std::ios::binary);
        if (!stream.is_open())
        {
            return false;
        }

        std::stringstream buffer;
        buffer << stream.rdbuf();
        text = iaString(buffer.str().c_str());
        return true;
    }

    static iaString resolveSaveFilename(const iaString &projectFolder, const iResourceID &resourceID)
    {
        const iaString filename = iResourceManager::getInstance().getFilename(resourceID);
        const iaString resolved = iResourceManager::getInstance().resolvePath(filename);
        if (resolved == filename && !filename.isEmpty() && filename[0] != '/')
        {
            return iaPath::fixPath(projectFolder + IGOR_PATHSEPARATOR + filename);
        }
        if (iResourceManager::getInstance().isInEngineDataFolder(resolved) && !filename.isEmpty() && !iaPath::directoryIsAbsolute(filename))
        {
            return iaPath::fixPath(projectFolder + IGOR_PATHSEPARATOR + filename);
        }
        return resolved;
    }

    static bool writeFileText(const iaString &filename, const iaString &text)
    {
        char temp[2048];
        filename.getData(temp, 2048);

        std::ofstream stream(temp, std::ios::binary);
        if (!stream.is_open())
        {
            con_err("can't open to write \"" << temp << "\"");
            return false;
        }

        const int64 size = text.getUTF8Size();
        std::vector<char> buffer(size + 1);
        text.getUTF8(buffer.data(), size + 1);
        stream.write(buffer.data(), size);
        return true;
    }

    static iaString serializeScript(iScriptPtr script)
    {
        return iaString(script->getScript());
    }


    static iaString serializeSceneEntity(iEntityPtr prefabEntity)
    {
        auto prefabComp = prefabEntity->getComponent<iPrefabComponent>();
        iPrefabPtr prefab = prefabComp != nullptr ? prefabComp->getPrefab() : nullptr;
        iEntityScenePtr prefabScene = prefab != nullptr ? iEntitySystemModule::getInstance().getScene(prefab->getSceneID()) : nullptr;

        if (prefabComp != nullptr &&
            (prefabComp->getState() == iEntityComponentState::Unloaded ||
             prefabComp->getState() == iEntityComponentState::UnloadedInactive) &&
            prefabEntity->getChildren().empty() &&
            prefabEntity->getInactiveChildren().empty() &&
            prefab != nullptr && prefab->isValid() && prefabScene != nullptr)
        {
            return iPrefabIO::serializeScene(prefabScene);
        }

        iEntityScenePtr temp = iEntitySystemModule::getInstance().createScene(prefabScene != nullptr ? prefabScene->getName() : iaString(), iEntitySceneID::getInvalid(), false);
        if (prefabScene != nullptr)
        {
            if (prefabScene->hasOctree() && !temp->hasOctree())
            {
                const auto &octree = prefabScene->getOctree();
                temp->initializeOctree(octree.getVolume(), octree.getSplitThreshold(), octree.getMaxDepth());
            }
            if (prefabScene->hasQuadtree() && !temp->hasQuadtree())
            {
                const auto &quadtree = prefabScene->getQuadtree();
                temp->initializeQuadtree(quadtree.getArea(), quadtree.getSplitThreshold(), quadtree.getMaxDepth());
            }
        }

        iEntityCopyTraverser traverser(temp->getRootEntity(), true);
        for (const auto entity : prefabEntity->getChildren())
        {
            traverser.traverse(entity);
        }
        for (const auto entity : prefabEntity->getInactiveChildren())
        {
            traverser.traverse(entity);
        }

        iaString content = iPrefabIO::serializeScene(temp);
        if (prefabScene != nullptr)
        {
            iaString replaced;
            iaString::replaceRegex(content, temp->getID().toString(), prefabScene->getID().toString(), replaced);
            content = replaced;
        }
        iEntitySystemModule::getInstance().destroyScene(temp->getID());
        return content;
    }

    static const iaString s_defaultTemplate = "projects/default";
    static const iaString s_defaultProjectFilename = "project_config.project";
    static const iaString s_resourceDictionary = "resource_dictionary.json";

    void iProject::setLoadProjectRequestCallback(const iLoadProjectRequestCallback &callback)
    {
        _loadProjectRequestCallback = callback;
    }

    void iProject::approveNextLoad()
    {
        _loadProjectRequestApproved = true;
    }

    void iProject::load(const iaString &path, iMode mode)
    {
        if (isLoaded() &&
            !_loadProjectRequestApproved &&
            _loadProjectRequestCallback != nullptr &&
            isModified() &&
            _loadProjectRequestCallback(path, mode))
        {
            return;
        }
        _loadProjectRequestApproved = false;

        if (isLoaded())
        {
            unload();
        }

        if (iaPath::isDirectory(path))
        {
            _projectFolder = iaPath::fixPath(path);
            _projectFile = s_defaultProjectFilename;
        }
        else
        {
            iaPath projectFile(iaPath::fixPath(path));
            _projectFolder = projectFile.getParentPath();
            _projectFile = projectFile.getName();
        }

        load();

        _mode = mode;
        if (_mode == iMode::Edit)
        {
            _editScene = _activeScene;
        }
        else
        {
            _runtimeScene = _activeScene;
        }
    }

    iProject::iMode iProject::getMode() const
    {
        return _mode;
    }

    void iProject::setMode(iMode mode)
    {
        if (!isLoaded() ||
            _mode == mode)
        {
            return;
        }

        if (mode == iMode::Edit &&
            _editScene == nullptr)
        {
            con_err("edit mode is only available if it was selected during project load");
            return;
        }        

        _mode = mode;

        // right now this assumes that there will only ever be two states
        if (_mode == iMode::Runtime)
        {            
            if (_editScene != nullptr)
            {
                iEntitySystemModule::getInstance().deactivateScene(_editScene);
            }

            _runtimeScene = iEntitySystemModule::getInstance().createScene("runtime");

            iEntityCopyTraverser copyTraverser(_runtimeScene);

            const auto &children = _editScene->getRootEntity()->getChildren();
            const auto &inactiveChildren = _editScene->getRootEntity()->getInactiveChildren();

            for (const auto &child : children)
            {
                copyTraverser.traverse(child);
            }
            for (const auto &child : inactiveChildren)
            {
                copyTraverser.traverse(child);
            }

            _activeScene = _runtimeScene;
        }
        else
        {
            if (_runtimeScene != nullptr)
            {
                iEntitySystemModule::getInstance().destroyScene(_runtimeScene->getID());
                _runtimeScene = nullptr;
            }

            _activeScene = _editScene;
        }

        iEntitySystemModule::getInstance().activateScene(_activeScene);

        _projectReloadedEvent();
    }

    void iProject::create(const iaString &path)
    {
        if (!iaPath::exists(path))
        {
            iaPath::makeDirectory(path);
        }

        if (!iaPath::isEmpty(path))
        {
            con_err("can't create project in folder that is not empty \"" << path << "\"");
            return;
        }

        _projectFolder = path;
        _projectFile = s_defaultProjectFilename;

        iaString templatePath = iResourceManager::getInstance().resolvePath(s_defaultTemplate);
        iaPath srcDir(templatePath);

        std::filesystem::path srcPath(srcDir.getAbsolutePath().getData());
        std::filesystem::path dstPath(path.getData());
        std::filesystem::copy(srcPath, dstPath, std::filesystem::copy_options::recursive);

        con_info("created project in \"" << path << "\"");

        load();

        _mode = iMode::Edit;
        _editScene = _activeScene;        
    }

    void iProject::load()
    {
        if (_isLoaded)
        {
            return;
        }

        const iaString projectFile = getProjectFilepath();
        const iaString filenameDictionary = s_resourceDictionary;
        iResourceManager::getInstance().addSearchPath(_projectFolder);
        iResourceManager::getInstance().loadResourceDictionary(filenameDictionary);

        _sceneAddedEvent.block();
        bool success = read(projectFile);
        _sceneAddedEvent.unblock();

        if (!success)
        {
            con_err("failed to load project from \"" << _projectFolder << "\"");
            return;
        }

        _isLoaded = true;
        con_info("loaded project \"" << getName() << "\"");

        if (_resourceProcessedListener == 0)
        {
            iResourceManager::getInstance().getResourceProcessedEvent().add(iResourceProcessedDelegate(this, &iProject::onResourceProcessed));
            _resourceProcessedListener = 1;
        }

        captureSavedState();

        _projectLoadedEvent(projectFile);
    }

    void iProject::unload()
    {
        if (!_isLoaded)
        {
            return;
        }

        for (const auto &sceneID : _scenes)
        {
            iEntitySystemModule::getInstance().destroyScene(sceneID);
        }
        _scenes.clear();

        if (_activeScene != nullptr)
        {
            iEntitySystemModule::getInstance().destroyScene(_activeScene->getID());
            _activeScene = nullptr;
        }

        iResourceManager::getInstance().removeSearchPath(_projectFolder);
        iResourceManager::getInstance().clearResourceDictionary();

        _projectFolder = "";
        _projectName = "";

        _isLoaded = false;
        _projectUnloadedEvent();
    }

    void iProject::save()
    {
        if (!isLoaded() ||
            _mode != iProject::iMode::Edit)
        {
            return;
        }

        const iaString filenameConfig = _projectFolder + IGOR_PATHSEPARATOR + _projectFile;
        const iaString filenameDictionary = _projectFolder + IGOR_PATHSEPARATOR + s_resourceDictionary;

        iEntityScenePtr scene = _activeScene;
        iEntityPtr root = scene->getRootEntity();
        std::vector<iEntityPtr> sceneEntities = root->getChildren();
        const auto &inactive = root->getInactiveChildren();
        sceneEntities.insert(sceneEntities.end(), inactive.begin(), inactive.end());

        for (auto entity : sceneEntities)
        {
            auto prefabComponent = entity->getComponent<iPrefabComponent>();
            if (prefabComponent == nullptr)
            {
                continue;
            }

            iPrefabPtr prefab = prefabComponent->getPrefab();
            if (prefab == nullptr || iResourceManager::getInstance().isEngineResource(prefab->getID()))
            {
                continue;
            }

            const iaString content = serializeSceneEntity(entity);
            if (!entity->getChildren().empty() ||
                !entity->getInactiveChildren().empty() ||
                (prefabComponent->getState() != iEntityComponentState::Unloaded &&
                 prefabComponent->getState() != iEntityComponentState::UnloadedInactive))
            {
                saveScene(entity);
            }
            auto iter = _savedResources.find(prefab->getID());
            if (iter == _savedResources.end() ||
                iter->second != content)
            {
                iResourceManager::getInstance().saveResource(prefab->getID(), resolveSaveFilename(_projectFolder, prefab->getID()));
                _savedResources[prefab->getID()] = content;
            }
        }

        for (const auto &resourceID : iResourceManager::getInstance().getDictionaryResourceIDs())
        {
            iaString content;
            if (!serializeResource(iResourceManager::getInstance().getResource(resourceID), content))
            {
                continue;
            }

            auto iter = _savedResources.find(resourceID);
            if (iter == _savedResources.end() ||
                iter->second != content)
            {
                iResourceManager::getInstance().saveResource(resourceID, resolveSaveFilename(_projectFolder, resourceID));
                _savedResources[resourceID] = content;
            }
        }

        const iaString dictionaryContent = iResourceManager::getInstance().serializeResourceDictionary();
        if (dictionaryContent != _savedDictionary)
        {
            iResourceManager::getInstance().saveResourceDictionary(filenameDictionary);
            _savedDictionary = dictionaryContent;
        }

        const iaString configContent = serialize();
        if (configContent != _savedConfig)
        {
            writeFileText(filenameConfig, configContent);
            _savedConfig = configContent;
        }
    }

    bool iProject::isModified() const
    {
        if (!isLoaded() ||
            _mode != iProject::iMode::Edit)
        {
            return false;
        }

        iProject *project = const_cast<iProject *>(this);

        if (project->serialize() != _savedConfig)
        {
            return true;
        }
        if (iResourceManager::getInstance().serializeResourceDictionary() != _savedDictionary)
        {
            return true;
        }

        iEntityScenePtr scene = _activeScene;
        iEntityPtr root = scene->getRootEntity();
        std::vector<iEntityPtr> sceneEntities = root->getChildren();
        const auto &inactive = root->getInactiveChildren();
        sceneEntities.insert(sceneEntities.end(), inactive.begin(), inactive.end());

        for (auto entity : sceneEntities)
        {
            auto prefabComponent = entity->getComponent<iPrefabComponent>();
            if (prefabComponent == nullptr)
            {
                continue;
            }

            iPrefabPtr prefab = prefabComponent->getPrefab();
            if (prefab == nullptr || iResourceManager::getInstance().isEngineResource(prefab->getID()))
            {
                continue;
            }

            auto iter = _savedResources.find(prefab->getID());
            if (iter == _savedResources.end() ||
                iter->second != serializeSceneEntity(entity))
            {
                return true;
            }
        }

        for (const auto &resourceID : iResourceManager::getInstance().getDictionaryResourceIDs())
        {
            iaString content;
            if (!serializeResource(iResourceManager::getInstance().getResource(resourceID), content))
            {
                continue;
            }

            auto iter = _savedResources.find(resourceID);
            if (iter == _savedResources.end() ||
                iter->second != content)
            {
                return true;
            }
        }

        return false;
    }

    void iProject::discardChanges()
    {
        if (!isLoaded())
        {
            return;
        }

        const iaString path = getProjectFilepath();
        const iMode mode = _mode;
        std::vector<std::pair<iResourceID, iaString>> resources;
        for (const auto &resourceID : iResourceManager::getInstance().getDictionaryResourceIDs())
        {
            resources.emplace_back(resourceID, iResourceManager::getInstance().resolvePath(iResourceManager::getInstance().getFilename(resourceID)));
        }

        for (const auto &resource : resources)
        {
            if (iResourceManager::getInstance().getResource(resource.first) != nullptr &&
                iaPath::exists(resource.second))
            {
                iResourceManager::getInstance().reloadResource(resource.first);
            }
        }

        unload();

        load(path, mode);
    }


    bool iProject::serializeResource(iResourcePtr resource, iaString &content)
    {
        if (resource == nullptr || !resource->isValid())
        {
            return false;
        }

        const iaString type = resource->getType();
        if (type == IGOR_RESOURCE_MATERIAL)
        {
            content = iMaterialIO::serialize(std::dynamic_pointer_cast<iMaterial>(resource));
        }
        else if (type == IGOR_RESOURCE_SHADER)
        {
            content = iShaderIO::serialize(std::dynamic_pointer_cast<iShader>(resource));
        }
        else if (type == IGOR_RESOURCE_SPRITE)
        {
            content = iSpriteIO::serialize(std::dynamic_pointer_cast<iSprite>(resource));
        }
        else if (type == IGOR_RESOURCE_SCRIPT)
        {
            content = serializeScript(std::dynamic_pointer_cast<iScript>(resource));
        }
        else if (type == IGOR_RESOURCE_PREFAB)
        {
            content = iPrefabIO::serialize(std::dynamic_pointer_cast<iPrefab>(resource));
        }
        else
        {
            return false;
        }

        return true;
    }

    void iProject::onResourceProcessed(iResourceID resourceID)
    {
        if (!isLoaded() ||
            _savedResources.find(resourceID) != _savedResources.end())
        {
            return;
        }

        iResourcePtr resource = iResourceManager::getInstance().getResource(resourceID);
        iaString content;
        if (!serializeResource(resource, content))
        {
            return;
        }

        const iaString filename = iResourceManager::getInstance().resolvePath(iResourceManager::getInstance().getFilename(resourceID));
        if (resource->getType() == IGOR_RESOURCE_PREFAB ||
            iaPath::exists(filename))
        {
            _savedResources[resourceID] = content;
        }
    }

    void iProject::captureSavedState()
    {
        _savedResources.clear();

        iEntityScenePtr scene = _activeScene;
        iEntityPtr root = scene->getRootEntity();
        std::vector<iEntityPtr> sceneEntities = root->getChildren();
        const auto &inactive = root->getInactiveChildren();
        sceneEntities.insert(sceneEntities.end(), inactive.begin(), inactive.end());

        for (auto entity : sceneEntities)
        {
            auto prefabComponent = entity->getComponent<iPrefabComponent>();
            if (prefabComponent == nullptr)
            {
                continue;
            }

            iPrefabPtr prefab = prefabComponent->getPrefab();
            if (prefab == nullptr)
            {
                continue;
            }

            if (prefab->isValid())
            {
                _savedResources[prefab->getID()] = iPrefabIO::serialize(prefab);
            }
        }

        for (const auto &resourceID : iResourceManager::getInstance().getDictionaryResourceIDs())
        {
            if (_savedResources.find(resourceID) != _savedResources.end())
            {
                continue;
            }

            iaString content;
            if (serializeResource(iResourceManager::getInstance().getResource(resourceID), content))
            {
                _savedResources[resourceID] = content;
            }
        }

        _savedConfig = serialize();
        _savedDictionary = iResourceManager::getInstance().serializeResourceDictionary();
    }

    bool iProject::read(const iaString &filename)
    {
        json projectJson = iJsonUtil::parse(filename);

        if (!projectJson.contains("projectName"))
        {
            con_err("no project name found");
            return false;
        }
        _projectName = projectJson["projectName"].get<iaString>();

        if (!projectJson.contains("projectScene"))
        {
            _activeScene = iEntitySystemModule::getInstance().createScene("project_scene");
            iEntitySystemModule::getInstance().activateScene(_activeScene);
            if (!_activeScene->hasOctree())
            {
                _activeScene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), iEntityScene::DEFAULT_OCTREE_HALF_EDGE),
                                                8, iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
            }
            return true;
        }

        json projectSceneJson = projectJson["projectScene"];
        const iEntitySceneID projectSceneID = iJsonUtil::getValue<iaUUID>(projectSceneJson, "id", iaUUID());

        _activeScene = iEntitySystemModule::getInstance().createScene("project_scene", projectSceneID, false);
        iEntitySystemModule::getInstance().activateScene(_activeScene);

        if (projectSceneJson.contains("systems"))
        {
            const auto systems = projectSceneJson["systems"].get<std::vector<iaString>>();
            const bool addSkyBox = std::find(systems.begin(), systems.end(), iSkyBoxSystem::getTypeName()) == systems.end();
            bool skyBoxAdded = false;
            for (const auto &system : systems)
            {
                _activeScene->addSystem(system);
                if (addSkyBox && !skyBoxAdded && system == iCameraSystem::getTypeName())
                {
                    _activeScene->addSystem(iSkyBoxSystem::getTypeName());
                    skyBoxAdded = true;
                }
            }
            if (addSkyBox && !skyBoxAdded)
            {
                _activeScene->addSystem(iSkyBoxSystem::getTypeName());
            }
        }
        else
        {
            _activeScene->addSystem(iSkyBoxSystem::getTypeName());
        }

        if (_activeScene->getSystem(iPhysicsDebugRenderSystem::getTypeName()) == nullptr)
        {
            _activeScene->addSystem(iPhysicsDebugRenderSystem::getTypeName());
        }

        if (projectSceneJson.contains("quadtree"))
        {
            json quadtreeJson = projectSceneJson["quadtree"];
            _activeScene->initializeQuadtree(quadtreeJson["area"].get<iaRectangled>(),
                                             quadtreeJson["splitThreshold"].get<uint32>(),
                                             quadtreeJson["maxDepth"].get<uint32>());
        }

        if (projectSceneJson.contains("octree"))
        {
            json octreeJson = projectSceneJson["octree"];
            _activeScene->initializeOctree(octreeJson["volume"].get<iAACubed>(),
                                           octreeJson["splitThreshold"].get<uint32>(),
                                           octreeJson["maxDepth"].get<uint32>());
        }

        // mesh rendering queries the octree, so a project scene without one would never draw meshes
        if (!_activeScene->hasOctree())
        {
            _activeScene->initializeOctree(iAACubed(iaVector3d(0.0, 0.0, 0.0), iEntityScene::DEFAULT_OCTREE_HALF_EDGE),
                                                8, iEntityScene::DEFAULT_OCTREE_MAX_DEPTH);
        }

        if (projectJson.contains("scenes"))
        {
            json scenesJson = projectJson["scenes"];

            for (const auto &sceneJson : scenesJson)
            {
                const auto prefabID = iJsonUtil::getValue<iResourceID>(sceneJson, "id", iResourceID::getInvalid());
                const bool active = iJsonUtil::getValue<bool>(sceneJson, "active", false);
                const auto name = iJsonUtil::getValue<iaString>(sceneJson, "name", "");

                addScene(prefabID, name, active);
            }
        }

        con_debug("loaded project file \"" << filename << "\"");

        return true;
    }

    iEntityScenePtr iProject::getRootScene() const
    {
        return _activeScene;
    }

    void iProject::saveScene(iEntityPtr prefabEntity)
    {
        auto prefabComp = prefabEntity->getComponent<iPrefabComponent>();
        con_assert(prefabComp != nullptr, "must have prefab component");
        auto prefab = prefabComp->getPrefab();
        if (prefab == nullptr || !prefab->isValid())
        {
            return;
        }

        auto prefabScene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
        if (prefabScene == nullptr)
        {
            return;
        }

        prefabScene->clear();

        iEntityCopyTraverser traverser(prefabScene->getRootEntity(), true);

        for (const auto entity : prefabEntity->getChildren())
        {
            traverser.traverse(entity);
        }

        for (const auto entity : prefabEntity->getInactiveChildren())
        {
            traverser.traverse(entity);
        }

    }

    void iProject::writeScenes(const std::vector<iEntityPtr> &entities, json &scenesJson)
    {
        for (auto entity : entities)
        {
            auto prefabComponent = entity->getComponent<iPrefabComponent>();
            if (prefabComponent == nullptr)
            {
                continue;
            }

            json sceneJson =
                {
                    {"id", prefabComponent->getPrefab()->getID()},
                    {"active", entity->isLocallyActive()},
                    {"name", entity->getName()}};
            scenesJson.push_back(sceneJson);
        }
    }

    iaString iProject::serialize()
    {
        json scenesJson = json::array();
        iEntityScenePtr scene = _activeScene;
        iEntityPtr root = scene->getRootEntity();
        writeScenes(root->getChildren(), scenesJson);
        writeScenes(root->getInactiveChildren(), scenesJson);

        json systemsJson = json::array();
        for (const auto &system : scene->getSystems())
        {
            systemsJson.push_back(system);
        }

        json projectSceneJson =
            {
                {"id", scene->getID()},
                {"systems", systemsJson}};

        if (scene->hasQuadtree())
        {
            const auto &quadtree = scene->getQuadtree();
            projectSceneJson["quadtree"] = {
                {"area", quadtree.getArea()},
                {"splitThreshold", quadtree.getSplitThreshold()},
                {"maxDepth", quadtree.getMaxDepth()}};
        }

        if (scene->hasOctree())
        {
            const auto &octree = scene->getOctree();
            projectSceneJson["octree"] = {
                {"volume", octree.getVolume()},
                {"splitThreshold", octree.getSplitThreshold()},
                {"maxDepth", octree.getMaxDepth()}};
        }

        json projectJson =
            {
                {"projectName", _projectName},
                {"projectScene", projectSceneJson},
                {"scenes", scenesJson}};

        return iaString(projectJson.dump(4).c_str());
    }

    bool iProject::write(const iaString &filename)
    {
        return writeFileText(filename, serialize());
    }

    const std::vector<iResourceID> &iProject::getScenes() const
    {
        return _scenes;
    }

    const iaString &iProject::getProjectPath() const
    {
        return _projectFolder;
    }

    const iaString iProject::getProjectFilepath() const
    {
        return _projectFolder + IGOR_PATHSEPARATOR + _projectFile;
    }

    const iaString &iProject::getName() const
    {
        return _projectName;
    }

    void iProject::setName(const iaString &projectName)
    {
        _projectName = projectName;
    }

    bool iProject::isLoaded() const
    {
        return _isLoaded;
    }

    iSceneAddedEvent &iProject::getSceneAddedEvent()
    {
        return _sceneAddedEvent;
    }

    iSceneRemovedEvent &iProject::getSceneRemovedEvent()
    {
        return _sceneRemovedEvent;
    }

    iProjectLoadedEvent &iProject::getProjectLoadedEvent()
    {
        return _projectLoadedEvent;
    }

    iProjectReloadedEvent &iProject::getProjectReloadedEvent()
    {
        return _projectReloadedEvent;
    }

    iProjectUnloadedEvent &iProject::getProjectUnloadedEvent()
    {
        return _projectUnloadedEvent;
    }

    void iProject::addScene(const iResourceID &sceneID, const iaString &name, bool active)
    {
        auto iter = std::find(_scenes.begin(), _scenes.end(), sceneID);
        if (iter != _scenes.end())
        {
            con_warn("scene \"" << name << "\" [" << sceneID << "] was already added to project");
            return;
        }

        _scenes.push_back(sceneID);
        _sceneAddedEvent(sceneID);

        iPrefabPtr prefab = iResourceManager::getInstance().requestResource<iPrefab>(sceneID);
        iEntityPtr entityPrefab = _activeScene->createEntity();
        entityPrefab->setName(name);
        entityPrefab->addComponent(new iPrefabComponent(prefab));
        entityPrefab->setActive(active);
    }

    void iProject::removeScene(const iResourceID &sceneID)
    {
        auto iter = std::find(_scenes.begin(), _scenes.end(), sceneID);
        if (iter == _scenes.end())
        {
            return;
        }

        _scenes.erase(iter);
        _sceneRemovedEvent(sceneID);
    }
}; // namespace igor
