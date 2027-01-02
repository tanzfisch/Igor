// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/project/iProject.h>
#include <igor/resources/script/iScript.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/texture/iTexture.h>
#include <igor/system/iTimer.h>
#include <igor/ui/actions/iActionManager.h>
#include <igor/ui/actions/context/iFilesystemActionContext.h>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
using namespace igor;
namespace
{
    iaString toIgor(const std::filesystem::path &path)
    {
        return iaString(path.string().c_str());
    }

    std::string toStd(const iaString &text)
    {
        return std::filesystem::path(text.getData()).string();
    }

    struct FileState
    {
        std::string _content;
        std::filesystem::file_time_type _time;

        bool operator==(const FileState &other) const
        {
            return _content == other._content && _time == other._time;
        }
    };

    std::map<std::string, FileState> snapshot(const std::filesystem::path &folder)
    {
        std::map<std::string, FileState> result;
        for (const auto &entry : std::filesystem::recursive_directory_iterator(folder))
        {
            if (entry.is_regular_file())
            {
                std::ifstream stream(entry.path(), std::ios::binary);
                std::stringstream buffer;
                buffer << stream.rdbuf();
                result[std::filesystem::relative(entry.path(), folder).string()] = FileState{buffer.str(), entry.last_write_time()};
            }
        }
        return result;
    }

    struct EngineAssetsFixture
    {
        std::filesystem::path _project;
        std::filesystem::path _data;
        const iResourceID _material = iResourceID("1111-2222-3333-4518");

        explicit EngineAssetsFixture(const std::string &name)
        {
            if (iProject::isInstantiated() && iProject::getInstance().isLoaded())
            {
                iProject::getInstance().unload();
            }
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

            _project = std::filesystem::temp_directory_path() / ("igor_engine_assets_" + name + "_" + std::to_string(getpid()));
            std::filesystem::remove_all(_project);
            std::filesystem::copy(std::filesystem::path(__FILE__).parent_path().parent_path().parent_path() / "igor" / "data" / "projects" / "default", _project, std::filesystem::copy_options::recursive);

            std::filesystem::path buildDir = std::filesystem::canonical("/proc/self/exe").parent_path();
            while (!buildDir.empty() && !std::filesystem::exists(buildDir / "data" / "igor_resource_dictionary.json"))
            {
                if (buildDir == buildDir.parent_path())
                {
                    break;
                }
                buildDir = buildDir.parent_path();
            }
            _data = std::filesystem::weakly_canonical(buildDir / "data");

            std::filesystem::copy_file(_data / "materials" / "default.mat", _project / "project.mat");
            {
                std::ofstream dictionary(_project / "resource_dictionary.json");
                dictionary << "[{\"id\":\"1111-2222-3333-4518\",\"source\":\"project.mat\"}]";
            }

            std::filesystem::create_directories(_project / "textures");
            std::filesystem::copy_file(_data / "textures" / "white.png", _project / "textures" / "checker.png");

            auto &resources = iResourceManager::getInstance();
            resources.setLoadMode(iResourceManagerLoadMode::Synchronized);
            resources.addSearchPath(toIgor(_data));
            resources.clearResourceDictionary();
            load();
        }

        ~EngineAssetsFixture()
        {
            if (iProject::getInstance().isLoaded())
            {
                iProject::getInstance().unload();
            }
            auto &resources = iResourceManager::getInstance();
            resources.removeSearchPath(toIgor(_data));
            std::filesystem::remove_all(_project);
        }

        void load()
        {
            iProject::getInstance().load(toIgor(_project / "project_config.project"), iProject::iMode::Edit);
        }
    };
    int runEngineAssetsTestSubprocess(const char *filter)
    {
        if (std::getenv("IGOR_ASSET_TEST_SUBPROCESS") != nullptr)
        {
            return -1;
        }

        fflush(nullptr);
        const pid_t pid = fork();
        if (pid == 0)
        {
            setenv("IGOR_ASSET_TEST_SUBPROCESS", "1", 1);
            execl("/proc/self/exe", "igorTest", "--filter", filter, static_cast<char *>(nullptr));
            _exit(127);
        }
        if (pid < 0)
        {
            return 1;
        }

        int status = 0;
        while (waitpid(pid, &status, 0) < 0)
        {
            if (errno != EINTR)
            {
                return 1;
            }
        }
        return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    }

}

