#include <iaux/test/iaTest.h>

#include <algorithm>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/layouts/iWidgetBoxLayout.h>
#include <igor/ui/widgets/iWidgetSpacer.h>
#include <igor/ui/widgets/iWidgetTabs.h>
#include <igor/system/iMouse.h>
#include <igor/ui/theme/iWidgetTheme.h>

#include <memory>

using namespace igor;

namespace
{
    struct TabsTestTraverseContentSize
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getTabsTestAccess(TabsTestTraverseContentSize);
    };

    struct TabsTestTraverseAlignment
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getTabsTestAccess(TabsTestTraverseAlignment);
    };

    struct TabsTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getTabsTestAccess(TabsTestFlushDeleteQueue);
    };


    struct TabsTestScale
    {
        typedef float32 *type;
        friend type getTabsTestAccess(TabsTestScale);
    };

    template <typename Tag, typename Tag::type Member>
    struct TabsTestAccess
    {
        friend typename Tag::type getTabsTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct TabsTestAccess<TabsTestTraverseContentSize, &iWidgetManager::traverseContentSize>;
    template struct TabsTestAccess<TabsTestScale, &iWidget::s_scale>;
    template struct TabsTestAccess<TabsTestTraverseAlignment, &iWidgetManager::traverseAlignment>;
    template struct TabsTestAccess<TabsTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;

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
        (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestTraverseContentSize()))(dialog);
        (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestTraverseAlignment()))(dialog, 0, 0, width, height);
    }

    void destroyDialog(iDialogPtr dialog)
    {
        delete dialog;
        (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestFlushDeleteQueue()))();
    }


    void createTabsTestModules()
    {
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
        }

        if (!iMouse::isInstantiated())
        {
            iMouse::createInstance();
        }
    }

    int32 s_changeCount = 0;

    void onTabsChanged(iWidgetPtr source)
    {
        s_changeCount++;
    }

    class TabsTestTheme : public iWidgetTheme
    {
    public:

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
            return nullptr;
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

}

IAUX_TEST(TabsTests, NewTabsHaveNoPages)
{
    createTabsTestModules();

    iWidgetTabsPtr tabs = new iWidgetTabs();

    IAUX_EXPECT_EQUAL(tabs->getPageCount(), 0);
    IAUX_EXPECT_EQUAL(tabs->getCurrentIndex(), -1);
    IAUX_EXPECT_TRUE(tabs->getCurrentPage() == nullptr);

    delete tabs;
    (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestFlushDeleteQueue()))();
}

IAUX_TEST(TabsTests, AddPageShowsFirstPage)
{
    createTabsTestModules();

    iWidgetTabsPtr tabs = new iWidgetTabs();
    iWidgetSpacerPtr first = new iWidgetSpacer(100, 50);
    iWidgetSpacerPtr second = new iWidgetSpacer(100, 50);

    IAUX_EXPECT_EQUAL(tabs->addPage("First", first), 0);
    IAUX_EXPECT_EQUAL(tabs->addPage("Second", second), 1);

    IAUX_EXPECT_EQUAL(tabs->getPageCount(), 2);
    IAUX_EXPECT_EQUAL(tabs->getCurrentIndex(), 0);
    IAUX_EXPECT_TRUE(tabs->getCurrentPage() == first);
    IAUX_EXPECT_TRUE(tabs->getPage(1) == second);
    IAUX_EXPECT_EQUAL(tabs->getPageTitle(0), iaString("First"));
    IAUX_EXPECT_EQUAL(tabs->getPageTitle(1), iaString("Second"));
    IAUX_EXPECT_TRUE(first->isVisible());
    IAUX_EXPECT_FALSE(second->isVisible());

    delete tabs;
    (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestFlushDeleteQueue()))();
}

