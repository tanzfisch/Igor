#include <iaux/test/iaTest.h>

#include <igor/data/iAny.h>
#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/project/iProject.h>
#include <igor/system/iTimer.h>
#include <igor/system/iMouse.h>
#include <igor/system/iClipboard.h>
#include <igor/ui/actions/iActionManager.h>
#include <igor/system/iKeyboard.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidget.h>

#include <iaux/math/iaRandom.h>
#include <iaux/system/iaConsole.h>

#include <filesystem>
#include <fstream>
#include <set>

// the outliner lives in mica, which is an executable, so compile it into this test directly
#include "../../tools/mica/src/outliner/Outliner.cpp"

using namespace igor;

namespace
{
    // refresh, deletion and dialog lists are private, explicit instantiation lets us take their addresses
    struct OutlinerTestRefresh
    {
        typedef void (iWidget::*type)();
        friend type getOutlinerTestAccess(OutlinerTestRefresh);
    };

    struct OutlinerTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getOutlinerTestAccess(OutlinerTestFlushDeleteQueue);
    };

    struct OutlinerTestActiveDialogs
    {
        typedef void (iWidgetManager::*type)(std::vector<iDialogPtr> &, bool);
        friend type getOutlinerTestAccess(OutlinerTestActiveDialogs);
    };

    struct OutlinerTestFlushQueues
    {
        typedef void (iEntityScene::*type)();
        friend type getOutlinerTestAccess(OutlinerTestFlushQueues);
    };

    template <typename Tag, typename Tag::type Member>
    struct OutlinerTestAccess
    {
        friend typename Tag::type getOutlinerTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct OutlinerTestAccess<OutlinerTestRefresh, &iWidget::onRefresh>;
    template struct OutlinerTestAccess<OutlinerTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;
    template struct OutlinerTestAccess<OutlinerTestActiveDialogs, &iWidgetManager::getActiveDialogs>;
    template struct OutlinerTestAccess<OutlinerTestFlushQueues, &iEntityScene::flushQueues>;

    struct OutlinerTestConsoleErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getOutlinerTestAccess(OutlinerTestConsoleErrors);
    };

    template struct OutlinerTestAccess<OutlinerTestConsoleErrors, &iaux::iaConsole::_errors>;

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
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
        }
        if (!iActionManager::isInstantiated())
        {
            iActionManager::createInstance();
        }
        if (!iClipboard::isInstantiated())
        {
            iClipboard::createInstance();
        }
        if (!iMouse::isInstantiated())
        {
            iMouse::createInstance();
        }
        if (!iKeyboard::isInstantiated())
        {
            iKeyboard::createInstance();
        }
    }

    /*! collects all widgets below the given widget that carry an item path as user data
     */
    void collectItemWidgets(iWidgetPtr widget, std::vector<iWidgetPtr> &result)
    {
        const iAny &userData = widget->getUserData();
        if (userData.hasValue() && userData.getType() == iAnyType::iItemPath)
        {
            result.push_back(widget);
        }

        for (const auto child : widget->getChildren())
        {
            collectItemWidgets(child, result);
        }
    }

    uint32 countOpenMenus()
    {
        std::vector<iDialogPtr> dialogs;
        (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestActiveDialogs()))(dialogs, true);

        uint32 count = 0;
        for (const auto dialog : dialogs)
        {
            if (dialog->getWidgetType() == iWidgetType::iDialogMenu && dialog->isOpen())
            {
                count++;
            }
        }
        return count;
    }
}

