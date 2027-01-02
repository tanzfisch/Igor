#include <iaux/test/iaTest.h>
#include <iaux/system/iaConsole.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/events/iEventKeyboard.h>
#include <igor/events/iEventMouse.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iFactory.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iMouse.h>
#include <igor/system/iTimer.h>
#include <igor/ui/dialogs/iDialogMenu.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetMenu.h>
#include <igor/ui/widgets/iWidgetMenuCheckItem.h>
#include <algorithm>
#include <map>
#include <memory>
#include <vector>

#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/layouts/iWidgetDockingLayout.h>
#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/ui/actions/context/iFilesystemActionContext.h>
#include <igor/ui/dialogs/iDialogMessageBox.h>
#include <filesystem>
#include <igor/igor.h>
#include <igor/resources/project/iProject.h>

// the materials panel lives in mica, which is an executable, so compile it into this test directly
#include "../../tools/mica/src/materials/MaterialsPanel.cpp"

using namespace igor;

namespace
{
    // layout traversal and deletion are private to the widget manager, explicit instantiation lets us take their addresses
    struct MaterialsDockingTestTraverseContentSize
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestTraverseContentSize);
    };

    struct MaterialsDockingTestTraverseAlignment
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestTraverseAlignment);
    };

    struct MaterialsDockingTestMouseMove
    {
        typedef void (iWidget::*type)(const iEventMouseMove &);
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestMouseMove);
    };

    struct MaterialsDockingTestMouseKeyDown
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyDown &);
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestMouseKeyDown);
    };

    struct MaterialsDockingTestMouseKeyUp
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyUp &);
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestMouseKeyUp);
    };

    struct MaterialsDockingTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestFlushDeleteQueue);
    };

    struct MaterialsDockingTestDock
    {
        typedef void (MaterialsPanel::*type)();
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestDock);
    };

    struct MaterialsDockingTestUndock
    {
        typedef void (MaterialsPanel::*type)();
        friend type getMaterialsDockingTestAccess(MaterialsDockingTestUndock);
    };

    template <typename Tag, typename Tag::type Member>
    struct MaterialsDockingTestAccess
    {
        friend typename Tag::type getMaterialsDockingTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct MaterialsDockingTestAccess<MaterialsDockingTestTraverseContentSize, &iWidgetManager::traverseContentSize>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestTraverseAlignment, &iWidgetManager::traverseAlignment>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestMouseMove, &iWidget::onMouseMove>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestMouseKeyDown, &iWidget::onMouseKeyDown>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestMouseKeyUp, &iWidget::onMouseKeyUp>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestDock, &MaterialsPanel::dock>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestUndock, &MaterialsPanel::undock>;
    template struct MaterialsDockingTestAccess<MaterialsDockingTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;

    /*! lays out the given dialog as if it was a window of the given size
     */
    void layoutDialog(iDialogPtr dialog, int32 width, int32 height)
    {
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
        }

        if (!iMouse::isInstantiated())
        {
            iMouse::createInstance();
        }

        dialog->setMinSize(width, height);
        (iWidgetManager::getInstance().*getMaterialsDockingTestAccess(MaterialsDockingTestTraverseContentSize()))(dialog);
        (iWidgetManager::getInstance().*getMaterialsDockingTestAccess(MaterialsDockingTestTraverseAlignment()))(dialog, 0, 0, width, height);
    }

    iDialogPtr createSection(const iaString &title)
    {
        iDialogPtr dialog = new iDialog();
        dialog->setHeaderEnabled(false);
        dialog->setMinSize(10, 10);
        dialog->setTitle(title);
        return dialog;
    }

    /*! builds the Mica layout: outliner | (viewport / asset browser) | properties

    \param dialog the window dialog
    \param sticky if true the docked sections keep their size
    */
    struct MicaLayout
    {
        iDialogPtr _dialog;
        iWidgetSplitterPtr _root;
        iWidgetSplitterPtr _splitter0;
        iWidgetSplitterPtr _splitter1;
        iDialogPtr _outliner;
        iDialogPtr _viewport;
        iDialogPtr _assetBrowser;
        iDialogPtr _properties;
    };

    MicaLayout createMicaLayout(bool sticky)
    {
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
        }

        if (!iMouse::isInstantiated())
        {
            iMouse::createInstance();
        }

        MicaLayout layout;
        layout._dialog = new iDialog();
        layout._dialog->setHeaderEnabled(false);
        layout._dialog->setEnabled();

        iWidgetDockingLayoutPtr docking = new iWidgetDockingLayout(layout._dialog);
        layout._root = static_cast<iWidgetSplitterPtr>(docking->getChildren()[0]);
        layout._splitter0 = new iWidgetSplitter(true);
        layout._splitter1 = new iWidgetSplitter(true);

        layout._outliner = createSection("outliner");
        layout._viewport = createSection("viewport");
        layout._assetBrowser = createSection("asset browser");
        layout._properties = createSection("properties");

        layout._root->setOrientation(iSplitterOrientation::Vertical);
        layout._root->setRatio(0.1f);
        layout._root->addWidget(layout._outliner);
        layout._root->addWidget(layout._splitter0);

        layout._splitter0->setOrientation(iSplitterOrientation::Vertical);
        layout._splitter0->setRatio(0.8f);
        layout._splitter0->addWidget(layout._splitter1);
        layout._splitter0->addWidget(layout._properties);

        layout._splitter1->setOrientation(iSplitterOrientation::Horizontal);
        layout._splitter1->setRatio(0.7f);
        layout._splitter1->addWidget(layout._viewport);
        layout._splitter1->addWidget(layout._assetBrowser);

        if (sticky)
        {
            layout._outliner->setStickySize(true);
            layout._properties->setStickySize(true);
            layout._assetBrowser->setStickySize(true);
        }

        return layout;
    }

    template <typename Tag, typename Tag::type Member>
    struct MaterialsThemeTestAccess
    {
        friend typename Tag::type getMaterialsThemeTestAccess(Tag)
        {
            return Member;
        }
    };

    struct MaterialsThemeTestGetFactory
    {
        typedef iFactoryPtr (iResourceManager::*type)(const iParameters &);
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestGetFactory);
    };

    struct MaterialsThemeTestCreateResource
    {
        typedef iResourcePtr (iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestCreateResource);
    };

    struct MaterialsThemeTestSetValid
    {
        typedef void (iResource::*type)(bool);
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestSetValid);
    };

    struct MaterialsThemeTestRegistry
    {
        typedef std::unordered_map<std::type_index, iEntityComponentTypeInfo> iEntitySystemModule::*type;
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestRegistry);
    };

    struct MaterialsThemeTestConsoleErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestConsoleErrors);
    };

    template struct MaterialsThemeTestAccess<MaterialsThemeTestConsoleErrors, &iaux::iaConsole::_errors>;

    struct MaterialsThemeTestModal
    {
        typedef iDialogPtr (iWidgetManager::*type)() const;
        friend type getMaterialsThemeTestAccess(MaterialsThemeTestModal);
    };

    template struct MaterialsThemeTestAccess<MaterialsThemeTestModal, &iWidgetManager::getModal>;
    template struct MaterialsThemeTestAccess<MaterialsThemeTestGetFactory, &iResourceManager::getFactory>;
    template struct MaterialsThemeTestAccess<MaterialsThemeTestCreateResource, &iResourceManager::createResource>;
    template struct MaterialsThemeTestAccess<MaterialsThemeTestSetValid, &iResource::setValid>;
    template struct MaterialsThemeTestAccess<MaterialsThemeTestRegistry, &iEntitySystemModule::_registeredComponentTypes>;

    class MaterialsThemeTestTheme : public iWidgetTheme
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
    struct MaterialsThemeScope
    {
        iWidgetThemePtr _previousTheme;
        uint32 _previousErrors;

        MaterialsThemeScope()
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
            if (!iWidgetManager::isInstantiated())
            {
                iWidgetManager::createInstance();
            }
            if (!iMouse::isInstantiated())
            {
                iMouse::createInstance();
            }

            _previousErrors = iaux::iaConsole::getInstance().*getMaterialsThemeTestAccess(MaterialsThemeTestConsoleErrors());
            _previousTheme = iWidgetManager::getInstance().getTheme();
            iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE}, {IGOR_RESOURCE_PARAM_GENERATE, true}});
            auto factory = (iResourceManager::getInstance().*getMaterialsThemeTestAccess(MaterialsThemeTestGetFactory()))(parameters);
            auto texture = std::dynamic_pointer_cast<iTexture>((iResourceManager::getInstance().*getMaterialsThemeTestAccess(MaterialsThemeTestCreateResource()))(factory, parameters));
            (texture.get()->*getMaterialsThemeTestAccess(MaterialsThemeTestSetValid()))(true);
            auto theme = std::make_shared<MaterialsThemeTestTheme>();
            theme->_font = iTextureFont::create(texture);
            iWidgetManager::getInstance().setTheme(theme);
        }

        ~MaterialsThemeScope()
        {
            iWidgetManager::getInstance().setTheme(_previousTheme);
            iaux::iaConsole::getInstance().*getMaterialsThemeTestAccess(MaterialsThemeTestConsoleErrors()) = _previousErrors;
        }
    };

