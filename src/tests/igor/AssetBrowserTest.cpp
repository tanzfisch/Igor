// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga

#include <igor/igor.h>
#include <iaux/test/iaTest.h>
#include <igor/system/iFilesystem.h>
#include <igor/system/iTimer.h>
#include <igor/resources/config/iConfig.h>
#include <igor/threading/iTaskManager.h>
#include <filesystem>
#include <iterator>
#include <fstream>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>

// the asset browser lives in mica, which is an executable, so compile it into this test directly
#include "../../tools/mica/src/asset_browser/AssetBrowser.cpp"
#include "../../tools/mica/src/asset_browser/AssetBrowserFolders.h"
#include "../../tools/mica/src/asset_browser/UserControlResourceIcon.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResource.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResourceMaterial.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResourceShader.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResourceScript.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResourceTexture.cpp"
#include "../../tools/mica/src/properties_editor/resources/UserControlResourceSprite.cpp"

using namespace igor;

namespace
{
#define ASSET_BROWSER_ACCESS(Tag, Type, Member)          \
    struct Tag                                           \
    {                                                    \
        typedef Type type;                               \
        friend type getAssetBrowserAccess(Tag);          \
    };                                                   \
    template <typename T, typename T::type M>            \
    struct Tag##Access                                   \
    {                                                    \
        friend typename T::type getAssetBrowserAccess(T) \
        {                                                \
            return M;                                    \
        }                                                \
    };                                                   \
    template struct Tag##Access<Tag, Member>;

    typedef void (AssetBrowser::*BrowserWidgetHandler)(iWidgetPtr);
    typedef void (UserControlResourceIcon::*IconWidgetHandler)(iWidgetPtr);
    typedef void (iWidgetManager::*WidgetFlushHandler)();

    ASSET_BROWSER_ACCESS(ProjectTreeAccess, iUserControlTreeViewPtr AssetBrowser::*, &AssetBrowser::_treeView)
    ASSET_BROWSER_ACCESS(EngineTreeAccess, iUserControlTreeViewPtr AssetBrowser::*, &AssetBrowser::_engineTreeView)
    ASSET_BROWSER_ACCESS(GridAccess, iWidgetFixedGridLayoutPtr AssetBrowser::*, &AssetBrowser::_gridView)
    ASSET_BROWSER_ACCESS(BrowserContextAccess, BrowserWidgetHandler, &AssetBrowser::OnContextMenu)
    ASSET_BROWSER_ACCESS(BrowserMenuAccess, iDialogMenu AssetBrowser::*, &AssetBrowser::_contextMenu)
    ASSET_BROWSER_ACCESS(IconContextAccess, IconWidgetHandler, &UserControlResourceIcon::OnContextMenu)
    ASSET_BROWSER_ACCESS(IconMenuAccess, iDialogMenu UserControlResourceIcon::*, &UserControlResourceIcon::_contextMenu)
    ASSET_BROWSER_ACCESS(ToggleAccess, BrowserWidgetHandler, &AssetBrowser::onClickShowAssetsButton)
    ASSET_BROWSER_ACCESS(FlushAccess, WidgetFlushHandler, &iWidgetManager::flushDeleteQueue)
#undef ASSET_BROWSER_ACCESS

    template <typename T>
    void ensureModule()
    {
        if (!T::isInstantiated())
        {
            T::createInstance();
        }
    }

    void collectLineEdits(iWidgetPtr widget, std::vector<iWidgetLineTextEdit *> &result)
    {
        if (widget->getWidgetType() == iWidgetType::iWidgetLineTextEdit)
        {
            result.push_back(static_cast<iWidgetLineTextEdit *>(widget));
        }
        for (auto child : widget->getChildren())
        {
            collectLineEdits(child, result);
        }
    }

