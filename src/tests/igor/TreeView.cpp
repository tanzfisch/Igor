#include <iaux/test/iaTest.h>

#include <igor/data/iAny.h>
#include <igor/data/iItemData.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iFactory.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iKeyboard.h>
#include <igor/system/iMouse.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/ui/user_controls/iUserControlTreeView.h>
#include <igor/ui/widgets/iWidgetButton.h>

#include <memory>
#include <string>

using namespace igor;

namespace
{
    struct TreeViewTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getTreeViewTestAccess(TreeViewTestFlushDeleteQueue);
    };

    template <typename Tag, typename Tag::type Member>
    struct TreeViewTestAccess
    {
        friend typename Tag::type getTreeViewTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct TreeViewTestAccess<TreeViewTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;

    struct TreeViewTestConsoleErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getTreeViewTestAccess(TreeViewTestConsoleErrors);
    };

    template struct TreeViewTestAccess<TreeViewTestConsoleErrors, &iaux::iaConsole::_errors>;

    void createTreeViewTestModules()
    {
        if (!iResourceManager::isInstantiated())
        {
            iResourceManager::createInstance();
        }
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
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

    /*! collects all visible item buttons carrying an iItemPath as user data
     */
    void collectVisibleItemButtons(iWidgetPtr widget, std::vector<iWidgetButtonPtr> &result)
    {
        if (widget == nullptr || !widget->isVisible())
        {
            return;
        }

        if (widget->getWidgetType() == iWidgetType::iWidgetButton)
        {
            const iAny &userData = widget->getUserData();
            if (userData.hasValue() && userData.getType() == iAnyType::iItemPath)
            {
                result.push_back(static_cast<iWidgetButtonPtr>(widget));
            }
        }

        for (const auto child : widget->getChildren())
        {
            collectVisibleItemButtons(child, result);
        }
    }

    void cleanupTreeView(iUserControlTreeViewPtr treeView)
    {
        delete treeView;
        (iWidgetManager::getInstance().*getTreeViewTestAccess(TreeViewTestFlushDeleteQueue()))();
    }
}