#define MATERIALS_PANEL_ACCESS(Tag, Type, Member)        \
    struct Tag                                           \
    {                                                    \
        typedef Type type;                               \
        friend type getMaterialsPanelAccess(Tag);        \
    };                                                   \
    template <typename T, typename T::type M>            \
    struct Tag##Access                                   \
    {                                                    \
        friend typename T::type getMaterialsPanelAccess(T) \
        {                                                \
            return M;                                    \
        }                                                \
    };                                                   \
    template struct Tag##Access<Tag, Member>;

    typedef void (MaterialsPanel::*MaterialsPanelContextHandler)(iWidgetPtr);
    typedef void (MaterialsPanel::*MaterialsPanelRefreshHandler)(bool);

    MATERIALS_PANEL_ACCESS(MaterialsContextAccess, MaterialsPanelContextHandler, &MaterialsPanel::onContextMenu)
    MATERIALS_PANEL_ACCESS(MaterialsMenuAccess, iDialogMenu MaterialsPanel::*, &MaterialsPanel::_contextMenu)
    MATERIALS_PANEL_ACCESS(MaterialsProjectListAccess, iWidgetBoxLayoutPtr MaterialsPanel::*, &MaterialsPanel::_projectList)
    MATERIALS_PANEL_ACCESS(MaterialsEngineListAccess, iWidgetBoxLayoutPtr MaterialsPanel::*, &MaterialsPanel::_engineList)
    MATERIALS_PANEL_ACCESS(MaterialsRefreshAccess, MaterialsPanelRefreshHandler, &MaterialsPanel::refresh)