    UserControlResourceIcon *findIcon(iWidgetPtr grid, const iResourceID &id)
    {
        for (auto child : grid->getChildren())
        {
            auto icon = dynamic_cast<UserControlResourceIcon *>(child);
            if (icon != nullptr && icon->getResourceID() == id)
            {
                return icon;
            }
        }
        return nullptr;
    }
    int runAssetBrowserTestSubprocess(const char *filter)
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

IAUX_TEST(AssetBrowserTests, EngineTreeIsSeparateAndReadOnly)
{
    const int subprocessResult = runAssetBrowserTestSubprocess("AssetBrowserTests.EngineTreeIsSeparateAndReadOnly");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    ensureModule<iTimer>();
    ensureModule<iConfig>();
    ensureModule<iResourceManager>();
    ensureModule<iScriptEngine>();
    ensureModule<iTaskManager>();
    ensureModule<iFilesystem>();
    ensureModule<iEntitySystemModule>();
    ensureModule<iProject>();
    ensureModule<iWidgetManager>();
    ensureModule<iActionManager>();
    ensureModule<iClipboard>();
    ensureModule<iMouse>();
    ensureModule<iKeyboard>();

    auto &resources = iResourceManager::getInstance();
    std::filesystem::path buildDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (buildDir != buildDir.parent_path() && !std::filesystem::exists(buildDir / "data" / "igor_resource_dictionary.json"))
    {
        buildDir = buildDir.parent_path();
    }
    const std::filesystem::path data = buildDir / "data";
    const iaString dataPath(data.string().c_str());
    resources.setLoadMode(iResourceManagerLoadMode::Synchronized);
    resources.addSearchPath(dataPath);
    resources.clearResourceDictionary();

    const std::filesystem::path project = std::filesystem::temp_directory_path() / ("igor_asset_browser_" + std::to_string(getpid()));
    std::filesystem::remove_all(project);
    std::filesystem::copy(data / "projects" / "default", project, std::filesystem::copy_options::recursive);
    std::filesystem::create_directories(project / "textures");
    std::filesystem::copy_file(data / "textures" / "white.png", project / "textures" / "checker.png");
    {
        std::ofstream dictionary(project / "resource_dictionary.json");
        dictionary << "[{\"id\":\"1111-2222-3333-4519\",\"source\":\"textures/checker.png\"}]";
    }

    AssetBrowser *browser = new AssetBrowser();
    browser->open();
    iProject::getInstance().load(iaString((project / "project_config.project").string().c_str()), iProject::iMode::Edit);

    iUserControlTreeViewPtr projectTree = browser->*getAssetBrowserAccess(ProjectTreeAccess());
    iUserControlTreeViewPtr engineTree = browser->*getAssetBrowserAccess(EngineTreeAccess());
    iWidgetFixedGridLayoutPtr grid = browser->*getAssetBrowserAccess(GridAccess());
    iDialogMenu &menu = browser->*getAssetBrowserAccess(BrowserMenuAccess());

    IAUX_EXPECT_TRUE(projectTree != engineTree);

    const iItemPath projectTextures(std::vector<iaString>{iaString(project.filename().string().c_str()), "textures"});
    const iItemPath engineTextures(std::vector<iaString>{"igor", "textures"});
    projectTree->setExpanded(projectTextures, true);
    engineTree->setExpanded(iItemPath("igor"), true);

    projectTree->setSelectedItemPaths({projectTextures});
    const iResourceID projectTexture("1111-2222-3333-4519");
    const iResourceID engineTexture = resources.getResourceID("igor_texture_checker");
    IAUX_EXPECT_TRUE(findIcon(grid, projectTexture) != nullptr);
    IAUX_EXPECT_TRUE(findIcon(grid, engineTexture) == nullptr);

    UserControlResourceIcon *projectIcon = findIcon(grid, projectTexture);
    if (projectIcon != nullptr)
    {
        (projectIcon->*getAssetBrowserAccess(IconContextAccess()))(projectIcon);
        iDialogMenu &iconMenu = projectIcon->*getAssetBrowserAccess(IconMenuAccess());
        IAUX_EXPECT_TRUE(iconMenu.isOpen());
        iconMenu.close();
    }
    (browser->*getAssetBrowserAccess(BrowserContextAccess()))(browser);
    IAUX_EXPECT_TRUE(menu.isOpen());
    menu.close();

    engineTree->setSelectedItemPaths({engineTextures});
    IAUX_EXPECT_TRUE(projectTree->getSelectedItemPaths() == std::vector<iItemPath>{projectTextures});
    IAUX_EXPECT_TRUE(engineTree->getSelectedItemPaths() == std::vector<iItemPath>{engineTextures});
    IAUX_EXPECT_TRUE(projectTree->isExpanded(projectTextures));
    IAUX_EXPECT_FALSE(engineTree->isExpanded(engineTextures));

    UserControlResourceIcon *engineIcon = findIcon(grid, engineTexture);
    IAUX_EXPECT_TRUE(engineIcon != nullptr);
    IAUX_EXPECT_TRUE(findIcon(grid, projectTexture) == nullptr);
    if (engineIcon != nullptr)
    {
        (engineIcon->*getAssetBrowserAccess(IconContextAccess()))(engineIcon);
        IAUX_EXPECT_FALSE((engineIcon->*getAssetBrowserAccess(IconMenuAccess())).isOpen());
    }
    (browser->*getAssetBrowserAccess(BrowserContextAccess()))(browser);
    IAUX_EXPECT_FALSE(menu.isOpen());

    (browser->*getAssetBrowserAccess(ToggleAccess()))(nullptr);
    IAUX_EXPECT_TRUE(findIcon(grid, engineTexture) != nullptr);
    const size_t entries = resources.getDictionaryResourceIDs().size();
    for (auto child : grid->getChildren())
    {
        auto icon = dynamic_cast<UserControlResourceIcon *>(child);
        if (icon != nullptr)
        {
            (icon->*getAssetBrowserAccess(IconContextAccess()))(icon);
            IAUX_EXPECT_FALSE((icon->*getAssetBrowserAccess(IconMenuAccess())).isOpen());
        }
    }
    IAUX_EXPECT_EQUAL(resources.getDictionaryResourceIDs().size(), entries);

    projectTree->setSelectedItemPaths({projectTextures});
    IAUX_EXPECT_TRUE(findIcon(grid, projectTexture) != nullptr);
    IAUX_EXPECT_TRUE(engineTree->getSelectedItemPaths() == std::vector<iItemPath>{engineTextures});

    const iResourceID engineMaterial = resources.getResourceID("igor_material_default");
    UserControlResourceMaterial *engineProperties = new UserControlResourceMaterial(engineMaterial);
    engineProperties->onInit();
    engineProperties->updateWriteProtection();
    engineProperties->UserControlResource::onUpdateUI();
    std::vector<iWidgetLineTextEdit *> edits;
    collectLineEdits(engineProperties, edits);
    IAUX_EXPECT_EQUAL(edits.size(), (size_t)4);
    if (edits.size() == 4)
    {
        IAUX_EXPECT_FALSE(edits[3]->isEnabled());
        IAUX_EXPECT_TRUE(edits[3]->isWriteProtected());
        IAUX_EXPECT_TRUE(edits[3]->getText() == iaString("igor_material_default"));
    }

    iMaterialPtr material = resources.loadResource<iMaterial>(engineMaterial);
    const float32 shininess = material->getShininess();
    material->setShininess(shininess + 3.0f);
    engineProperties->onUpdateResource();
    IAUX_EXPECT_NEAR(material->getShininess(), shininess + 3.0f, 1e-5);
    material->setShininess(shininess);
    material.reset();
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    delete engineProperties;
    iProject::getInstance().unload();
    browser->close();
    delete browser;
    (iWidgetManager::getInstance().*getAssetBrowserAccess(FlushAccess()))();
    resources.removeSearchPath(dataPath);
    std::filesystem::remove_all(project);
}

IAUX_TEST(AssetBrowserTests, ProjectFolderOperationsUpdateResourceDictionary)
{
    const int subprocessResult = runAssetBrowserTestSubprocess("AssetBrowserTests.ProjectFolderOperationsUpdateResourceDictionary");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    ensureModule<iTimer>();
    ensureModule<iConfig>();
    ensureModule<iResourceManager>();
    ensureModule<iScriptEngine>();
    ensureModule<iTaskManager>();
    ensureModule<iFilesystem>();
    ensureModule<iEntitySystemModule>();
    ensureModule<iProject>();

    auto &resources = iResourceManager::getInstance();
    std::filesystem::path buildDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (buildDir != buildDir.parent_path() && !std::filesystem::exists(buildDir / "data" / "igor_resource_dictionary.json"))
    {
        buildDir = buildDir.parent_path();
    }
    const std::filesystem::path data = buildDir / "data";
    const iaString dataPath(data.string().c_str());
    resources.setLoadMode(iResourceManagerLoadMode::Synchronized);
    resources.addSearchPath(dataPath);
    resources.clearResourceDictionary();

    const std::filesystem::path project = std::filesystem::temp_directory_path() / ("igor_asset_folders_" + std::to_string(getpid()));
    std::filesystem::remove_all(project);
    std::filesystem::copy(data / "projects" / "default", project, std::filesystem::copy_options::recursive);
    std::filesystem::create_directories(project / "textures" / "nested");
    std::filesystem::create_directories(project / "textures_other");
    std::filesystem::copy_file(data / "textures" / "white.png", project / "textures" / "a.png");
    std::filesystem::copy_file(data / "textures" / "white.png", project / "textures" / "nested" / "b.png");
    std::filesystem::copy_file(data / "textures" / "white.png", project / "textures_other" / "c.png");
    {
        std::ofstream dictionary(project / "resource_dictionary.json");
        dictionary << "[{\"id\":\"1111-2222-3333-4531\",\"source\":\"textures/a.png\",\"alias\":\"folder_a\"},"
                   << "{\"id\":\"1111-2222-3333-4532\",\"source\":\"textures/nested/b.png\"},"
                   << "{\"id\":\"1111-2222-3333-4533\",\"source\":\"textures_other/c.png\"},"
                   << "{\"id\":\"1111-2222-3333-4534\",\"source\":\"textures/missing.png\"}]";
    }

    iProject::getInstance().load(iaString((project / "project_config.project").string().c_str()), iProject::iMode::Edit);
    const iaString root(project.string().c_str());
    iaString error;

    IAUX_EXPECT_TRUE(AssetBrowserFolders::create(root, "", "created", error));
    IAUX_EXPECT_TRUE(std::filesystem::is_directory(project / "created"));
    IAUX_EXPECT_TRUE(AssetBrowserFolders::create(root, "created", "child", error));
    IAUX_EXPECT_TRUE(std::filesystem::is_directory(project / "created" / "child"));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::create(root, "", "created", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::create(root, "does_not_exist", "child", error));

    const std::vector<iaString> invalid = {"", " ", ".", "..", "../outside", "a/b", "/tmp", iaString((std::string("a") + char(92) + "b").c_str()), iaString((std::string("line") + char(10) + "break").c_str())};
    for (const auto &name : invalid)
    {
        IAUX_EXPECT_FALSE(AssetBrowserFolders::isValidName(name));
        IAUX_EXPECT_FALSE(AssetBrowserFolders::create(root, "", name, error));
        IAUX_EXPECT_FALSE(AssetBrowserFolders::rename(root, "textures", name, error));
    }
    IAUX_EXPECT_FALSE(AssetBrowserFolders::create(root, "..", "outside", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::rename(root, "", "renamed_root", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::remove(root, "", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::remove(root, "..", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::rename(root, "textures", "textures_other", error));
    IAUX_EXPECT_TRUE(std::filesystem::is_directory(project));
    IAUX_EXPECT_TRUE(std::filesystem::is_directory(project / "textures"));

    std::filesystem::create_directory_symlink(data, project / "linked");
    IAUX_EXPECT_FALSE(AssetBrowserFolders::remove(root, "linked", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::rename(root, "linked", "linked_renamed", error));
    IAUX_EXPECT_FALSE(AssetBrowserFolders::create(root, "linked", "child", error));
    IAUX_EXPECT_TRUE(std::filesystem::is_directory(data));

    const iResourceID a("1111-2222-3333-4531");
    const iResourceID b("1111-2222-3333-4532");
    const iResourceID c("1111-2222-3333-4533");
    const iResourceID missing("1111-2222-3333-4534");
    iTexturePtr loaded = resources.loadResource<iTexture>(a);

    IAUX_EXPECT_TRUE(AssetBrowserFolders::rename(root, "textures", "images", error));
    IAUX_EXPECT_FALSE(std::filesystem::exists(project / "textures"));
    IAUX_EXPECT_TRUE(std::filesystem::exists(project / "images" / "nested" / "b.png"));
    IAUX_EXPECT_TRUE(resources.getFilename(a) == iaString("images/a.png"));
    IAUX_EXPECT_TRUE(resources.getFilename(b) == iaString("images/nested/b.png"));
    IAUX_EXPECT_TRUE(resources.getFilename(missing) == iaString("images/missing.png"));
    IAUX_EXPECT_TRUE(resources.getFilename(c) == iaString("textures_other/c.png"));
    IAUX_EXPECT_TRUE(resources.getResourceID("folder_a") == a);
    IAUX_EXPECT_TRUE(resources.getResourceID("images/a.png") == a);
    if (loaded != nullptr)
    {
        IAUX_EXPECT_TRUE(loaded->getSource() == iaString("images/a.png"));
    }
    IAUX_EXPECT_TRUE(iProject::getInstance().isModified());

    const auto readDictionary = [&]()
    {
        std::ifstream stream(project / "resource_dictionary.json");
        return std::string((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    };
    IAUX_EXPECT_TRUE(readDictionary().find("textures/a.png") != std::string::npos);

    IAUX_EXPECT_TRUE(AssetBrowserFolders::rename(root, "images/nested", "deeper", error));
    IAUX_EXPECT_TRUE(resources.getFilename(b) == iaString("images/deeper/b.png"));

    loaded.reset();
    std::filesystem::create_directory_symlink(project / "textures_other", project / "images" / "link");
    IAUX_EXPECT_TRUE(AssetBrowserFolders::remove(root, "images", error));
    IAUX_EXPECT_FALSE(std::filesystem::exists(project / "images"));
    IAUX_EXPECT_TRUE(std::filesystem::exists(project / "textures_other" / "c.png"));
    IAUX_EXPECT_TRUE(resources.getFilename(a).isEmpty());
    IAUX_EXPECT_TRUE(resources.getFilename(b).isEmpty());
    IAUX_EXPECT_TRUE(resources.getFilename(missing).isEmpty());
    IAUX_EXPECT_TRUE(resources.getFilename(c) == iaString("textures_other/c.png"));
    IAUX_EXPECT_TRUE(resources.getResourceID("igor_texture_checker") != iResourceID(IGOR_INVALID_ID));
    IAUX_EXPECT_TRUE(iProject::getInstance().isModified());

    iProject::getInstance().save();
    IAUX_EXPECT_TRUE(readDictionary().find("images/") == std::string::npos);
    IAUX_EXPECT_TRUE(readDictionary().find("textures/a.png") == std::string::npos);
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    iProject::getInstance().unload();
    resources.removeSearchPath(dataPath);
    std::filesystem::remove_all(project);
}