IAUX_TEST(TabsTests, SetCurrentIndexSwitchesVisiblePage)
{
    createTabsTestModules();

    iWidgetTabsPtr tabs = new iWidgetTabs();
    iWidgetSpacerPtr first = new iWidgetSpacer(100, 50);
    iWidgetSpacerPtr second = new iWidgetSpacer(100, 50);
    iWidgetSpacerPtr third = new iWidgetSpacer(100, 50);
    tabs->addPage("First", first);
    tabs->addPage("Second", second);
    tabs->addPage("Third", third);

    tabs->setCurrentIndex(2);
    IAUX_EXPECT_EQUAL(tabs->getCurrentIndex(), 2);
    IAUX_EXPECT_TRUE(tabs->getCurrentPage() == third);
    IAUX_EXPECT_FALSE(first->isVisible());
    IAUX_EXPECT_FALSE(second->isVisible());
    IAUX_EXPECT_TRUE(third->isVisible());

    tabs->setCurrentIndex(3);
    tabs->setCurrentIndex(-1);
    IAUX_EXPECT_EQUAL(tabs->getCurrentIndex(), 2);
    IAUX_EXPECT_TRUE(third->isVisible());

    delete tabs;
    (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestFlushDeleteQueue()))();
}

IAUX_TEST(TabsTests, ClickingTabButtonSelectsPageAndNotifies)
{
    createTabsTestModules();

    iWidgetTabsPtr tabs = new iWidgetTabs();
    iWidgetSpacerPtr first = new iWidgetSpacer(100, 50);
    iWidgetSpacerPtr second = new iWidgetSpacer(100, 50);
    tabs->addPage("First", first);
    tabs->addPage("Second", second);

    s_changeCount = 0;
    tabs->getChangeEvent().add(iChangeDelegate(&onTabsChanged));

    iWidgetButtonPtr secondTab = tabs->getTabButton(1);
    IAUX_EXPECT_TRUE(secondTab != nullptr);
    if (secondTab != nullptr)
    {
        secondTab->getClickEvent()(secondTab);
    }

    IAUX_EXPECT_EQUAL(tabs->getCurrentIndex(), 1);
    IAUX_EXPECT_TRUE(second->isVisible());
    IAUX_EXPECT_FALSE(first->isVisible());
    IAUX_EXPECT_EQUAL(s_changeCount, 1);

    tabs->setCurrentIndex(1);
    IAUX_EXPECT_EQUAL(s_changeCount, 1);

    tabs->getChangeEvent().remove(iChangeDelegate(&onTabsChanged));

    delete tabs;
    (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestFlushDeleteQueue()))();
}

IAUX_TEST(BoxLayoutTests, StretchedChildPushesFollowingSiblings)
{
    createTabsTestModules();
    iDialogPtr dialog = new iDialog();
    dialog->setHeaderEnabled(false);

    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, dialog);
    layout->setSpacing(0);
    layout->setStretchIndex(0);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setVerticalAlignment(iVerticalAlignment::Stretch);

    iWidgetSpacerPtr scroll = new iWidgetSpacer(100, 20, false, layout);
    scroll->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    scroll->setVerticalAlignment(iVerticalAlignment::Stretch);

    iWidgetSpacerPtr footer = new iWidgetSpacer(100, 30, false, layout);

    layoutDialog(dialog, 400, 500);

    IAUX_EXPECT_EQUAL(footer->getActualPosY() + footer->getActualHeight(), layout->getActualPosY() + layout->getActualHeight());
    IAUX_EXPECT_TRUE(footer->getActualPosY() >= scroll->getActualPosY() + scroll->getActualHeight());
    IAUX_EXPECT_EQUAL(scroll->getActualHeight(), layout->getActualHeight() - footer->getActualHeight());

    destroyDialog(dialog);
}

IAUX_TEST(BoxLayoutTests, SpacingMatchesBetweenMinSizeAndChildPositions)
{
    createTabsTestModules();
    iDialogPtr dialog = new iDialog();
    dialog->setHeaderEnabled(false);

    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, dialog);
    layout->setSpacing(10);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setVerticalAlignment(iVerticalAlignment::Top);

    iWidgetSpacerPtr first = new iWidgetSpacer(100, 30, false, layout);
    iWidgetSpacerPtr second = new iWidgetSpacer(100, 30, false, layout);
    iWidgetSpacerPtr third = new iWidgetSpacer(100, 30, false, layout);

    float32 &scale = *getTabsTestAccess(TabsTestScale());
    const float32 previousScale = scale;
    scale = 2.0f;

    layoutDialog(dialog, 400, 500);

    const int32 gap1 = second->getActualPosY() - (first->getActualPosY() + first->getActualHeight());
    const int32 gap2 = third->getActualPosY() - (second->getActualPosY() + second->getActualHeight());
    IAUX_EXPECT_EQUAL(gap1, gap2);
    IAUX_EXPECT_EQUAL(gap1, static_cast<int32>(10 * iWidget::getScale()));

    scale = previousScale;
    destroyDialog(dialog);
}

