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
#include <algorithm>

#include "../../tools/mica/src/properties_editor/entities/components/UserControlComponentParticleSystem.h"
#include "../../tools/mica/src/properties_editor/entities/components/UserControlEmitterSelection.h"
#include <igor/events/iEventMouse.h>
#include <igor/ui/dialogs/iDialogDropDownMenu.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/ui/theme/iWidgetDefaultTheme.h>

namespace
{
    struct EmitterTestMouseMove
    {
        typedef void (iWidget::*type)(const iEventMouseMove &);
        friend type getOutlinerTestAccess(EmitterTestMouseMove);
    };
    struct EmitterTestMouseDown
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyDown &);
        friend type getOutlinerTestAccess(EmitterTestMouseDown);
    };
    struct EmitterTestMouseUp
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyUp &);
        friend type getOutlinerTestAccess(EmitterTestMouseUp);
    };
    struct EmitterTestItemPressed
    {
        typedef void (iUserControlTreeView::*type)(const iWidgetPtr);
        friend type getOutlinerTestAccess(EmitterTestItemPressed);
    };
    struct EmitterTestItemDrag
    {
        typedef void (iUserControlTreeView::*type)(const iWidgetPtr);
        friend type getOutlinerTestAccess(EmitterTestItemDrag);
    };
    template struct OutlinerTestAccess<EmitterTestMouseMove, &iWidget::onMouseMove>;
    template struct OutlinerTestAccess<EmitterTestMouseDown, &iWidget::onMouseKeyDown>;
    template struct OutlinerTestAccess<EmitterTestMouseUp, &iWidget::onMouseKeyUp>;
    template struct OutlinerTestAccess<EmitterTestItemPressed, &iUserControlTreeView::onItemPressed>;
    template struct OutlinerTestAccess<EmitterTestItemDrag, &iUserControlTreeView::onItemDrag>;

    struct EmitterTestEndDrag
    {
        typedef void (iWidgetManager::*type)();
        friend type getOutlinerTestAccess(EmitterTestEndDrag);
    };
    struct EmitterTestContent
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getOutlinerTestAccess(EmitterTestContent);
    };
    struct EmitterTestAlign
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getOutlinerTestAccess(EmitterTestAlign);
    };
    template struct OutlinerTestAccess<EmitterTestEndDrag, &iWidgetManager::endDrag>;
    template struct OutlinerTestAccess<EmitterTestContent, &iWidgetManager::traverseContentSize>;
    template struct OutlinerTestAccess<EmitterTestAlign, &iWidgetManager::traverseAlignment>;

    void emitterTestEndDrag()
    {
        (iWidgetManager::getInstance().*getOutlinerTestAccess(EmitterTestEndDrag()))();
    }

    void emitterTestLayout(iWidgetPtr widget, int32 x, int32 y, int32 width, int32 height)
    {
        auto &manager = iWidgetManager::getInstance();
        (manager.*getOutlinerTestAccess(EmitterTestContent()))(widget);
        (manager.*getOutlinerTestAccess(EmitterTestAlign()))(widget, x, y, width, height);
    }

    iaVector2f emitterTestCenter(iWidgetPtr widget)
    {
        return iaVector2f(widget->getActualPosX() + widget->getActualWidth() * 0.5f,
                          widget->getActualPosY() + widget->getActualHeight() * 0.5f);
    }

    void emitterTestMove(iWidgetPtr root, const iaVector2f &position)
    {
        iEventMouseMove move(nullptr, position, position);
        (root->*getOutlinerTestAccess(EmitterTestMouseMove()))(move);
        (root->*getOutlinerTestAccess(EmitterTestMouseMove()))(move);
    }

    void emitterTestClick(iWidgetPtr root, const iaVector2f &position)
    {
        emitterTestMove(root, position);
        iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, position);
        (root->*getOutlinerTestAccess(EmitterTestMouseDown()))(down);
        iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, position);
        (root->*getOutlinerTestAccess(EmitterTestMouseUp()))(up);
    }

    iDialogDropDownMenuPtr emitterTestDropDown()
    {
        std::vector<iDialogPtr> dialogs;
        (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestActiveDialogs()))(dialogs, true);
        for (auto dialog : dialogs)
        {
            if (dialog->getWidgetType() == iWidgetType::iDialogDropDownMenu && dialog->isOpen())
            {
                return static_cast<iDialogDropDownMenuPtr>(dialog);
            }
        }
        return nullptr;
    }

    struct EmitterTestFixture : public OutlinerCreateTestFixture
    {
        iResourceManagerLoadMode _previousLoadMode = iResourceManager::isInstantiated() ? iResourceManager::getInstance().getLoadMode() : iResourceManagerLoadMode::Synchronized;
        iWidgetThemePtr _previousTheme;
        iDialog *_dialog = nullptr;
        UserControlComponentParticleSystem *_control = nullptr;
        iEntityPtr _emitter = nullptr;
        iEntityPtr _inactiveEmitter = nullptr;
        iEntityPtr _particles = nullptr;
        iParticleSystemComponent *_system = nullptr;

        EmitterTestFixture(bool &ok, bool persistentScene = false)
            : OutlinerCreateTestFixture(ok)
        {
            auto &manager = iWidgetManager::getInstance();
            _previousTheme = manager.getTheme();
            manager.setTheme(std::make_shared<iWidgetDefaultTheme>(iTexturePtr()));

            if (persistentScene)
            {
                iProject::getInstance().unload();
                const auto example = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "examples" / "01_scripting";
                std::filesystem::copy(example, _projectFolder, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
                iResourceManager::getInstance().setLoadMode(iResourceManagerLoadMode::Synchronized);
                iProject::getInstance().load(iaString((_projectFolder / "project_config.project").string().c_str()), iProject::iMode::Edit);
                _scene = iProject::getInstance().getRootScene();
                for (auto rootChild : _scene->getRootEntity()->getChildren())
                {
                    auto prefab = rootChild->getComponent<iPrefabComponent>();
                    if (prefab != nullptr)
                    {
                        _parent = rootChild;
                    }
                }
                (_scene->*getOutlinerTestAccess(OutlinerTestFlushQueues()))();
                _other = _scene->createEntity("other");
                _other->setParent(_parent);
            }

            _emitter = _scene->createEntity("smoke");
            _emitter->setParent(_parent);
            _emitter->addComponent(new iParticleEmitterComponent());

            _inactiveEmitter = _scene->createEntity("fire");
            _inactiveEmitter->setParent(_parent);
            _inactiveEmitter->addComponent(new iParticleEmitterComponent());
            _inactiveEmitter->setActive(false);

            _particles = _scene->createEntity("particles");
            _particles->setParent(_parent);
            _system = _particles->addComponent(new iParticleSystemComponent());
            refresh();

            _dialog = new iDialog();
            _dialog->open();
            _control = new UserControlComponentParticleSystem(_scene->getID(), _particles->getID(), _dialog);
            _control->onInit();
            _control->onUpdateUI();
            frame();
        }

        ~EmitterTestFixture()
        {
            emitterTestEndDrag();
            auto dropDown = emitterTestDropDown();
            if (dropDown != nullptr)
            {
                dropDown->close();
                iWidgetManager::getInstance().onUpdate();
            }
            _dialog->removeWidget(_control);
            delete _control;
            delete _dialog;
            (iWidgetManager::getInstance().*getOutlinerTestAccess(OutlinerTestFlushDeleteQueue()))();
            iWidgetManager::getInstance().setTheme(_previousTheme);
            iResourceManager::getInstance().setLoadMode(_previousLoadMode);
        }

        void frame()
        {
            auto &manager = iWidgetManager::getInstance();
            refresh();
            manager.onUpdate();
            _dialog->setPos(iaVector2f(900, 100));
            emitterTestLayout(_dialog, 900, 100, 700, 500);
        }

        UserControlEmitterSelection *selection() const
        {
            return _control->getEmitterSelection();
        }

        iDialogDropDownMenuPtr openList()
        {
            frame();
            emitterTestClick(_dialog, emitterTestCenter(selection()->getSelectBox()));
            auto dropDown = emitterTestDropDown();
            if (dropDown != nullptr)
            {
                for (auto child : dropDown->getChildren())
                {
                    for (auto entry : child->getChildren())
                    {
                        entry->setGrowingByContent(false);
                        entry->setMinWidth(200);
                        entry->setMinHeight(20);
                    }
                }
                dropDown->setMinWidth(250);
                emitterTestLayout(dropDown, 900, 600, 400, 400);
            }
            return dropDown;
        }

        bool pick(const iaString &label)
        {
            auto dropDown = openList();
            if (dropDown == nullptr || dropDown->getChildren().empty())
            {
                return false;
            }
            for (auto entry : dropDown->getChildren().front()->getChildren())
            {
                if (static_cast<iWidgetLabelPtr>(entry)->getText() == label)
                {
                    emitterTestClick(dropDown, emitterTestCenter(entry));
                    frame();
                    return !dropDown->isOpen();
                }
            }
            dropDown->close();
            frame();
            return false;
        }

        std::vector<iaString> listEntries()
        {
            std::vector<iaString> result;
            auto dropDown = openList();
            if (dropDown != nullptr)
            {
                if (!dropDown->getChildren().empty())
                {
                    for (auto entry : dropDown->getChildren().front()->getChildren())
                    {
                        result.push_back(static_cast<iWidgetLabelPtr>(entry)->getText());
                    }
                }
                dropDown->close();
                frame();
            }
            return result;
        }

        bool startOutlinerDrag(const iaString &name)
        {
            tree()->expandAll();
            refresh();
            iWidgetPtr item = findVisibleOutlinerItem(_outliner, name);
            if (item == nullptr)
            {
                return false;
            }
            (tree()->*getOutlinerTestAccess(EmitterTestItemPressed()))(item);
            (tree()->*getOutlinerTestAccess(EmitterTestItemDrag()))(item);
            return iWidgetManager::getInstance().inDrag();
        }

        iDragState dropOn(iWidgetPtr target)
        {
            auto &manager = iWidgetManager::getInstance();
            frame();
            const iaVector2f position = emitterTestCenter(target);
            emitterTestMove(_dialog, iaVector2f(-1000, -1000));
            emitterTestMove(_dialog, position);
            const iDragState state = manager.getDrag().getDragState();
            iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, position);
            (static_cast<iWidget *>(_dialog)->*getOutlinerTestAccess(EmitterTestMouseUp()))(up);
            emitterTestEndDrag();
            return state;
        }
    };

    bool containsLabel(const std::vector<iaString> &labels, const iaString &label)
    {
        return std::find(labels.begin(), labels.end(), label) != labels.end();
    }

    iDrag emitterTestDrag(const iEntityID &entity, const iEntitySceneID &scene)
    {
        iMimeData mime;
        mime.setEntityID(entity, scene);
        iDrag drag;
        drag.setMimeData(mime);
        return drag;
    }
}