IAUX_TEST(TreeViewTests, CollapseHidesDescendants)
{
    createTreeViewTestModules();

    iItemData data;
    auto scene = data.addItem("scene");
    scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
    auto terrain = scene->addItem("terrain");
    terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
    for (int i = 0; i < 3; ++i)
    {
        iaString id = iaString("block_") + iaString::toString(i);
        auto block = terrain->addItem(id);
        block->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
    }

    auto treeView = new iUserControlTreeView();
    treeView->setItems(&data);

    // top-level scene expands by default, nested terrain starts collapsed
    IAUX_EXPECT_TRUE(treeView->isExpanded(iItemPath("scene")));
    IAUX_EXPECT_FALSE(treeView->isExpanded(iItemPath("scene/terrain")));
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)2);

    // expanding terrain reveals its 3 children
    treeView->setExpanded(iItemPath("scene/terrain"), true);
    IAUX_EXPECT_TRUE(treeView->isExpanded(iItemPath("scene/terrain")));
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)5);

    // collapsing terrain hides its descendants again
    treeView->setExpanded(iItemPath("scene/terrain"), false);
    IAUX_EXPECT_FALSE(treeView->isExpanded(iItemPath("scene/terrain")));
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)2);

    // double-clicking the terrain row button toggles it open
    std::vector<iWidgetButtonPtr> buttons;
    collectVisibleItemButtons(treeView, buttons);
    IAUX_EXPECT_EQUAL(buttons.size(), (size_t)2);
    if (buttons.size() >= 2)
    {
        buttons[1]->getDoubleClickEvent()(buttons[1]);
        IAUX_EXPECT_TRUE(treeView->isExpanded(iItemPath("scene/terrain")));
        IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)5);
    }

    // toggling top-level scene collapses the whole subtree
    treeView->toggleExpanded(iItemPath("scene"));
    IAUX_EXPECT_FALSE(treeView->isExpanded(iItemPath("scene")));
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)1);

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, ExpandStateSurvivesRebuildWithAddedChildren)
{
    createTreeViewTestModules();

    auto treeView = new iUserControlTreeView();

    {
        iItemData data1;
        auto scene = data1.addItem("scene");
        scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
        auto terrain = scene->addItem("terrain");
        terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
        terrain->addItem("block_0");
        terrain->addItem("block_1");
        auto player = scene->addItem("player");
        player->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Player");
        player->addItem("weapon");
        player->addItem("camera");

        treeView->setItems(&data1);
        treeView->setExpanded(iItemPath("scene/terrain"), true);
        treeView->setExpanded(iItemPath("scene/player"), false);

        IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)5);

        // emulate Outliner::populateTree(): clear() then setItems() with a rebuilt iItemData
        treeView->clear();
    }

    {
        iItemData data2;
        auto scene = data2.addItem("scene");
        scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
        auto camera = scene->addItem("camera_root");
        camera->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Camera");
        auto terrain = scene->addItem("terrain");
        terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
        for (int i = 0; i < 5; ++i)
        {
            terrain->addItem(iaString("block_") + iaString::toString(i));
        }
        auto player = scene->addItem("player");
        player->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Player");
        player->addItem("weapon");
        player->addItem("camera");

        treeView->setItems(&data2);

        IAUX_EXPECT_TRUE(treeView->isExpanded(iItemPath("scene/terrain")));
        IAUX_EXPECT_FALSE(treeView->isExpanded(iItemPath("scene/player")));
        // scene + camera_root + terrain + 5 blocks + player = 9
        IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)9);
    }

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, VirtualizationCapsRowWidgetsForTenThousandItems)
{
    createTreeViewTestModules();

    iItemData data;
    auto scene = data.addItem("scene");
    scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
    auto terrain = scene->addItem("terrain");
    terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
    for (int i = 0; i < 10000; ++i)
    {
        iaString id = iaString("voxel_block_") + iaString::toString(i);
        auto block = terrain->addItem(id);
        block->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
    }

    auto treeView = new iUserControlTreeView();
    treeView->setItems(&data);

    // collapsed by default: only scene + terrain
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)2);

    // expand terrain: 10002 visible rows, but only a viewport-sized pool of widgets
    treeView->setExpanded(iItemPath("scene/terrain"), true);
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)10002);
    IAUX_EXPECT_TRUE(treeView->getRowWidgetPoolSize() > 0);
    IAUX_EXPECT_TRUE(treeView->getRowWidgetPoolSize() < 100);
    IAUX_EXPECT_TRUE(treeView->getActiveRowWidgetCount() <= treeView->getRowWidgetPoolSize());

    std::vector<iWidgetButtonPtr> buttons;
    collectVisibleItemButtons(treeView, buttons);
    IAUX_EXPECT_EQUAL(buttons.size(), treeView->getActiveRowWidgetCount());

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, ScrollingUpdatesVisibleRowsAndRecyclesWidgets)
{
    createTreeViewTestModules();

    iItemData data;
    auto scene = data.addItem("scene");
    scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
    auto terrain = scene->addItem("terrain");
    terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
    for (int i = 0; i < 10000; ++i)
    {
        iaString id = iaString("voxel_block_") + iaString::toString(i);
        auto block = terrain->addItem(id);
        block->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
    }

    auto treeView = new iUserControlTreeView();
    treeView->setItems(&data);
    treeView->setExpanded(iItemPath("scene/terrain"), true);

    IAUX_EXPECT_EQUAL(treeView->getFirstVisibleRowIndex(), (size_t)0);
    const size_t poolSizeBefore = treeView->getRowWidgetPoolSize();

    std::vector<iWidgetButtonPtr> topButtons;
    collectVisibleItemButtons(treeView, topButtons);
    IAUX_EXPECT_TRUE(!topButtons.empty());
    if (!topButtons.empty())
    {
        IAUX_EXPECT_TRUE(topButtons.front()->getUserData().getValue<iItemPath>() == iItemPath("scene"));
    }

    // scroll to middle
    treeView->setVerticalScroll(0.5f);
    const size_t midFirst = treeView->getFirstVisibleRowIndex();
    IAUX_EXPECT_TRUE(midFirst > 4000 && midFirst < 6000);
    // pool widgets are recycled, not reallocated
    IAUX_EXPECT_EQUAL(treeView->getRowWidgetPoolSize(), poolSizeBefore);

    std::vector<iWidgetButtonPtr> midButtons;
    collectVisibleItemButtons(treeView, midButtons);
    IAUX_EXPECT_TRUE(!midButtons.empty());
    if (!midButtons.empty())
    {
        const iaString expectedId = iaString("scene/terrain/voxel_block_") + iaString::toString(static_cast<int>(midFirst - 2));
        IAUX_EXPECT_TRUE(midButtons.front()->getUserData().getValue<iItemPath>() == iItemPath(expectedId));
    }

    // scroll to bottom
    treeView->setVerticalScroll(1.0f);
    std::vector<iWidgetButtonPtr> bottomButtons;
    collectVisibleItemButtons(treeView, bottomButtons);
    IAUX_EXPECT_TRUE(!bottomButtons.empty());
    if (!bottomButtons.empty())
    {
        IAUX_EXPECT_TRUE(bottomButtons.back()->getUserData().getValue<iItemPath>() == iItemPath("scene/terrain/voxel_block_9999"));
    }

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, SelectionAndContextMenuReportCorrectItemAfterScroll)
{
    createTreeViewTestModules();

    iItemData data;
    auto scene = data.addItem("scene");
    scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
    auto terrain = scene->addItem("terrain");
    terrain->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Terrain");
    for (int i = 0; i < 500; ++i)
    {
        iaString id = iaString("voxel_block_") + iaString::toString(i);
        auto block = terrain->addItem(id);
        block->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
    }

    auto treeView = new iUserControlTreeView();
    treeView->setMultiSelection(true);
    treeView->setItems(&data);
    treeView->setExpanded(iItemPath("scene/terrain"), true);

    struct EventSink
    {
        bool selectionFired = false;
        bool contextMenuFired = false;
        iItemPath contextMenuPath;

        void onSelectionChanged(const iWidgetPtr)
        {
            selectionFired = true;
        }

        void onContextMenu(const iWidgetPtr source)
        {
            contextMenuFired = true;
            if (source != nullptr && source->getUserData().hasValue() && source->getUserData().getType() == iAnyType::iItemPath)
            {
                contextMenuPath = source->getUserData().getValue<iItemPath>();
            }
        }
    } sink;

    treeView->getSelectionChangedEvent().add(iSelectionChangedDelegate(&sink, &EventSink::onSelectionChanged));
    treeView->getContextMenuTreeViewEvent().add(iContextMenuTreeViewDelegate(&sink, &EventSink::onContextMenu));

    treeView->setVerticalScroll(0.5f);

    std::vector<iWidgetButtonPtr> buttons;
    collectVisibleItemButtons(treeView, buttons);
    IAUX_EXPECT_TRUE(buttons.size() > 3);

    if (buttons.size() > 3)
    {
        iWidgetButtonPtr target = buttons[3];
        const iItemPath expectedPath = target->getUserData().getValue<iItemPath>();

        target->getClickEvent()(target);
        IAUX_EXPECT_TRUE(sink.selectionFired);
        IAUX_EXPECT_EQUAL(treeView->getSelectedItemPaths().size(), (size_t)1);
        if (!treeView->getSelectedItemPaths().empty())
        {
            IAUX_EXPECT_TRUE(treeView->getSelectedItemPaths()[0] == expectedPath);
        }

        target->getContextMenuEvent()(target);
        IAUX_EXPECT_TRUE(sink.contextMenuFired);
        IAUX_EXPECT_TRUE(sink.contextMenuPath == expectedPath);

        // scrolling away preserves selection in getSelectedItemPaths()
        treeView->setVerticalScroll(0.0f);
        IAUX_EXPECT_EQUAL(treeView->getSelectedItemPaths().size(), (size_t)1);
        if (!treeView->getSelectedItemPaths().empty())
        {
            IAUX_EXPECT_TRUE(treeView->getSelectedItemPaths()[0] == expectedPath);
        }
    }

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, FilterWorksWithCollapsibleFolders)
{
    createTreeViewTestModules();

    iItemData data;
    auto root = data.addItem("project");
    root->setValue<iaString>(IGOR_ITEM_DATA_NAME, "project");
    root->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");

    auto scenes = root->addItem("scenes");
    scenes->setValue<iaString>(IGOR_ITEM_DATA_NAME, "scenes");
    scenes->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");

    auto sceneFile = scenes->addItem("main.scene");
    sceneFile->setValue<iaString>(IGOR_ITEM_DATA_NAME, "main.scene");
    sceneFile->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_file");

    auto subFolder = scenes->addItem("sub");
    subFolder->setValue<iaString>(IGOR_ITEM_DATA_NAME, "sub");
    subFolder->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");

    auto treeView = new iUserControlTreeView();
    treeView->setFilter(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
    treeView->setItems(&data);

    // project (expanded) -> scenes (collapsed); main.scene is filtered out
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)2);

    treeView->setExpanded(iItemPath("project/scenes"), true);
    // project -> scenes -> sub (still no main.scene)
    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)3);

    cleanupTreeView(treeView);
}

