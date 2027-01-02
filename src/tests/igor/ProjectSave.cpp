#include <iaux/test/iaTest.h>

#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iPrefabComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/project/iProject.h>
#include <igor/system/iTimer.h>
#include <igor/ui/actions/iActionManager.h>
#include <igor/ui/actions/context/iFilesystemActionContext.h>

#include <filesystem>
#include <functional>
#include <fstream>
#include <map>
#include <sstream>

using namespace igor;

namespace
{
    void createModules()
    {
        if (!iTimer::isInstantiated())
        {
            iTimer::createInstance();
        }
        if (!iConfig::isInstantiated())
        {
            iConfig::createInstance();
        }
        if (!iResourceManager::isInstantiated())
        {
            iResourceManager::createInstance();
        }
        if (!iEntitySystemModule::isInstantiated())
        {
            iEntitySystemModule::createInstance();
        }
        if (!iProject::isInstantiated())
        {
            iProject::createInstance();
        }
        if (!iActionManager::isInstantiated())
        {
            iActionManager::createInstance();
        }
    }

    std::filesystem::path prepareProject(const std::string &name)
    {
        const std::filesystem::path projectFolder = std::filesystem::temp_directory_path() / name;
        std::filesystem::remove_all(projectFolder);
        std::filesystem::path buildDir = std::filesystem::canonical("/proc/self/exe").parent_path();
        while (!buildDir.empty() && !std::filesystem::exists(buildDir / "data" / "materials" / "default.mat"))
        {
            if (buildDir == buildDir.parent_path())
            {
                buildDir.clear();
                break;
            }
            buildDir = buildDir.parent_path();
        }

        std::filesystem::path example = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "examples" / "01_scripting";
        std::filesystem::copy(example, projectFolder, std::filesystem::copy_options::recursive);
        std::filesystem::copy_file(buildDir / "data" / "materials" / "default.mat", projectFolder / "default.mat");

        std::ifstream dictionaryIn(projectFolder / "resource_dictionary.json");
        std::stringstream buffer;
        buffer << dictionaryIn.rdbuf();
        dictionaryIn.close();
        std::string dictionary = buffer.str();
        const size_t end = dictionary.rfind(']');
        dictionary.insert(end, ",\n    {\n        \"id\": \"1111-2222-3333-4444\",\n        \"source\": \"default.mat\"\n    }\n");
        std::ofstream dictionaryOut(projectFolder / "resource_dictionary.json");
        dictionaryOut << dictionary;
        dictionaryOut.close();

        return projectFolder;
    }

    std::map<std::string, std::string> snapshot(const std::filesystem::path &folder)
    {
        std::map<std::string, std::string> result;
        for (const auto &entry : std::filesystem::recursive_directory_iterator(folder))
        {
            if (!entry.is_regular_file())
            {
                continue;
            }

            std::ifstream stream(entry.path(), std::ios::binary);
            std::stringstream buffer;
            buffer << stream.rdbuf();
            result[std::filesystem::relative(entry.path(), folder).string()] = buffer.str();
        }
        return result;
    }

    std::vector<std::string> changedFiles(const std::map<std::string, std::string> &before, const std::map<std::string, std::string> &after)
    {
        std::vector<std::string> result;
        for (const auto &entry : after)
        {
            auto iter = before.find(entry.first);
            if (iter == before.end() || iter->second != entry.second)
            {
                result.push_back(entry.first);
            }
        }
        for (const auto &entry : before)
        {
            if (after.find(entry.first) == after.end())
            {
                result.push_back(entry.first);
            }
        }
        return result;
    }

    void instantiateScenes()
    {
        auto root = iProject::getInstance().getRootScene()->getRootEntity();
        std::vector<iEntityPtr> entities = root->getChildren();
        for (auto entity : entities)
        {
            auto prefabComponent = entity->getComponent<iPrefabComponent>();
            if (prefabComponent != nullptr && entity->getChildren().empty())
            {
                iEntitySystemModule::getInstance().insert(prefabComponent->getPrefab(), entity);
            }
        }
    }