IAUX_TEST(EmitterSelectionTests, CollectsOnlyEmittersOfTheScene)
{
    EmitterTestFixture f(_ok);
    iEntityScenePtr otherScene = iEntitySystemModule::getInstance().createScene("other emitter scene");
    iEntityPtr foreign = otherScene->createEntity("foreign");
    foreign->addComponent(new iParticleEmitterComponent());

    auto emitters = ParticleEmitterSelection::collect(f._scene);
    IAUX_EXPECT_EQUAL(emitters.size(), (size_t)2);
    if (emitters.size() == 2)
    {
        IAUX_EXPECT_TRUE(emitters[0] == f._inactiveEmitter);
        IAUX_EXPECT_TRUE(emitters[1] == f._emitter);
    }
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::collect(nullptr).empty());

    const iEntityID id = f._emitter->getID();
    const iaString label = iaString("smoke (") + id.toString() + iaString(")");
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::getLabel(f._scene, iEntityID::getInvalid()) == "None");
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::getLabel(f._scene, id) == label);
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::getLabel(f._scene, foreign->getID()) == iaString("missing (") + foreign->getID().toString() + iaString(")"));

    iEntityID parsed = iEntityID::getInvalid();
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::parse(f._scene, iaString(" \t") + id.toString() + iaString("\n"), parsed));
    IAUX_EXPECT_TRUE(parsed == id);
    IAUX_EXPECT_TRUE(ParticleEmitterSelection::parse(f._scene, label, parsed));
    IAUX_EXPECT_FALSE(ParticleEmitterSelection::parse(f._scene, "not an id", parsed));
    IAUX_EXPECT_FALSE(ParticleEmitterSelection::parse(f._scene, f._other->getID().toString(), parsed));
    IAUX_EXPECT_FALSE(ParticleEmitterSelection::parse(f._scene, foreign->getID().toString(), parsed));
    IAUX_EXPECT_TRUE(parsed == id);

    iEntitySystemModule::getInstance().destroyScene(otherScene);
}