namespace
{
    struct TreeViewTestScale
    {
        typedef float32 *type;
        friend type getTreeViewTestAccess(TreeViewTestScale);
    };

    struct TreeViewTestContentSize
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getTreeViewTestAccess(TreeViewTestContentSize);
    };

    struct TreeViewTestAlignment
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getTreeViewTestAccess(TreeViewTestAlignment);
    };

    struct TreeViewTestUpdate
    {
        typedef void (iWidget::*type)();
        friend type getTreeViewTestAccess(TreeViewTestUpdate);
    };

    template struct TreeViewTestAccess<TreeViewTestScale, &iWidget::s_scale>;
    template struct TreeViewTestAccess<TreeViewTestContentSize, &iWidgetManager::traverseContentSize>;
    template struct TreeViewTestAccess<TreeViewTestAlignment, &iWidgetManager::traverseAlignment>;
    template struct TreeViewTestAccess<TreeViewTestUpdate, &iWidget::onUpdate>;

    struct TreeViewTestGetFactory
    {
        typedef iFactoryPtr (iResourceManager::*type)(const iParameters &);
        friend type getTreeViewTestAccess(TreeViewTestGetFactory);
    };

    struct TreeViewTestCreateResource
    {
        typedef iResourcePtr (iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getTreeViewTestAccess(TreeViewTestCreateResource);
    };

    struct TreeViewTestSetValid
    {
        typedef void (iResource::*type)(bool);
        friend type getTreeViewTestAccess(TreeViewTestSetValid);
    };

    template struct TreeViewTestAccess<TreeViewTestGetFactory, &iResourceManager::getFactory>;
    template struct TreeViewTestAccess<TreeViewTestCreateResource, &iResourceManager::createResource>;
    template struct TreeViewTestAccess<TreeViewTestSetValid, &iResource::setValid>;

    class TreeViewTestView : public iUserControlTreeView
    {
    public:
        void setIconTextures(iTexturePtr texture)
        {
            _iconCache["test_icon"] = texture;
            _expandIcon = texture;
            _collapseIcon = texture;
        }

        iWidgetPtr getContent() const
        {
            return _vboxLayout;
        }

        iWidgetPtr getTopSpacer() const
        {
            return _topSpacer;
        }

        iWidgetPtr getBottomSpacer() const
        {
            return _bottomSpacer;
        }
    };

    class TreeViewTestTheme : public iWidgetTheme
    {
    public:
        iTextureFontPtr _font;

        void draw(iWidgetPicturePtr widget) override
        {
        }

        void draw(iWidgetSpacerPtr widget) override
        {
        }

        void draw(iWidgetTabsPtr widget) override
        {
        }

        void draw(iWidgetButtonPtr widget) override
        {
        }

        void draw(iWidgetLabelPtr widget) override
        {
        }

        void draw(iWidgetCheckBoxPtr widget) override
        {
        }

        void draw(iWidgetTextEditPtr widget) override
        {
        }

        void draw(iDialogPtr dialog) override
        {
        }

        void draw(iWidgetColorPtr widget) override
        {
        }

        void draw(iWidgetGroupBoxPtr widget) override
        {
        }

        void draw(iWidgetLineTextEditPtr widget) override
        {
        }

        void draw(iWidgetNumberChooserPtr widget) override
        {
        }

        void draw(iWidgetSelectBoxPtr widget) override
        {
        }

        void draw(iWidgetSliderPtr widget) override
        {
        }

        void drawSelection(const iaRectanglef &rect) override
        {
        }

        void drawDrag(const iaVector2f &pos, const iDrag &drag) override
        {
        }

        float32 getDialogTitleHeight() const override
        {
            return 0;
        }

        float32 getDialogFrameWidth() const override
        {
            return 0;
        }

        float32 getFontSize() const override
        {
            return 14.0f * iWidget::getScale();
        }

        iTextureFontPtr getFont() const override
        {
            return _font;
        }

        void drawTooltip(const iaVector2f &pos, const iaString &text) override
        {
        }

        void drawGridCell(const iaRectanglef &rect, iWidgetState state) override
        {
        }

        void drawGridHighlight(const iaRectanglef &rect) override
        {
        }

        void drawGridSelection(const iaRectanglef &rect) override
        {
        }

        void drawGraphFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawGraphGridlines(const iaRectanglef &rect, float32 lineWidth, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraphLabels(const iaRectanglef &rect, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraph(const iaRectanglef &rect, const iaColor4f &lineColor, const iaColor4f &pointColor, float32 lineWidth, float32 pointSize, const std::vector<iaVector2f> &points) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaString &text, iHorizontalAlignment align, iVerticalAlignment valign, iTexturePtr texture, iTexturePtr icon, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaColor4f &color, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawGradient(const iaRectanglef &rect, const iaKeyFrameGraphColor4f &gradient) override
        {
        }

        void drawBackgroundFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawPicture(const iaRectanglef &rect, iTexturePtr texture, iWidgetState state, bool active) override
        {
        }

        void drawText(const iaRectanglef &rect, const iaString &text, int32 textwidth) override
        {
        }

        void drawShadowRect(const iaRectanglef &rect) override
        {
        }
    };

    void layoutTreeView(iWidgetPtr treeView)
    {
        auto &manager = iWidgetManager::getInstance();
        (manager.*getTreeViewTestAccess(TreeViewTestContentSize()))(treeView);
        (manager.*getTreeViewTestAccess(TreeViewTestAlignment()))(treeView, 0, 0, 600, 300);
    }
}

IAUX_TEST(TreeViewTests, IconsAndRowsKeepTheirSizeAtDifferentScales)
{
    createTreeViewTestModules();
    if (!iConfig::isInstantiated())
    {
        iConfig::createInstance();
    }

    auto &manager = iWidgetManager::getInstance();
    const auto previousTheme = manager.getTheme();
    float32 &scale = *getTreeViewTestAccess(TreeViewTestScale());
    const float32 previousScale = scale;

    iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE}});
    auto factory = (iResourceManager::getInstance().*getTreeViewTestAccess(TreeViewTestGetFactory()))(parameters);
    auto createTexture = [&]()
    {
        return std::dynamic_pointer_cast<iTexture>((iResourceManager::getInstance().*getTreeViewTestAccess(TreeViewTestCreateResource()))(factory, parameters));
    };
    iTexturePtr fontTexture = createTexture();
    iTexturePtr iconTexture = createTexture();

    IAUX_EXPECT_TRUE(fontTexture != nullptr);
    IAUX_EXPECT_TRUE(iconTexture != nullptr);

    if (fontTexture != nullptr && iconTexture != nullptr)
    {
        (fontTexture.get()->*getTreeViewTestAccess(TreeViewTestSetValid()))(true);
        auto theme = std::make_shared<TreeViewTestTheme>();
        theme->_font = iTextureFont::create(fontTexture);
        manager.setTheme(theme);

        iItemData data;
        auto scene = data.addItem("scene");
        scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
        scene->setValue<iaString>(IGOR_ITEM_DATA_ICON, "test_icon");
        for (int i = 0; i < 100; ++i)
        {
            const iaString id = iaString("child_") + iaString::toString(i);
            auto child = scene->addItem(id);
            child->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
            if (i % 2 == 0)
            {
                child->setValue<iaString>(IGOR_ITEM_DATA_ICON, "test_icon");
            }
        }

        scale = 1.0f;
        auto treeView = new TreeViewTestView();
        treeView->setItems(&data);
        treeView->setExpanded(iItemPath("scene"), true);

        for (const float32 testScale : {1.0f, 2.0f, 1.5f})
        {
            scale = testScale;
            (static_cast<iWidget *>(treeView)->*getTreeViewTestAccess(TreeViewTestUpdate()))();
            treeView->setIconTextures(iconTexture);
            treeView->setItems(&data);

            for (const float32 scroll : {0.0f, 0.5f, 1.0f})
            {
                treeView->setVerticalScroll(scroll);
                layoutTreeView(treeView);

                const int32 rowHeight = static_cast<int32>(theme->getFontSize() * 1.5f);
                IAUX_EXPECT_EQUAL(treeView->getRowHeight(), rowHeight);

                std::vector<iWidgetButtonPtr> buttons;
                collectVisibleItemButtons(treeView, buttons);
                IAUX_EXPECT_TRUE(!buttons.empty());

                for (size_t i = 0; i < buttons.size(); ++i)
                {
                    auto button = buttons[i];
                    auto row = button->getParent();
                    IAUX_EXPECT_EQUAL(row->getActualHeight(), rowHeight);
                    IAUX_EXPECT_EQUAL(button->getActualHeight(), rowHeight);

                    const auto &children = row->getChildren();
                    IAUX_EXPECT_EQUAL(children.size(), (size_t)3);
                    if (children.size() == 3)
                    {
                        IAUX_EXPECT_EQUAL(children[1]->getActualWidth(), rowHeight);
                        IAUX_EXPECT_EQUAL(children[1]->getActualHeight(), rowHeight);
                    }

                    if (button->getIcon() != nullptr)
                    {
                        IAUX_EXPECT_TRUE(button->getHorizontalTextAlignment() == iHorizontalAlignment::Right);

                        iWidgetButton *reference = new iWidgetButton();
                        reference->setHorizontalAlignment(iHorizontalAlignment::Left);
                        reference->setText(button->getText());
                        reference->setIcon(iconTexture);
                        reference->setHorizontalTextAlignment(iHorizontalAlignment::Right);
                        layoutTreeView(reference);
                        IAUX_EXPECT_EQUAL(button->getActualWidth(), reference->getActualWidth());
                        IAUX_EXPECT_EQUAL(button->getActualHeight(), reference->getActualHeight());
                        delete reference;
                    }

                    const int32 index = static_cast<int32>(treeView->getFirstVisibleRowIndex() + i);
                    IAUX_EXPECT_EQUAL(row->getActualPosY() - treeView->getContent()->getActualPosY(), index * rowHeight);
                }

                IAUX_EXPECT_EQUAL(treeView->getContent()->getActualHeight(), static_cast<int32>(treeView->getVisibleRowCount()) * rowHeight);
                IAUX_EXPECT_EQUAL(treeView->getTopSpacer()->getActualHeight(), static_cast<int32>(treeView->getFirstVisibleRowIndex()) * rowHeight);
                IAUX_EXPECT_EQUAL(treeView->getBottomSpacer()->getActualHeight(),
                                  static_cast<int32>(treeView->getVisibleRowCount() - treeView->getFirstVisibleRowIndex() - treeView->getActiveRowWidgetCount()) * rowHeight);
            }
        }

        cleanupTreeView(treeView);
    }

    scale = previousScale;
    manager.setTheme(previousTheme);
}