#undef MATERIALS_PANEL_ACCESS

    MaterialPanelItem *findMaterialItem(iWidgetPtr widget, const iResourceID &id)
    {
        auto item = dynamic_cast<MaterialPanelItem *>(widget);
        if (item != nullptr && item->getResourceID() == id)
        {
            return item;
        }
        for (auto child : widget->getChildren())
        {
            auto found = findMaterialItem(child, id);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    iWidgetButtonPtr findMaterialsButton(iWidgetPtr widget, const iaString &text)
    {
        auto button = dynamic_cast<iWidgetButtonPtr>(widget);
        if (button != nullptr && button->getText() == text)
        {
            return button;
        }
        for (auto child : widget->getChildren())
        {
            auto found = findMaterialsButton(child, text);
            if (found != nullptr)
            {
                return found;
            }
        }
        return nullptr;
    }

    iWidgetButtonPtr findConfirmationButton(const iaString &text)
    {
        iDialogPtr dialog = (iWidgetManager::getInstance().*getMaterialsThemeTestAccess(MaterialsThemeTestModal()))();
        auto box = dynamic_cast<iDialogMessageBox *>(dialog);
        if (box != nullptr && box->isOpen())
        {
            return findMaterialsButton(box, text);
        }
        return nullptr;
    }

    struct MaterialsSelectionRecorder
    {
        iResourceID _last;
        int32 _count = 0;

        void onChanged(const iResourceID &id)
        {
            _last = id;
            ++_count;
        }
    };

    void destroyLayout(MicaLayout &layout)
    {
        delete layout._dialog;
        (iWidgetManager::getInstance().*getMaterialsDockingTestAccess(MaterialsDockingTestFlushDeleteQueue()))();
    }

}

IAUX_TEST(MaterialsPanelTests, InitiallyDockedMaterialsAndOutlinerKeepSizesWhenWindowResizes)
{
    MaterialsThemeScope theme;
    MicaLayout layout = createMicaLayout(true);
    layout._root->setRatio(0.2f);
    MaterialsPanel *panel = new MaterialsPanel();
    panel->setDockAnchor(layout._outliner);

    (panel->*getMaterialsDockingTestAccess(MaterialsDockingTestDock()))();
    IAUX_EXPECT_TRUE(panel->isDocked());
    layoutDialog(layout._dialog, 1600, 1400);

    iWidgetPtr group = panel->getParent();
    IAUX_EXPECT_TRUE(group != nullptr && group == layout._outliner->getParent());
    const int32 outlinerWidth = layout._outliner->getActualWidth();
    const int32 panelWidth = panel->getActualWidth();
    const int32 viewportWidth = layout._viewport->getActualWidth();

    IAUX_EXPECT_TRUE(outlinerWidth >= 100);
    IAUX_EXPECT_TRUE(panelWidth >= 250);
    IAUX_EXPECT_TRUE(panel->isStickySize());
    if (group != nullptr)
    {
        IAUX_EXPECT_TRUE(group->isStickySize());
    }

    layoutDialog(layout._dialog, 2100, 1700);
    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outlinerWidth);
    IAUX_EXPECT_EQUAL(panel->getActualWidth(), panelWidth);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewportWidth + 500);

    layoutDialog(layout._dialog, 1400, 1300);
    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outlinerWidth);
    IAUX_EXPECT_EQUAL(panel->getActualWidth(), panelWidth);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewportWidth - 200);

    (panel->*getMaterialsDockingTestAccess(MaterialsDockingTestUndock()))();
    layoutDialog(layout._dialog, 1600, 1400);
    (panel->*getMaterialsDockingTestAccess(MaterialsDockingTestDock()))();
    layoutDialog(layout._dialog, 1600, 1400);
    const int32 reopenedWidth = panel->getActualWidth();
    layoutDialog(layout._dialog, 2000, 1600);
    IAUX_EXPECT_TRUE(panel->isStickySize());
    IAUX_EXPECT_EQUAL(panel->getActualWidth(), reopenedWidth);

    (panel->*getMaterialsDockingTestAccess(MaterialsDockingTestUndock()))();
    delete panel;
    destroyLayout(layout);
}