IAUX_TEST(EmitterSelectionTests, SelectingAndPastingMarkProjectModified)
{
    EmitterTestFixture f(_ok, true);
    auto selection = f.selection();
    IAUX_EXPECT_TRUE(selection != nullptr);
    if (selection == nullptr)
    {
        return;
    }

    iProject::getInstance().save();
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());
    IAUX_EXPECT_TRUE(selection->getSelectBox()->getSelectedValue() == "None");

    const iaString smoke = ParticleEmitterSelection::getLabel(f._scene, f._emitter->getID());
    IAUX_EXPECT_TRUE(f.pick(smoke));
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._emitter->getID());
    IAUX_EXPECT_TRUE(selection->getSelectBox()->getSelectedValue() == smoke);
    IAUX_EXPECT_TRUE(iProject::getInstance().isModified());

    iProject::getInstance().save();
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    IAUX_EXPECT_FALSE(selection->pasteEmitter("invalid"));
    IAUX_EXPECT_FALSE(selection->pasteEmitter(f._other->getID().toString()));
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._emitter->getID());
    IAUX_EXPECT_FALSE(iProject::getInstance().isModified());

    IAUX_EXPECT_TRUE(selection->pasteEmitter(f._inactiveEmitter->getID().toString()));
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._inactiveEmitter->getID());
    IAUX_EXPECT_TRUE(iProject::getInstance().isModified());

    IAUX_EXPECT_TRUE(f.pick("None"));
    IAUX_EXPECT_FALSE(f._system->getEmitter().isValid());

    iEntityPtr entity = f._particles;
    f._control->setEnabled(false);
    IAUX_EXPECT_FALSE(selection->pasteEmitter(f._emitter->getID().toString()));
    selection->dropDrag(emitterTestDrag(f._emitter->getID(), f._scene->getID()));
    IAUX_EXPECT_FALSE(entity->getComponent<iParticleSystemComponent>()->getEmitter().isValid());
    f._control->setEnabled(true);
}