IAUX_TEST(EngineAssetsTests, EngineTextureAndShaderReferencesSaveAndReloadWithoutCopying)
{
    const int subprocessResult = runEngineAssetsTestSubprocess("EngineAssetsTests.EngineTextureAndShaderReferencesSaveAndReloadWithoutCopying");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    EngineAssetsFixture fixture("reference");
    auto &resources = iResourceManager::getInstance();
    const iResourceID textureID = resources.getResourceID("igor_texture_checker");
    const iResourceID shaderID = resources.getResourceID("igor_shader_material_texture_shaded");
    IAUX_EXPECT_TRUE(textureID.isValid());
    IAUX_EXPECT_TRUE(shaderID.isValid());

    iMaterialPtr material = resources.loadResource<iMaterial>(fixture._material);
    iTexturePtr texture = resources.loadResource<iTexture>(textureID);
    iShaderPtr shader = resources.loadResource<iShader>(shaderID);
    IAUX_EXPECT_TRUE(material != nullptr && texture != nullptr && shader != nullptr);
    if (material == nullptr || texture == nullptr || shader == nullptr)
    {
        return;
    }
    IAUX_EXPECT_TRUE(texture->isValid());
    IAUX_EXPECT_EQUAL(texture->getWidth(), 8);

    material->setTexture(texture, 0);
    material->setShader(shader);
    IAUX_EXPECT_TRUE(iProject::getInstance().isModified());
    iProject::getInstance().save();
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    const auto files = snapshot(fixture._project);
    IAUX_EXPECT_EQUAL(files.size(), (size_t)4);
    IAUX_EXPECT_TRUE(files.at("project.mat")._content.find(toStd(textureID.toString())) != std::string::npos);
    IAUX_EXPECT_TRUE(files.at("project.mat")._content.find(toStd(shaderID.toString())) != std::string::npos);
    IAUX_EXPECT_TRUE(files.at("resource_dictionary.json")._content.find(toStd(textureID.toString())) == std::string::npos);

    material.reset();
    texture.reset();
    shader.reset();
    iProject::getInstance().unload();
    fixture.load();

    material = resources.loadResource<iMaterial>(fixture._material);
    IAUX_EXPECT_TRUE(material != nullptr && material->isValid());
    if (material != nullptr && material->isValid())
    {
        iTexturePtr loaded = material->getTexture(0);
        IAUX_EXPECT_TRUE(loaded != nullptr && loaded->isValid());
        if (loaded != nullptr)
        {
            IAUX_EXPECT_TRUE(loaded->getID() == textureID);
            IAUX_EXPECT_EQUAL(loaded->getWidth(), 8);
        }
        IAUX_EXPECT_TRUE(material->getShader() != nullptr);
        if (material->getShader() != nullptr)
        {
            IAUX_EXPECT_TRUE(material->getShader()->getID() == shaderID);
        }
    }
}

IAUX_TEST(EngineAssetsTests, EngineAssetsAreNeverWrittenAndDoNotDirtyProject)
{
    const int subprocessResult = runEngineAssetsTestSubprocess("EngineAssetsTests.EngineAssetsAreNeverWrittenAndDoNotDirtyProject");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    EngineAssetsFixture fixture("readonly");
    auto &resources = iResourceManager::getInstance();
    const auto before = snapshot(fixture._data);
    const auto projectBefore = snapshot(fixture._project);

    const iResourceID materialID = resources.getResourceID("igor_material_default");
    const iResourceID scriptID = resources.getResourceID("igor_script_hello_world");
    iMaterialPtr material = resources.loadResource<iMaterial>(materialID);
    iScriptPtr script = resources.loadResource<iScript>(scriptID);
    IAUX_EXPECT_TRUE(material != nullptr && material->isValid());
    IAUX_EXPECT_TRUE(script != nullptr && script->isValid());

    if (material != nullptr && material->isValid())
    {
        const float32 shininess = material->getShininess();
        material->setShininess(shininess + 10.0f);
        IAUX_EXPECT_FALSE(iProject::getInstance().isModified());
        IAUX_EXPECT_FALSE(resources.saveResource(material));
        IAUX_EXPECT_FALSE(resources.saveResource(materialID, toIgor(fixture._data / "materials" / "default.mat")));
        material->setShininess(shininess);
    }
    if (script != nullptr && script->isValid())
    {
        const std::string original = script->getScript();
        script->setScript("-- changed");
        IAUX_EXPECT_FALSE(iProject::getInstance().isModified());
        IAUX_EXPECT_FALSE(resources.saveResource(script));
        script->setScript(iaString(original.c_str()));
    }

    resources.setAlias(materialID, "changed_engine_alias");
    IAUX_EXPECT_TRUE(resources.getResourceID("igor_material_default") == materialID);
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    resources.removeFromDictionary(scriptID);
    IAUX_EXPECT_TRUE(resources.getResourceID("igor_script_hello_world") == scriptID);

    iMaterialPtr projectMaterial = resources.loadResource<iMaterial>(fixture._material);
    if (projectMaterial != nullptr)
    {
        IAUX_EXPECT_FALSE(resources.saveResource(projectMaterial, toIgor(fixture._data / "materials" / "default.mat")));
    }

    const size_t dictionarySize = resources.getDictionaryResourceIDs().size();
    iActionContextPtr context = std::make_shared<iFilesystemActionContext>(toIgor(fixture._data / "materials"));
    iActionPtr action = iActionManager::getInstance().getAction("igor:create_material");
    IAUX_EXPECT_TRUE(action != nullptr);
    if (action != nullptr)
    {
        IAUX_EXPECT_FALSE(action->isCompatible(*context));
    }
    IAUX_EXPECT_EQUAL(resources.getDictionaryResourceIDs().size(), dictionarySize);

    projectMaterial.reset();
    material.reset();
    script.reset();

    iProject::getInstance().save();
    IAUX_EXPECT_TRUE(snapshot(fixture._data) == before);
    IAUX_EXPECT_TRUE(snapshot(fixture._project) == projectBefore);

    resources.setAlias(fixture._material, "project_material_alias");
    IAUX_EXPECT_TRUE(resources.getAlias(fixture._material) == iaString("project_material_alias"));
}