    iEntityPtr findSceneEntity()
    {
        auto root = iProject::getInstance().getRootScene()->getRootEntity();
        for (auto child : root->getChildren())
        {
            if (child->getComponent<iPrefabComponent>() != nullptr)
            {
                return child;
            }
        }
        return nullptr;
    }
}

IAUX_TEST(ProjectSaveTests, LoadedProjectIsNotModified)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_unmodified");

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
    instantiateScenes();
    iResourceManager::getInstance().loadResource<iMaterial>(iResourceID("1111-2222-3333-4444"));

    const bool modified = iProject::getInstance().isModified();
    iProject::getInstance().save();
    const bool modifiedAfterSave = iProject::getInstance().isModified();

    iProject::getInstance().unload();
    std::filesystem::remove_all(projectFolder);

    IAUX_EXPECT_FALSE(modified);
    IAUX_EXPECT_FALSE(modifiedAfterSave);
}

IAUX_TEST(ProjectSaveTests, EditsStayInMemoryUntilSaveWritesOnlyChangedFiles)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_edit");

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
    instantiateScenes();
    iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(iResourceID("1111-2222-3333-4444"));
    const auto before = snapshot(projectFolder);

    material->setShininess(42.0f);
    iEntityPtr sceneEntity = findSceneEntity();
    IAUX_EXPECT_TRUE(sceneEntity != nullptr);
    if (sceneEntity != nullptr && !sceneEntity->getChildren().empty())
    {
        sceneEntity->getChildren()[0]->setName("renamed entity");
    }

    const bool modifiedAfterEdit = iProject::getInstance().isModified();
    const auto afterEdit = snapshot(projectFolder);

    iProject::getInstance().save();
    const auto afterSave = snapshot(projectFolder);
    const bool modifiedAfterSave = iProject::getInstance().isModified();

    iProject::getInstance().unload();

    const auto edited = changedFiles(before, afterEdit);
    const auto saved = changedFiles(before, afterSave);

    std::filesystem::remove_all(projectFolder);

    IAUX_EXPECT_TRUE(modifiedAfterEdit);
    IAUX_EXPECT_EQUAL(edited.size(), (size_t)0);
    IAUX_EXPECT_EQUAL(saved.size(), (size_t)2);
    IAUX_EXPECT_FALSE(modifiedAfterSave);
    bool materialSaved = false;
    bool sceneSaved = false;
    for (const auto &file : saved)
    {
        materialSaved |= file == "default.mat";
        sceneSaved |= file == "scene.scene";
    }
    IAUX_EXPECT_TRUE(materialSaved);
    IAUX_EXPECT_TRUE(sceneSaved);
}

IAUX_TEST(ProjectSaveTests, DiscardRestoresStateOnDisk)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_discard");

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
    instantiateScenes();
    iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(iResourceID("1111-2222-3333-4444"));
    const auto before = snapshot(projectFolder);

    material->setShininess(42.0f);
    iEntityPtr sceneEntity = findSceneEntity();
    std::string originalName;
    if (sceneEntity != nullptr && !sceneEntity->getChildren().empty())
    {
        originalName = std::string(sceneEntity->getChildren()[0]->getName().getData(), sceneEntity->getChildren()[0]->getName().getData() + sceneEntity->getChildren()[0]->getName().getSize());
        sceneEntity->getChildren()[0]->setName("renamed entity");
    }
    iProject::getInstance().setName("renamed project");

    iProject::getInstance().discardChanges();
    instantiateScenes();

    const bool modified = iProject::getInstance().isModified();
    const float32 shininess = material->getShininess();
    const iaString projectName = iProject::getInstance().getName();
    sceneEntity = findSceneEntity();
    iaString entityName;
    if (sceneEntity != nullptr && !sceneEntity->getChildren().empty())
    {
        entityName = sceneEntity->getChildren()[0]->getName();
    }
    const auto after = snapshot(projectFolder);
    const bool loaded = iProject::getInstance().isLoaded();

    iProject::getInstance().unload();
    std::filesystem::remove_all(projectFolder);

    IAUX_EXPECT_TRUE(loaded);
    IAUX_EXPECT_FALSE(modified);
    IAUX_EXPECT_NEAR(shininess, 5.0f, 1e-5);
    IAUX_EXPECT_EQUAL(projectName, iaString("Project Template"));
    IAUX_EXPECT_EQUAL(entityName, iaString("cam"));
    IAUX_EXPECT_EQUAL(changedFiles(before, after).size(), (size_t)0);
}