IAUX_TEST(EmitterSelectionTests, ListRefreshesAndKeepsMissingEmitter)
{
    EmitterTestFixture f(_ok);
    auto selection = f.selection();
    const iEntityID smokeID = f._emitter->getID();

    auto entries = f.listEntries();
    IAUX_EXPECT_EQUAL(entries.size(), (size_t)3);
    if (!entries.empty())
    {
        IAUX_EXPECT_TRUE(entries[0] == "None");
    }

    f._other->addComponent(new iParticleEmitterComponent());
    f._emitter->setName("renamed");
    IAUX_EXPECT_TRUE(selection->pasteEmitter(smokeID.toString()));

    entries = f.listEntries();
    IAUX_EXPECT_EQUAL(entries.size(), (size_t)4);
    IAUX_EXPECT_TRUE(containsLabel(entries, iaString("renamed (") + smokeID.toString() + iaString(")")));
    IAUX_EXPECT_TRUE(containsLabel(entries, ParticleEmitterSelection::getLabel(f._scene, f._other->getID())));

    f._emitter->destroyComponent<iParticleEmitterComponent>();
    f.frame();
    const iaString missing = iaString("missing (") + smokeID.toString() + iaString(")");
    IAUX_EXPECT_TRUE(selection->getSelectBox()->getSelectedValue() == missing);
    IAUX_EXPECT_TRUE(f._system->getEmitter() == smokeID);

    f._control->onUpdateUI();
    f._control->onUpdateComponent();
    entries = f.listEntries();
    IAUX_EXPECT_TRUE(containsLabel(entries, missing));
    IAUX_EXPECT_TRUE(f._system->getEmitter() == smokeID);
    IAUX_EXPECT_TRUE(selection->getSelectBox()->getSelectedValue() == missing);

    f._other->destroyComponent<iParticleEmitterComponent>();
    f._scene->destroyEntity(f._inactiveEmitter);
    f.frame();
    entries = f.listEntries();
    IAUX_EXPECT_EQUAL(entries.size(), (size_t)2);

    f._emitter->addComponent(new iParticleEmitterComponent());
    f.frame();
    IAUX_EXPECT_TRUE(selection->getSelectBox()->getSelectedValue() == iaString("renamed (") + smokeID.toString() + iaString(")"));
}