IAUX_TEST(TreeViewTests, DisabledItemsRemainVisible)
{
    createTreeViewTestModules();

    iItemData data;
    auto scene = data.addItem("scene");
    auto parent = scene->addItem("parent");
    auto inactive = parent->addItem("inactive");
    inactive->setValue<bool>(IGOR_ITEM_DATA_ENABLED, false);

    auto treeView = new iUserControlTreeView();
    treeView->setItems(&data);
    treeView->setExpanded(iItemPath("scene/parent"), true);

    IAUX_EXPECT_EQUAL(treeView->getVisibleRowCount(), (size_t)3);

    std::vector<iWidgetButtonPtr> buttons;
    collectVisibleItemButtons(treeView, buttons);
    IAUX_EXPECT_EQUAL(buttons.size(), (size_t)3);
    if (buttons.size() == 3)
    {
        IAUX_EXPECT_TRUE(buttons[2]->getUserData().getValue<iItemPath>() == iItemPath("scene/parent/inactive"));
        IAUX_EXPECT_FALSE(buttons[2]->isEnabled());
        IAUX_EXPECT_TRUE(buttons[1]->isEnabled());
    }

    // a recycled row becomes enabled again when it shows an active item
    treeView->setExpanded(iItemPath("scene/parent"), false);
    data.addItem("another");
    treeView->setItems(&data);
    buttons.clear();
    collectVisibleItemButtons(treeView, buttons);
    for (auto button : buttons)
    {
        IAUX_EXPECT_TRUE(button->isEnabled());
    }

    cleanupTreeView(treeView);
}