IAUX_TEST(OutlinerTests, ContextMenuOnEntityOpensMenu)
{
    createModules();
    const uint32 previousErrors = iaux::iaConsole::getInstance().getErrors();

    const std::filesystem::path projectFolder = std::filesystem::temp_directory_path() / "igor_outliner_test_project";
    std::filesystem::remove_all(projectFolder);
    std::filesystem::create_directories(projectFolder);
    {
        std::ofstream projectFile(projectFolder / "project_config.project");
        projectFile << "{ \"projectName\": \"Outliner Test\" }";
    }

    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);

    auto projectScene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(projectScene != nullptr);

    iEntityPtr entity = projectScene->createEntity("entity");
    entity->setParent(projectScene->getRootEntity());
    (projectScene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();

    Outliner *outliner = new Outliner();
    outliner->open();

    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();

    std::vector<iWidgetPtr> itemWidgets;
    collectItemWidgets(outliner, itemWidgets);
    IAUX_EXPECT_EQUAL(itemWidgets.size(), (size_t)1);

    if (!itemWidgets.empty())
    {
        const uint32 menusBefore = countOpenMenus();
        itemWidgets[0]->getContextMenuEvent()(itemWidgets[0]);
        const uint32 menusAfter = countOpenMenus();

        IAUX_EXPECT_EQUAL(menusAfter, menusBefore + 1);
    }

    delete outliner;
    (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();

    iProject::getInstance().unload();
    std::filesystem::remove_all(projectFolder);
    iaux::iaConsole::getInstance().*getOutlinerTestAccess(OutlinerTestConsoleErrors()) = previousErrors;
}

namespace
{
    struct OutlinerTestTreeView
    {
        typedef iUserControlTreeViewPtr Outliner::*type;
        friend type getOutlinerTestAccess(OutlinerTestTreeView);
    };

    template struct OutlinerTestAccess<OutlinerTestTreeView, &Outliner::_treeView>;

    iWidgetPtr findVisibleOutlinerItem(iWidgetPtr widget, const iaString &text)
    {
        if (!widget->isVisible())
        {
            return nullptr;
        }

        if (widget->getWidgetType() == iWidgetType::iWidgetButton)
        {
            iWidgetButtonPtr button = static_cast<iWidgetButtonPtr>(widget);
            if (button->getUserData().hasValue() &&
                button->getUserData().getType() == iAnyType::iItemPath &&
                button->getText() == text)
            {
                return button;
            }
        }

        for (const auto child : widget->getChildren())
        {
            iWidgetPtr result = findVisibleOutlinerItem(child, text);
            if (result != nullptr)
            {
                return result;
            }
        }

        return nullptr;
    }
}

IAUX_TEST(OutlinerTests, InactiveEntitiesAreShown)
{
    createModules();
    const uint32 previousErrors = iaux::iaConsole::getInstance().getErrors();

    const std::filesystem::path projectFolder = std::filesystem::temp_directory_path() / "igor_outliner_inactive_test_project";
    std::filesystem::remove_all(projectFolder);
    std::filesystem::create_directories(projectFolder);
    {
        std::ofstream projectFile(projectFolder / "project_config.project");
        projectFile << "{ \"projectName\": \"Outliner Inactive Test\" }";
    }

    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);

    auto projectScene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(projectScene != nullptr);

    iEntityPtr scene = projectScene->createEntity("scene");
    scene->setParent(projectScene->getRootEntity());
    iEntityPtr inactiveScene = projectScene->createEntity("inactive scene");
    inactiveScene->setParent(projectScene->getRootEntity());
    iEntityPtr parent = projectScene->createEntity("parent");
    parent->setParent(scene);
    iEntityPtr inactiveChild = projectScene->createEntity("inactive child");
    inactiveChild->setParent(parent);
    iEntityPtr inactiveSibling = projectScene->createEntity("inactive sibling");
    inactiveSibling->setParent(scene);
    (projectScene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();

    inactiveScene->setActive(false);
    inactiveChild->setActive(false);
    inactiveSibling->setActive(false);

    Outliner *outliner = new Outliner();
    outliner->open();
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();

    iUserControlTreeViewPtr treeView = outliner->*getOutlinerTestAccess(OutlinerTestTreeView());

    IAUX_EXPECT_TRUE(findVisibleOutlinerItem(outliner, "inactive scene") != nullptr);

    IAUX_EXPECT_TRUE(findVisibleOutlinerItem(outliner, "scene") != nullptr);
    IAUX_EXPECT_TRUE(findVisibleOutlinerItem(outliner, "inactive sibling") != nullptr);

    treeView->setExpanded(iItemPath(parent->getIDPath().toString()), true);
    IAUX_EXPECT_TRUE(findVisibleOutlinerItem(outliner, "inactive child") != nullptr);

    // deactivating an existing entity must not remove it from the tree
    inactiveSibling->setActive(true);
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();
    inactiveSibling->setActive(false);
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();
    IAUX_EXPECT_TRUE(findVisibleOutlinerItem(outliner, "inactive sibling") != nullptr);

    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)5);

    delete outliner;
    (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();

    iProject::getInstance().unload();
    std::filesystem::remove_all(projectFolder);
    iaux::iaConsole::getInstance().*getOutlinerTestAccess(OutlinerTestConsoleErrors()) = previousErrors;
}