IAUX_TEST(TabsTests, MinSizeIsLargestPageOnEveryTab)
{
    createTabsTestModules();

    auto &manager = iWidgetManager::getInstance();
    const auto previousTheme = manager.getTheme();
    manager.setTheme(std::make_shared<TabsTestTheme>());

    float32 &scale = *getTabsTestAccess(TabsTestScale());
    const float32 previousScale = scale;
    scale = 1.0f;

    iDialogPtr dialog = new iDialog();
    dialog->setHeaderEnabled(false);
    dialog->setVisible(true);
    dialog->setEnabled(true);
    iWidgetTabsPtr tabs = new iWidgetTabs(dialog);

    iWidgetBoxLayoutPtr first = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    first->setSpacing(0);
    new iWidgetSpacer(60, 20, false, first);

    iWidgetBoxLayoutPtr second = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    second->setSpacing(5);
    iWidgetBoxLayoutPtr wideRow = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, second);
    wideRow->setSpacing(10);
    new iWidgetSpacer(400, 30, false, wideRow);
    new iWidgetSpacer(400, 40, false, wideRow);

    iWidgetBoxLayoutPtr third = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    third->setSpacing(5);
    new iWidgetSpacer(100, 100, false, third);
    iWidgetBoxLayoutPtr tallRow = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, third);
    tallRow->setSpacing(0);
    new iWidgetSpacer(100, 200, false, tallRow);

    iWidgetBoxLayoutPtr hidden = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, third);
    new iWidgetSpacer(2000, 2000, false, hidden);
    hidden->setVisible(false);

    tabs->addPage("", first);
    tabs->addPage("", second);
    tabs->addPage("", third);

    const int32 border = 4;
    int32 tabsWidth = 0;
    auto traverse = [&]()
    {
        (iWidgetManager::getInstance().*getTabsTestAccess(TabsTestTraverseContentSize()))(dialog);
        tabsWidth = 0;
        for (int32 i = 0; i < tabs->getPageCount(); ++i)
        {
            tabsWidth += tabs->getTabButton(i)->getMinWidth();
        }
    };

    traverse();
    const int32 expectedWidth = std::max(tabsWidth, 810 + border * 2) + border * 2;
    const int32 expectedHeight = (tabs->getTabBarHeight() + 310 + border * 2) + tabs->getTabBarHeight() + border * 2;

    IAUX_EXPECT_EQUAL(tabs->getMinWidth(), expectedWidth);
    IAUX_EXPECT_EQUAL(tabs->getMinHeight(), expectedHeight);

    for (int32 index = 0; index < tabs->getPageCount(); ++index)
    {
        tabs->setCurrentIndex(index);
        traverse();

        IAUX_EXPECT_EQUAL(tabs->getMinWidth(), expectedWidth);
        IAUX_EXPECT_EQUAL(tabs->getMinHeight(), expectedHeight);

        for (int32 i = 0; i < tabs->getPageCount(); ++i)
        {
            IAUX_EXPECT_TRUE(tabs->getPage(i)->isVisible() == (i == index));
            IAUX_EXPECT_TRUE(tabs->getPage(i)->isEnabled() == (i == index));
        }

        IAUX_EXPECT_FALSE(hidden->isVisible());
        IAUX_EXPECT_EQUAL(hidden->getMinWidth(), 0);
        IAUX_EXPECT_EQUAL(hidden->getMinHeight(), 0);
    }

    scale = previousScale;
    destroyDialog(dialog);
    manager.setTheme(previousTheme);
}