IAUX_TEST(TreeViewTests, TrailingColumnsShowAndClickWithoutChangingSelection)
{
    createTreeViewTestModules();
    const uint32 previousErrors = iaux::iaConsole::getInstance().getErrors();

    iItemData data;
    auto scene = data.addItem("scene");
    scene->setValue<iaString>(IGOR_ITEM_DATA_NAME, "Scene");
    for (int i = 0; i < 100; ++i)
    {
        iaString id = iaString("item_") + iaString::toString(i);
        auto item = scene->addItem(id);
        item->setValue<iaString>(IGOR_ITEM_DATA_NAME, id);
    }

    auto treeView = new iUserControlTreeView();
    treeView->setItems(&data);
    treeView->setExpanded(iItemPath("scene"), true);

    IAUX_EXPECT_TRUE(treeView->getColumnButton(0, 0) == nullptr);

    std::vector<iaString> clicked;
    iaString state("A");
    treeView->addTrailingColumn(
        [&state](iItemPtr item, const iItemPath &path)
        {
            iTreeViewColumnCell cell;
            cell._text = state;
            cell._tooltip = item->getValue<iaString>(IGOR_ITEM_DATA_NAME);
            if (path == iItemPath("scene"))
            {
                cell._visible = false;
            }
            if (path == iItemPath("scene/item_1"))
            {
                cell._enabled = false;
            }
            return cell;
        },
        [&clicked](const iItemPath &path)
        {
            clicked.push_back(path.toString());
        });

    treeView->addTrailingColumn(
        [](iItemPtr item, const iItemPath &path)
        {
            iTreeViewColumnCell cell;
            cell._text = "B";
            return cell;
        },
        [](const iItemPath &path)
        {
        });

    auto hidden = treeView->getColumnButton(0, 0);
    auto first = treeView->getColumnButton(1, 0);
    auto second = treeView->getColumnButton(2, 0);
    auto otherColumn = treeView->getColumnButton(1, 1);
    IAUX_EXPECT_TRUE(hidden != nullptr && first != nullptr && second != nullptr && otherColumn != nullptr);

    if (hidden != nullptr && first != nullptr && second != nullptr && otherColumn != nullptr)
    {
        IAUX_EXPECT_FALSE(hidden->isVisible());
        IAUX_EXPECT_TRUE(first->isVisible());
        IAUX_EXPECT_EQUAL(first->getText(), iaString("A"));
        IAUX_EXPECT_EQUAL(first->getTooltip(), iaString("item_0"));
        IAUX_EXPECT_EQUAL(otherColumn->getText(), iaString("B"));
        IAUX_EXPECT_FALSE(second->isEnabled());

        treeView->setSelectedItemPaths({iItemPath("scene/item_2")});
        first->getClickEvent()(first);
        second->getClickEvent()(second);
        IAUX_EXPECT_EQUAL(clicked.size(), (size_t)1);
        if (clicked.size() == 1)
        {
            IAUX_EXPECT_EQUAL(clicked[0], iaString("/scene/item_0"));
        }
        IAUX_EXPECT_EQUAL(treeView->getSelectedItemPaths().size(), (size_t)1);
        if (treeView->getSelectedItemPaths().size() == 1)
        {
            IAUX_EXPECT_TRUE(treeView->getSelectedItemPaths()[0] == iItemPath("scene/item_2"));
        }

        state = "C";
        treeView->refreshColumns();
        first = treeView->getColumnButton(1, 0);
        IAUX_EXPECT_TRUE(first != nullptr);
        if (first != nullptr)
        {
            IAUX_EXPECT_EQUAL(first->getText(), iaString("C"));
        }

        treeView->setVerticalScroll(1.0f);
        const size_t firstIndex = treeView->getFirstVisibleRowIndex();
        IAUX_EXPECT_TRUE(firstIndex > 0);
        auto recycled = treeView->getColumnButton(firstIndex, 0);
        IAUX_EXPECT_TRUE(recycled != nullptr);
        if (recycled != nullptr && firstIndex > 0)
        {
            recycled->getClickEvent()(recycled);
            const iaString expected = iaString("/scene/item_") + iaString::toString(static_cast<int32>(firstIndex - 1));
            IAUX_EXPECT_TRUE(!clicked.empty() && clicked.back() == expected);
        }
    }

    treeView->clear();
    IAUX_EXPECT_TRUE(treeView->getColumnButton(0, 0) == nullptr);

    cleanupTreeView(treeView);
    iaux::iaConsole::getInstance().*getTreeViewTestAccess(TreeViewTestConsoleErrors()) = previousErrors;
}