IAUX_TEST(OutlinerTests, ClickingTerrainAfterBlocksStreamSelectsTerrain)
{
    createModules();

    const uint32 previousErrors = iaux::iaConsole::getInstance().getErrors();

    const std::filesystem::path projectFolder = std::filesystem::temp_directory_path() / "igor_outliner_selection_test_project";
    std::filesystem::remove_all(projectFolder);
    std::filesystem::create_directories(projectFolder);
    {
        std::ofstream projectFile(projectFolder / "project_config.project");
        projectFile << "{ \"projectName\": \"Outliner Selection Test\" }";
    }

    iProject::getInstance().load(iaString((projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);

    auto projectScene = iProject::getInstance().getRootScene();
    IAUX_EXPECT_TRUE(projectScene != nullptr);

    iEntityPtr scene = projectScene->createEntity("main");
    scene->setParent(projectScene->getRootEntity());

    iaRandom::setSeed(4242);
    const iEntityID savedTerrainID;

    iEntityPtr terrain = projectScene->createEntity("terrain", savedTerrainID);
    terrain->setParent(scene);

    Outliner *outliner = new Outliner();
    outliner->open();
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();

    iUserControlTreeViewPtr treeView = outliner->*getOutlinerTestAccess(OutlinerTestTreeView());
    const iItemPath terrainPath(terrain->getIDPath().toString());
    treeView->setExpanded(terrainPath, true);

    iaRandom::setSeed(4242);
    std::vector<iEntityPtr> blocks;
    for (int i = 0; i < 200; ++i)
    {
        iEntityPtr block = i == 1
                               ? projectScene->createEntity(terrain, false)
                               : projectScene->createEntity(iaString("voxel_block_") + iaString::toString(i));
        if (i == 1)
        {
            block->setName("voxel_block_copy");
        }
        block->setParent(terrain);
        blocks.push_back(block);

        if (i == 0)
        {
            iaRandom::setSeed(4242);
        }

        if (i % 20 == 0)
        {
            (projectScene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
            (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();
        }
    }

    (projectScene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();

    IAUX_EXPECT_TRUE(terrain->getID() == savedTerrainID);
    std::set<uint64> ids;
    ids.insert(static_cast<uint64>(terrain->getID()));
    for (auto block : blocks)
    {
        IAUX_EXPECT_TRUE(ids.insert(static_cast<uint64>(block->getID())).second);
    }

    treeView->setVerticalScroll(0.5f);
    std::vector<iWidgetPtr> visible;
    collectItemWidgets(outliner, visible);

    iWidgetPtr blockWidget = nullptr;
    for (auto widget : visible)
    {
        if (widget->isVisible() && widget->getParent() != nullptr && widget->getParent()->isVisible())
        {
            blockWidget = widget;
            break;
        }
    }
    IAUX_EXPECT_TRUE(blockWidget != nullptr);
    if (blockWidget != nullptr)
    {
        const iaString blockName = static_cast<iWidgetButtonPtr>(blockWidget)->getText();
        blockWidget->getClickEvent()(blockWidget);
        IAUX_EXPECT_EQUAL(projectScene->getSelection().size(), (size_t)1);
        if (projectScene->getSelection().size() == 1)
        {
            auto selected = projectScene->getEntity(projectScene->getSelection()[0]);
            IAUX_EXPECT_TRUE(selected != nullptr && selected->getName() == blockName);
        }
    }

    treeView->setVerticalScroll(0.0f);

    for (int i = 150; i < 160; ++i)
    {
        projectScene->destroyEntity(blocks[i]);
    }
    (projectScene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();

    iWidgetPtr terrainWidget = findVisibleOutlinerItem(outliner, "terrain");
    IAUX_EXPECT_TRUE(terrainWidget != nullptr);
    if (terrainWidget != nullptr)
    {
        terrainWidget->getClickEvent()(terrainWidget);
        IAUX_EXPECT_TRUE(terrainWidget->isSelected());
        IAUX_EXPECT_EQUAL(projectScene->getSelection().size(), (size_t)1);
        if (projectScene->getSelection().size() == 1)
        {
            IAUX_EXPECT_TRUE(projectScene->getEntity(projectScene->getSelection()[0]) == terrain);
        }
    }

    (outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();
    terrainWidget = findVisibleOutlinerItem(outliner, "terrain");
    IAUX_EXPECT_TRUE(terrainWidget != nullptr && terrainWidget->isSelected());
    IAUX_EXPECT_TRUE(projectScene->getSelection().size() == 1 &&
                     projectScene->getEntity(projectScene->getSelection()[0]) == terrain);

    const iWidgetID treeViewID = treeView->getID();
    delete outliner;
    (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();

    iWidgetPtr remainingTree = iWidgetManager::getInstance().getWidget(treeViewID);
    if (remainingTree != nullptr)
    {
        iUserControlTreeViewPtr remaining = static_cast<iUserControlTreeViewPtr>(remainingTree);
        IAUX_EXPECT_EQUAL(remaining->getVisibleRowCount(), (size_t)0);
        remaining->refreshColumns();
        remaining->setVerticalScroll(0.5f);
    }

    iProject::getInstance().unload();
    std::filesystem::remove_all(projectFolder);
    iaux::iaConsole::getInstance().*getOutlinerTestAccess(OutlinerTestConsoleErrors()) = previousErrors;
}