IAUX_TEST(MaterialsPanelTests, DeleteMaterialRemovesOnlyConfirmedProjectMaterial)
{
    MaterialsThemeScope theme;
    auto &resources = iResourceManager::getInstance();
    auto &project = iProject::getInstance();

    std::filesystem::path data = std::filesystem::canonical("/proc/self/exe").parent_path();
    while (data != data.parent_path() && !std::filesystem::exists(data / "data" / "igor_resource_dictionary.json"))
    {
        data = data.parent_path();
    }
    data /= "data";
    resources.setLoadMode(iResourceManagerLoadMode::Synchronized);
    resources.addSearchPath(iaString(data.string().c_str()));
    resources.clearResourceDictionary();

    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "igor_materials_panel_delete";
    std::filesystem::remove_all(folder);
    const auto example = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "examples" / "01_scripting";
    std::filesystem::copy(example, folder, std::filesystem::copy_options::recursive);
    const iaString projectFile((folder / "project_config.project").string().c_str());
    project.load(projectFile, iProject::iMode::Edit);

    iActionContextPtr context = std::make_shared<iFilesystemActionContext>(project.getProjectPath() + IGOR_PATHSEPARATOR + "materials");
    auto create = [&]() {
        const auto before = resources.getDictionaryResourceIDs();
        iActionManager::getInstance().getAction("igor:create_material")->execute(*context);
        for (const auto &id : resources.getDictionaryResourceIDs())
        {
            if (std::find(before.begin(), before.end(), id) == before.end())
            {
                return id;
            }
        }
        return iResourceID::getInvalid();
    };
    const iResourceID savedID = create();
    const iResourceID otherID = create();
    project.save();
    const iResourceID unsavedID = create();
    const iaString otherFilename = resources.getFilename(otherID);
    const std::filesystem::path otherFile = folder / otherFilename.getData();
    const std::filesystem::path unsavedFile = folder / resources.getFilename(unsavedID).getData();
    IAUX_EXPECT_TRUE(savedID.isValid() && otherID.isValid() && unsavedID.isValid());

    MaterialsPanel *panel = new MaterialsPanel();
    MaterialsSelectionRecorder recorder;
    panel->getResourceSelectionChangedEvent().add(ResourceSelectionChangedDelegate(&recorder, &MaterialsSelectionRecorder::onChanged));
    auto refresh = [&]() {
        (panel->*getMaterialsPanelAccess(MaterialsRefreshAccess()))(true);
    };
    refresh();

    auto &menu = panel->*getMaterialsPanelAccess(MaterialsMenuAccess());
    auto projectList = panel->*getMaterialsPanelAccess(MaterialsProjectListAccess());
    auto engineList = panel->*getMaterialsPanelAccess(MaterialsEngineListAccess());
    auto openMenu = [&](iWidgetPtr source) -> iWidgetButtonPtr {
        if (source == nullptr)
        {
            return nullptr;
        }
        source->getContextMenuEvent()(source);
        return findMaterialsButton(&menu, "Delete material");
    };
    auto update = [&]() {
        iWidgetManager::getInstance().onUpdate();
    };

    projectList->getContextMenuEvent()(projectList);
    IAUX_EXPECT_TRUE(findMaterialsButton(&menu, "Create material") != nullptr);
    IAUX_EXPECT_TRUE(findMaterialsButton(&menu, "Delete material") == nullptr);
    menu.close();

    MaterialPanelItem *engineItem = nullptr;
    for (auto child : engineList->getChildren())
    {
        engineItem = dynamic_cast<MaterialPanelItem *>(child);
        if (engineItem != nullptr)
        {
            break;
        }
    }
    IAUX_EXPECT_TRUE(engineItem != nullptr);
    if (engineItem != nullptr)
    {
        const iResourceID engineID = engineItem->getResourceID();
        engineItem->getContextMenuEvent()(engineItem);
        auto engineDelete = findMaterialsButton(&menu, "Delete material");
        IAUX_EXPECT_TRUE(engineDelete == nullptr || !engineDelete->isEnabled());
        menu.close();

        (panel->*getMaterialsPanelAccess(MaterialsContextAccess()))(engineItem);
        engineDelete = findMaterialsButton(&menu, "Delete material");
        IAUX_EXPECT_TRUE(engineDelete == nullptr || !engineDelete->isEnabled());
        menu.close();
        IAUX_EXPECT_TRUE(resources.isEngineResource(engineID));
        IAUX_EXPECT_FALSE(resources.getFilename(engineID).isEmpty());
    }

    auto item = findMaterialItem(projectList, savedID);
    IAUX_EXPECT_TRUE(item != nullptr);
    auto other = findMaterialItem(projectList, otherID);
    if (other != nullptr)
    {
        other->getParent()->setSelection({other});
    }
    if (item != nullptr)
    {
        projectList->clearSelection();
        projectList->setSelection({item});
    }
    IAUX_EXPECT_TRUE(recorder._last == savedID);

    auto deleteButton = openMenu(item);
    IAUX_EXPECT_TRUE(deleteButton != nullptr);
    if (deleteButton != nullptr)
    {
        deleteButton->getClickEvent()(deleteButton);
        update();
        auto no = findConfirmationButton("No");
        IAUX_EXPECT_TRUE(no != nullptr);
        if (no != nullptr)
        {
            no->getClickEvent()(no);
            update();
        }
        IAUX_EXPECT_TRUE(std::filesystem::exists(folder / "materials" / "material.mat"));
        IAUX_EXPECT_TRUE(resources.getResourceID("materials/material.mat") == savedID);

        deleteButton = openMenu(findMaterialItem(projectList, savedID));
        IAUX_EXPECT_TRUE(deleteButton != nullptr);
        if (deleteButton != nullptr)
        {
            deleteButton->getClickEvent()(deleteButton);
            update();
            auto yes = findConfirmationButton("Yes");
            IAUX_EXPECT_TRUE(yes != nullptr);
            if (yes != nullptr)
            {
                yes->getClickEvent()(yes);
                update();
            }
        }
    }

    IAUX_EXPECT_FALSE(std::filesystem::exists(folder / "materials" / "material.mat"));
    IAUX_EXPECT_TRUE(resources.getFilename(savedID).isEmpty());
    IAUX_EXPECT_TRUE(findMaterialItem(projectList, savedID) == nullptr);
    IAUX_EXPECT_FALSE(recorder._last.isValid());
    IAUX_EXPECT_TRUE(recorder._count >= 2);
    IAUX_EXPECT_TRUE(project.isModified());
    IAUX_EXPECT_TRUE(std::filesystem::exists(otherFile));

    deleteButton = openMenu(findMaterialItem(projectList, unsavedID));
    IAUX_EXPECT_TRUE(deleteButton != nullptr);
    if (deleteButton != nullptr)
    {
        deleteButton->getClickEvent()(deleteButton);
        update();
        auto yes = findConfirmationButton("Yes");
        IAUX_EXPECT_TRUE(yes != nullptr);
        if (yes != nullptr)
        {
            yes->getClickEvent()(yes);
            update();
        }
    }
    IAUX_EXPECT_TRUE(resources.getFilename(unsavedID).isEmpty());

    project.save();
    IAUX_EXPECT_FALSE(std::filesystem::exists(folder / "materials" / "material.mat"));
    IAUX_EXPECT_FALSE(std::filesystem::exists(unsavedFile));

    panel->getResourceSelectionChangedEvent().remove(ResourceSelectionChangedDelegate(&recorder, &MaterialsSelectionRecorder::onChanged));
    delete panel;
    (iWidgetManager::getInstance().*getMaterialsDockingTestAccess(MaterialsDockingTestFlushDeleteQueue()))();

    project.unload();
    project.load(projectFile, iProject::iMode::Edit);
    IAUX_EXPECT_TRUE(resources.getFilename(savedID).isEmpty());
    IAUX_EXPECT_TRUE(resources.getFilename(unsavedID).isEmpty());
    IAUX_EXPECT_TRUE(resources.getResourceID(otherFilename) == otherID);
    project.unload();
    std::filesystem::remove_all(folder);
}
