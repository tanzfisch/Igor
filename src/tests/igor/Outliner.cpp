#include <iaux/test/iaTest.h>

#include <igor/data/iAny.h>
#include <igor/entities/components/iTransformComponent.h>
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


namespace
{
    struct OutlinerCreateTestFixture
    {
        std::filesystem::path _projectFolder = std::filesystem::temp_directory_path() / "igor_outliner_create_test_project";
        uint32 _previousErrors = 0;
        iEntityScenePtr _scene = nullptr;
        iEntityPtr _parent = nullptr;
        iEntityPtr _other = nullptr;
        Outliner *_outliner = nullptr;
        bool &_ok;

        OutlinerCreateTestFixture(bool &ok)
            : _ok(ok)
        {
            createModules();
            _previousErrors = iaux::iaConsole::getInstance().getErrors();
            std::filesystem::remove_all(_projectFolder);
            std::filesystem::create_directories(_projectFolder);
            {
                std::ofstream projectFile(_projectFolder / "project_config.project");
                projectFile << "{ \"projectName\": \"Outliner Create Test\" }";
            }
            iProject::getInstance().load(iaString((_projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
            _scene = iProject::getInstance().getRootScene();
            _parent = _scene->createEntity("parent");
            _other = _scene->createEntity("other");
            (_scene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
            _outliner = new Outliner();
            _outliner->open();
            refresh();
        }

        ~OutlinerCreateTestFixture()
        {
            delete _outliner;
            (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();
            iProject::getInstance().unload();
            std::filesystem::remove_all(_projectFolder);
            iaux::iaConsole::getInstance().*getOutlinerTestAccess(OutlinerTestConsoleErrors()) = _previousErrors;
        }

        void refresh()
        {
            (_scene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
            (_outliner->*getOutlinerTestAccess(OutlinerTestRefresh()))();
        }

        iUserControlTreeViewPtr tree() const
        {
            return _outliner->*getOutlinerTestAccess(OutlinerTestTreeView());
        }

        void openOn(const iaString &name)
        {
            iWidgetPtr item = findVisibleOutlinerItem(_outliner, name);
            IAUX_EXPECT_TRUE(item != nullptr);
            if (item != nullptr)
            {
                item->getContextMenuEvent()(item);
            }
        }

        void openOnEmptySpace()
        {
            for (auto child : tree()->getChildren())
            {
                if (child->getWidgetType() == iWidgetType::iWidgetScroll)
                {
                    child->getContextMenuEvent()(child);
                }
            }
        }
    };

    iWidgetPtr findOpenOutlinerMenu()
    {
        std::vector<iDialogPtr> dialogs;
        (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestActiveDialogs()))(dialogs, true);
        for (const auto dialog : dialogs)
        {
            if (dialog->getWidgetType() == iWidgetType::iDialogMenu && dialog->isOpen())
            {
                return dialog;
            }
        }
        return nullptr;
    }

    std::vector<iWidgetButtonPtr> outlinerMenuButtons(iWidgetPtr menu)
    {
        std::vector<iWidgetButtonPtr> result;
        if (menu != nullptr)
        {
            for (auto layout : menu->getChildren())
            {
                for (auto child : layout->getChildren())
                {
                    if (child->getWidgetType() == iWidgetType::iWidgetButton)
                    {
                        result.push_back(static_cast<iWidgetButtonPtr>(child));
                    }
                }
            }
        }
        return result;
    }

    void createEmptyEntityFromMenu(OutlinerCreateTestFixture &fixture, iEntityPtr expectedParent)
    {
        bool &_ok = fixture._ok;
        auto buttons = outlinerMenuButtons(findOpenOutlinerMenu());
        bool first = !buttons.empty() && buttons.front()->getText() == "Create Entity";
        IAUX_EXPECT_TRUE(first);
        if (!first)
        {
            return;
        }

        IAUX_EXPECT_TRUE(buttons.front()->isEnabled());
        if (buttons.size() > 1)
        {
            IAUX_EXPECT_TRUE(buttons[1]->getText() == "Create Sky Box");
        }

        iEntityPtr parent = expectedParent;
        const size_t before = parent->getChildren().size();
        buttons.front()->getClickEvent()(buttons.front());
        (fixture._scene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();

        IAUX_EXPECT_EQUAL(parent->getChildren().size(), before + 1);
        const auto &selection = fixture._scene->getSelection();
        IAUX_EXPECT_EQUAL(selection.size(), (size_t)1);
        if (selection.size() == 1)
        {
            iEntityPtr created = fixture._scene->getEntity(selection[0]);
            IAUX_EXPECT_TRUE(created != nullptr);
            if (created != nullptr)
            {
                IAUX_EXPECT_TRUE(created != fixture._parent && created != fixture._other);
                const iEntityPtr actualParent = created->getParent() != nullptr ? created->getParent() : fixture._scene->getRootEntity();
                IAUX_EXPECT_TRUE(actualParent == expectedParent);
                IAUX_EXPECT_TRUE(created->isLocallyActive());
                IAUX_EXPECT_EQUAL(created->getComponentTypes().size(), (size_t)1);
                IAUX_EXPECT_TRUE(created->getComponent<iTransformComponent>() != nullptr);
            }
        }
        fixture.refresh();
    }
}

IAUX_TEST(OutlinerTests, CreateEmptyEntityUnderClickedEntity)
{
    OutlinerCreateTestFixture fixture(_ok);
    fixture.tree()->setSelectedItemPaths({iItemPath(fixture._other->getIDPath().toString())});
    fixture.openOn("parent");
    createEmptyEntityFromMenu(fixture, fixture._parent);
}

IAUX_TEST(OutlinerTests, CreateEmptyEntityUnderClickedEntityWithMultipleSelection)
{
    OutlinerCreateTestFixture fixture(_ok);
    fixture.tree()->setSelectedItemPaths({iItemPath(fixture._other->getIDPath().toString()), iItemPath(fixture._parent->getIDPath().toString())});
    fixture.openOn("parent");
    createEmptyEntityFromMenu(fixture, fixture._parent);
}

IAUX_TEST(OutlinerTests, CreateEmptyEntityAtRootFromEmptySpace)
{
    OutlinerCreateTestFixture fixture(_ok);
    fixture.tree()->setSelectedItemPaths({iItemPath(fixture._parent->getIDPath().toString())});
    fixture.openOnEmptySpace();
    createEmptyEntityFromMenu(fixture, fixture._scene->getRootEntity());
}

IAUX_TEST(OutlinerTests, CreateEmptyEntityIsDisabledForWriteProtectedParent)
{
    OutlinerCreateTestFixture fixture(_ok);
    WriteProtection::getInstance().toggle(fixture._parent);
    fixture.openOn("parent");
    auto buttons = outlinerMenuButtons(findOpenOutlinerMenu());
    const bool first = !buttons.empty() && buttons.front()->getText() == "Create Entity";
    IAUX_EXPECT_TRUE(first);
    if (first)
    {
        IAUX_EXPECT_FALSE(buttons.front()->isEnabled());
    }
}


#include "../../tools/mica/src/MainDialog.cpp"

namespace
{
    struct OutlinerTestCreateMenu
    {
        typedef void (MainDialog::*type)(iWidgetMenuPtr);
        friend type getOutlinerTestAccess(OutlinerTestCreateMenu);
    };
    template struct OutlinerTestAccess<OutlinerTestCreateMenu, &MainDialog::onCreateMenuOpen>;

    struct OutlinerTestWidgetEnabled
    {
        typedef bool iWidget::*type;
        friend type getOutlinerTestAccess(OutlinerTestWidgetEnabled);
    };
    template struct OutlinerTestAccess<OutlinerTestWidgetEnabled, &iWidget::_enabled>;

    void findMainMenus(iWidgetPtr widget, const iaString &title, std::vector<iWidgetMenuPtr> &result)
    {
        if (widget->getWidgetType() == iWidgetType::iWidgetMenu)
        {
            iWidgetMenuPtr menu = static_cast<iWidgetMenuPtr>(widget);
            if (menu->getTitle() == title)
            {
                result.push_back(menu);
            }
        }
        for (auto child : widget->getChildren())
        {
            findMainMenus(child, title, result);
        }
    }
}

IAUX_TEST(OutlinerTests, MainMenuCreatesEmptyEntity)
{
    OutlinerCreateTestFixture fixture(_ok);
    MainDialog *main = new MainDialog();

    std::vector<iWidgetMenuPtr> menus;
    findMainMenus(main, "Create", menus);
    IAUX_EXPECT_EQUAL(menus.size(), (size_t)1);

    if (menus.size() == 1)
    {
        iWidgetMenuPtr menu = menus[0];
        fixture._scene->setSelection({fixture._parent->getID()});
        (main->*getOutlinerTestAccess(OutlinerTestCreateMenu()))(menu);
        auto buttons = outlinerMenuButtons(menu->getDialogMenu());
        IAUX_EXPECT_EQUAL(buttons.size(), (size_t)1);
        if (!buttons.empty())
        {
            IAUX_EXPECT_TRUE(buttons[0]->getText() == "Create Entity");
            IAUX_EXPECT_TRUE(buttons[0]->*getOutlinerTestAccess(OutlinerTestWidgetEnabled()));
            buttons[0]->getClickEvent()(buttons[0]);
            IAUX_EXPECT_EQUAL(fixture._parent->getChildren().size(), (size_t)1);
        }

        fixture._scene->clearSelection();
        const size_t rootChildren = fixture._scene->getRootEntity()->getChildren().size();
        (main->*getOutlinerTestAccess(OutlinerTestCreateMenu()))(menu);
        buttons = outlinerMenuButtons(menu->getDialogMenu());
        IAUX_EXPECT_EQUAL(buttons.size(), (size_t)1);
        if (!buttons.empty())
        {
            buttons[0]->getClickEvent()(buttons[0]);
            IAUX_EXPECT_EQUAL(fixture._scene->getRootEntity()->getChildren().size(), rootChildren + 1);
        }

        delete main;
        main = nullptr;
    }

    if (main != nullptr)
    {
        delete main;
    }
}

IAUX_TEST(OutlinerTests, MainMenuDisablesCreateEntityWithoutProject)
{
    createModules();
    MainDialog *main = new MainDialog();
    std::vector<iWidgetMenuPtr> menus;
    findMainMenus(main, "Create", menus);
    IAUX_EXPECT_EQUAL(menus.size(), (size_t)1);
    if (menus.size() == 1)
    {
        (main->*getOutlinerTestAccess(OutlinerTestCreateMenu()))(menus[0]);
        auto buttons = outlinerMenuButtons(menus[0]->getDialogMenu());
        IAUX_EXPECT_EQUAL(buttons.size(), (size_t)1);
        if (!buttons.empty())
        {
            IAUX_EXPECT_TRUE(buttons[0]->getText() == "Create Entity");
            IAUX_EXPECT_FALSE(buttons[0]->*getOutlinerTestAccess(OutlinerTestWidgetEnabled()));
        }
    }
    delete main;
    (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();
}

IAUX_TEST(OutlinerTests, ContextMenuBesideEntityRowUsesThatEntity)
{
    OutlinerCreateTestFixture fixture(_ok);
    iWidgetPtr item = findVisibleOutlinerItem(fixture._outliner, "parent");
    IAUX_EXPECT_TRUE(item != nullptr);
    if (item != nullptr && item->getParent() != nullptr)
    {
        iWidgetPtr row = item->getParent();
        row->getContextMenuEvent()(row);
        createEmptyEntityFromMenu(fixture, fixture._parent);
    }
}