IAUX_TEST(EmitterSelectionTests, DroppingOutlinerEntitiesAcceptsOnlyEmittersOfSameScene)
{
    EmitterTestFixture f(_ok);
    auto selection = f.selection();
    auto &manager = iWidgetManager::getInstance();

    f._scene->setSelection({f._particles->getID()});
    IAUX_EXPECT_TRUE(f.startOutlinerDrag("smoke"));
    if (manager.inDrag())
    {
        const iMimeData &mime = manager.getDrag().getMimeData();
        IAUX_EXPECT_TRUE(mime.hasEntityID());
        IAUX_EXPECT_TRUE(mime.getEntityID() == f._emitter->getID());
        IAUX_EXPECT_TRUE(mime.getEntitySceneID() == f._scene->getID());
        IAUX_EXPECT_FALSE(mime.hasResourceID());
        IAUX_EXPECT_TRUE(f.dropOn(selection->getSelectBox()) == iDragState::Accepted);
    }
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._emitter->getID());
    IAUX_EXPECT_EQUAL(f._scene->getSelection().size(), (size_t)1);
    if (f._scene->getSelection().size() == 1)
    {
        IAUX_EXPECT_TRUE(f._scene->getSelection()[0] == f._particles->getID());
    }
    IAUX_EXPECT_FALSE(selection->getSelectBox()->isDropDownOpen());
    IAUX_EXPECT_TRUE(emitterTestDropDown() == nullptr);

    IAUX_EXPECT_TRUE(f.startOutlinerDrag("other"));
    if (manager.inDrag())
    {
        IAUX_EXPECT_TRUE(f.dropOn(selection->getSelectBox()) == iDragState::Rejected);
    }
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._emitter->getID());

    iEntityScenePtr otherScene = iEntitySystemModule::getInstance().createScene("foreign drop scene");
    iEntityPtr foreign = otherScene->createEntity("foreign");
    foreign->addComponent(new iParticleEmitterComponent());
    iDrag foreignDrag = emitterTestDrag(foreign->getID(), otherScene->getID());
    selection->checkDrag(foreignDrag);
    IAUX_EXPECT_TRUE(foreignDrag.getDragState() == iDragState::Rejected);
    selection->dropDrag(foreignDrag);
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._emitter->getID());
    iEntitySystemModule::getInstance().destroyScene(otherScene);

    iDrag fireDrag = emitterTestDrag(f._inactiveEmitter->getID(), f._scene->getID());
    fireDrag.execute();
    IAUX_EXPECT_TRUE(f.dropOn(selection->getPasteButton()) == iDragState::Accepted);
    IAUX_EXPECT_TRUE(f._system->getEmitter() == f._inactiveEmitter->getID());
}