IAUX_TEST(ProjectSaveTests, NewMaterialIsWrittenOnSave)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_new");

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
    instantiateScenes();
    const auto before = snapshot(projectFolder);

    iActionContextPtr context = std::make_shared<iFilesystemActionContext>(iaString(projectFolder.string().c_str()));
    iActionManager::getInstance().getAction("igor:create_material")->execute(*context);

    const bool modified = iProject::getInstance().isModified();
    const auto afterCreate = snapshot(projectFolder);

    iProject::getInstance().save();
    const auto afterSave = snapshot(projectFolder);
    const bool modifiedAfterSave = iProject::getInstance().isModified();

    iProject::getInstance().unload();

    const auto created = changedFiles(before, afterCreate);
    const auto saved = changedFiles(before, afterSave);
    std::filesystem::remove_all(projectFolder);

    IAUX_EXPECT_TRUE(modified);
    IAUX_EXPECT_EQUAL(created.size(), (size_t)0);
    IAUX_EXPECT_EQUAL(saved.size(), (size_t)2);
    IAUX_EXPECT_FALSE(modifiedAfterSave);
}

IAUX_TEST(ProjectSaveTests, EveryParticleParameterEditMarksProjectModified)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_particle_parameters");
    const iaString projectFile((projectFolder / "project_config.project").string().c_str());

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    auto &project = iProject::getInstance();
    project.load(projectFile, iProject::iMode::Edit);
    instantiateScenes();
    iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(iResourceID("1111-2222-3333-4444"));

    iEntityPtr sceneEntity = findSceneEntity();
    IAUX_EXPECT_TRUE(sceneEntity != nullptr && !sceneEntity->getChildren().empty());
    if (sceneEntity != nullptr && !sceneEntity->getChildren().empty())
    {
        auto component = sceneEntity->getChildren()[0]->addComponent(new iParticleSystemComponent());
        project.save();
        IAUX_EXPECT_FALSE(project.isModified());

        iaKeyFrameGraphColor4f colors;
        colors.setValue(0.0, iaColor4f(1, 0, 0, 1));
        iaKeyFrameGraphf scalars;
        scalars.setValue(0.0, 2.5f);
        iaKeyFrameGraphVector2f ranges;
        ranges.setValue(0.0, iaVector2f(1.5f, 2.5f));

        const std::vector<std::function<void(iParticleSystemComponent &)>> edits = {
            [&](iParticleSystemComponent &c) { c.setMaterial(material); },
            [](iParticleSystemComponent &c) { c.setEmitter(iEntityID(iaUUID("1234-5678-9abc-def0"))); },
            [](iParticleSystemComponent &c) { c.setMaxParticleCount(200); },
            [](iParticleSystemComponent &c) { c.setLoop(!c.isLooped()); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setPeriodTime(4.0f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setAirDrag(0.7f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVelocityOriented(true); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setTextureTiling(2, 4); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setTileIncrement(0.3f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setSecondTextureRotation(0.2f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setThirdTextureRotation(-0.2f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVortexTorque(1.0f, 2.0f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVortexRange(3.0f, 4.0f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVortexCheckRange(5); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVortexToParticleRate(0.3f); },
            [](iParticleSystemComponent &c) { c.getParticleSystem().setVorticityConfinement(0.4f); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setColorGradient(colors); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setEmissionGradient(scalars); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setSizeScaleGradient(scalars); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartAgeGradient(ranges); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartSizeGradient(ranges); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartVelocityGradient(ranges); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartLiftGradient(ranges); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartOrientationGradient(ranges); },
            [&](iParticleSystemComponent &c) { c.getParticleSystem().setStartOrientationRateGradient(ranges); }};

        for (const auto &edit : edits)
        {
            edit(*component);
            IAUX_EXPECT_TRUE(project.isModified());
            project.save();
            IAUX_EXPECT_FALSE(project.isModified());
        }

        component->getParticleSystem().setTileIncrement(0.9f);
        project.unload();
        project.load(projectFile, iProject::iMode::Edit);
        instantiateScenes();
        IAUX_EXPECT_FALSE(project.isModified());

        sceneEntity = findSceneEntity();
        iParticleSystemComponent *loaded = nullptr;
        if (sceneEntity != nullptr && !sceneEntity->getChildren().empty())
        {
            loaded = sceneEntity->getChildren()[0]->getComponent<iParticleSystemComponent>();
        }
        IAUX_EXPECT_TRUE(loaded != nullptr);
        if (loaded != nullptr)
        {
            IAUX_EXPECT_TRUE(loaded->getMaterial() != nullptr && loaded->getMaterial()->getID() == iResourceID("1111-2222-3333-4444"));
            IAUX_EXPECT_NEAR(loaded->getParticleSystem().getTileIncrement(), 0.3f, 1e-6f);
        }
    }

    project.unload();
    material.reset();
    std::filesystem::remove_all(projectFolder);
}

IAUX_TEST(ProjectSaveTests, NewMaterialInMissingSubfolderIsWrittenOnSaveAndReloaded)
{
    createModules();
    const std::filesystem::path projectFolder = prepareProject("igor_project_save_new_subfolder");
    const iaString projectFile((projectFolder / "project_config.project").string().c_str());
    const std::filesystem::path materialsFolder = projectFolder / "materials";

    iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
    auto &project = iProject::getInstance();
    auto &resources = iResourceManager::getInstance();
    project.load(projectFile, iProject::iMode::Edit);
    instantiateScenes();
    const auto before = snapshot(projectFolder);
    IAUX_EXPECT_FALSE(std::filesystem::exists(materialsFolder));

    iActionContextPtr context = std::make_shared<iFilesystemActionContext>(project.getProjectPath() + IGOR_PATHSEPARATOR + "materials");
    iActionManager::getInstance().getAction("igor:create_material")->execute(*context);

    const iResourceID id = resources.getResourceID("materials/material.mat");
    IAUX_EXPECT_TRUE(id != iResourceID(IGOR_INVALID_ID));
    iMaterialPtr material = std::dynamic_pointer_cast<iMaterial>(resources.getResource(id));
    IAUX_EXPECT_TRUE(material != nullptr);
    if (material != nullptr)
    {
        material->setShininess(37.0f);
    }
    material = nullptr;

    IAUX_EXPECT_TRUE(project.isModified());
    IAUX_EXPECT_FALSE(std::filesystem::exists(materialsFolder));
    IAUX_EXPECT_EQUAL(changedFiles(before, snapshot(projectFolder)).size(), (size_t)0);
    IAUX_EXPECT_TRUE(resources.getFilename(id) == iaString("materials/material.mat"));

    project.save();

    IAUX_EXPECT_TRUE(std::filesystem::is_directory(materialsFolder));
    IAUX_EXPECT_TRUE(std::filesystem::is_regular_file(materialsFolder / "material.mat"));
    IAUX_EXPECT_FALSE(std::filesystem::exists(projectFolder / "material.mat"));
    IAUX_EXPECT_FALSE(project.isModified());

    iActionManager::getInstance().getAction("igor:create_material")->execute(*context);
    IAUX_EXPECT_TRUE(resources.getResourceID("materials/material1.mat") != iResourceID(IGOR_INVALID_ID));
    IAUX_EXPECT_FALSE(std::filesystem::exists(materialsFolder / "material1.mat"));

    project.unload();
    project.load(projectFile, iProject::iMode::Edit);
    instantiateScenes();

    const iResourceID reloadedID = resources.getResourceID("materials/material.mat");
    IAUX_EXPECT_TRUE(reloadedID == id);
    iMaterialPtr reloaded = resources.loadResource<iMaterial>(reloadedID);
    IAUX_EXPECT_TRUE(reloaded != nullptr && reloaded->isValid());
    if (reloaded != nullptr)
    {
        IAUX_EXPECT_NEAR(reloaded->getShininess(), 37.0f, 1e-5);
    }
    IAUX_EXPECT_TRUE(resources.getResourceID("materials/material1.mat") == iResourceID(IGOR_INVALID_ID));
    reloaded = nullptr;

    project.unload();
    std::filesystem::remove_all(projectFolder);
}
