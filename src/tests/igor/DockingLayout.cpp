#include <iaux/test/iaTest.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/layouts/iWidgetDockingLayout.h>
#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/events/iEventMouse.h>
#include <igor/system/iMouse.h>

using namespace igor;

namespace
{
    // layout traversal and deletion are private to the widget manager, explicit instantiation lets us take their addresses
    struct DockingTestTraverseContentSize
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr);
        friend type getDockingTestAccess(DockingTestTraverseContentSize);
    };

    struct DockingTestTraverseAlignment
    {
        typedef void (iWidgetManager::*type)(iWidgetPtr, int32, int32, int32, int32);
        friend type getDockingTestAccess(DockingTestTraverseAlignment);
    };

    struct DockingTestMouseMove
    {
        typedef void (iWidget::*type)(const iEventMouseMove &);
        friend type getDockingTestAccess(DockingTestMouseMove);
    };

    struct DockingTestMouseKeyDown
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyDown &);
        friend type getDockingTestAccess(DockingTestMouseKeyDown);
    };

    struct DockingTestMouseKeyUp
    {
        typedef bool (iWidget::*type)(const iEventMouseKeyUp &);
        friend type getDockingTestAccess(DockingTestMouseKeyUp);
    };

    struct DockingTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getDockingTestAccess(DockingTestFlushDeleteQueue);
    };

    template <typename Tag, typename Tag::type Member>
    struct DockingTestAccess
    {
        friend typename Tag::type getDockingTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct DockingTestAccess<DockingTestTraverseContentSize, &iWidgetManager::traverseContentSize>;
    template struct DockingTestAccess<DockingTestTraverseAlignment, &iWidgetManager::traverseAlignment>;
    template struct DockingTestAccess<DockingTestMouseMove, &iWidget::onMouseMove>;
    template struct DockingTestAccess<DockingTestMouseKeyDown, &iWidget::onMouseKeyDown>;
    template struct DockingTestAccess<DockingTestMouseKeyUp, &iWidget::onMouseKeyUp>;
    template struct DockingTestAccess<DockingTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;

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
        (iWidgetManager::getInstance().*getDockingTestAccess(DockingTestTraverseContentSize()))(dialog);
        (iWidgetManager::getInstance().*getDockingTestAccess(DockingTestTraverseAlignment()))(dialog, 0, 0, width, height);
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

    void destroyLayout(MicaLayout &layout)
    {
        delete layout._dialog;
        (iWidgetManager::getInstance().*getDockingTestAccess(DockingTestFlushDeleteQueue()))();
    }

    /*! drags the splitter of the given widget by the given offset
     */
    void dragSplitter(iWidgetPtr splitter, const iaVector2f &from, const iaVector2f &offset)
    {
        (splitter->*getDockingTestAccess(DockingTestMouseMove()))(iEventMouseMove(nullptr, from, from));
        bool consumed = (splitter->*getDockingTestAccess(DockingTestMouseKeyDown()))(iEventMouseKeyDown(nullptr, iKeyCode::MouseLeft, from));

        const iaVector2f to = from + offset;
        (splitter->*getDockingTestAccess(DockingTestMouseMove()))(iEventMouseMove(nullptr, from, to));
        (splitter->*getDockingTestAccess(DockingTestMouseKeyUp()))(iEventMouseKeyUp(nullptr, iKeyCode::MouseLeft, to));
    }
}

IAUX_TEST(DockingLayoutTests, SideSectionsKeepWidthWhenWindowResizes)
{
    MicaLayout layout = createMicaLayout(true);
    layoutDialog(layout._dialog, 1000, 800);

    const int32 outliner = layout._outliner->getActualWidth();
    const int32 properties = layout._properties->getActualWidth();
    const int32 viewport = layout._viewport->getActualWidth();

    IAUX_EXPECT_TRUE(outliner > 0);
    IAUX_EXPECT_TRUE(properties > 0);

    layoutDialog(layout._dialog, 1500, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewport + 500);

    layoutDialog(layout._dialog, 800, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewport - 200);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutTests, BottomSectionKeepsHeightWhenWindowResizes)
{
    MicaLayout layout = createMicaLayout(true);
    layoutDialog(layout._dialog, 1000, 800);

    const int32 assetBrowser = layout._assetBrowser->getActualHeight();
    const int32 viewport = layout._viewport->getActualHeight();

    layoutDialog(layout._dialog, 1000, 1100);

    IAUX_EXPECT_EQUAL(layout._assetBrowser->getActualHeight(), assetBrowser);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualHeight(), viewport + 300);

    layoutDialog(layout._dialog, 1000, 600);

    IAUX_EXPECT_EQUAL(layout._assetBrowser->getActualHeight(), assetBrowser);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualHeight(), viewport - 200);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutTests, DraggedSplitterSizeSticksAcrossResizes)
{
    MicaLayout layout = createMicaLayout(true);
    layoutDialog(layout._dialog, 1000, 800);

    const int32 outliner = layout._outliner->getActualWidth();
    const int32 properties = layout._properties->getActualWidth();
    const int32 viewport = layout._viewport->getActualWidth();

    // drag the splitter between outliner and the rest 50 pixels to the right
    const iaVector2f from(layout._root->getActualPosX() + layout._root->getActualWidth() * layout._root->getRatio(), 400);
    dragSplitter(layout._root, from, iaVector2f(50, 0));
    layoutDialog(layout._dialog, 1000, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner + 50);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewport - 50);

    layoutDialog(layout._dialog, 1400, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner + 50);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), viewport - 50 + 400);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutTests, NestedDocksOnOneSideKeepTheirWidths)
{
    if (!iWidgetManager::isInstantiated())
    {
        iWidgetManager::createInstance();
    }

    iDialogPtr dialog = new iDialog();
    dialog->setHeaderEnabled(false);

    iWidgetDockingLayoutPtr docking = new iWidgetDockingLayout(dialog);
    iWidgetSplitterPtr root = static_cast<iWidgetSplitterPtr>(docking->getChildren()[0]);
    iWidgetSplitterPtr leftGroup = new iWidgetSplitter(true);
    iWidgetSplitterPtr rightGroup = new iWidgetSplitter(true);

    iDialogPtr leftA = createSection("leftA");
    iDialogPtr leftB = createSection("leftB");
    iDialogPtr center = createSection("center");
    iDialogPtr right = createSection("right");

    // (leftA | leftB) | (center | right)
    root->setOrientation(iSplitterOrientation::Vertical);
    root->setRatio(0.3f);
    root->addWidget(leftGroup);
    root->addWidget(rightGroup);

    leftGroup->setOrientation(iSplitterOrientation::Vertical);
    leftGroup->setRatio(0.5f);
    leftGroup->addWidget(leftA);
    leftGroup->addWidget(leftB);

    rightGroup->setOrientation(iSplitterOrientation::Vertical);
    rightGroup->setRatio(0.7f);
    rightGroup->addWidget(center);
    rightGroup->addWidget(right);

    leftA->setStickySize(true);
    leftB->setStickySize(true);
    right->setStickySize(true);

    layoutDialog(dialog, 1000, 800);

    const int32 a = leftA->getActualWidth();
    const int32 b = leftB->getActualWidth();
    const int32 r = right->getActualWidth();
    const int32 c = center->getActualWidth();

    layoutDialog(dialog, 1600, 800);

    IAUX_EXPECT_EQUAL(leftA->getActualWidth(), a);
    IAUX_EXPECT_EQUAL(leftB->getActualWidth(), b);
    IAUX_EXPECT_EQUAL(right->getActualWidth(), r);
    IAUX_EXPECT_EQUAL(center->getActualWidth(), c + 600);

    layoutDialog(dialog, 900, 800);

    IAUX_EXPECT_EQUAL(leftA->getActualWidth(), a);
    IAUX_EXPECT_EQUAL(leftB->getActualWidth(), b);
    IAUX_EXPECT_EQUAL(right->getActualWidth(), r);
    IAUX_EXPECT_EQUAL(center->getActualWidth(), c - 100);

    delete dialog;
    (iWidgetManager::getInstance().*getDockingTestAccess(DockingTestFlushDeleteQueue()))();
}

IAUX_TEST(DockingLayoutTests, CenterShrinksBeforeStickySections)
{
    MicaLayout layout = createMicaLayout(true);
    layout._viewport->setMinSize(200, 10);
    layoutDialog(layout._dialog, 1000, 800);

    const int32 outliner = layout._outliner->getActualWidth();
    const int32 properties = layout._properties->getActualWidth();

    // shrink so that the center reaches its minimum but the docks still fit
    layoutDialog(layout._dialog, outliner + properties + 200 + 2, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);
    IAUX_EXPECT_EQUAL(layout._viewport->getActualWidth(), 200);

    // shrink further, now the docks have to give way
    layoutDialog(layout._dialog, outliner + properties + 100 + 2, 800);

    IAUX_EXPECT_TRUE(layout._viewport->getActualWidth() >= 200);
    IAUX_EXPECT_TRUE(layout._outliner->getActualWidth() < outliner);
    IAUX_EXPECT_TRUE(layout._properties->getActualWidth() < properties);

    // growing again restores the remembered dock sizes
    layoutDialog(layout._dialog, 1000, 800);

    IAUX_EXPECT_EQUAL(layout._outliner->getActualWidth(), outliner);
    IAUX_EXPECT_EQUAL(layout._properties->getActualWidth(), properties);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutTests, SectionsWithoutStickySizeKeepRatio)
{
    MicaLayout layout = createMicaLayout(false);
    layoutDialog(layout._dialog, 1000, 800);

    const int32 outliner = layout._outliner->getActualWidth();

    layoutDialog(layout._dialog, 2000, 800);

    IAUX_EXPECT_TRUE(layout._outliner->getActualWidth() > outliner + 50);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutTests, StickySectionMovedToOtherOrientationStaysSticky)
{
    if (!iWidgetManager::isInstantiated())
    {
        iWidgetManager::createInstance();
    }

    iDialogPtr dialog = new iDialog();
    dialog->setHeaderEnabled(false);

    iWidgetDockingLayoutPtr docking = new iWidgetDockingLayout(dialog);
    iWidgetSplitterPtr root = static_cast<iWidgetSplitterPtr>(docking->getChildren()[0]);

    iDialogPtr dock = createSection("dock");
    iDialogPtr center = createSection("center");

    // dock | center
    root->setOrientation(iSplitterOrientation::Vertical);
    root->setRatio(0.2f);
    root->addWidget(dock);
    root->addWidget(center);
    dock->setStickySize(true);

    layoutDialog(dialog, 1000, 800);

    const int32 dockWidth = dock->getActualWidth();
    IAUX_EXPECT_TRUE(dockWidth > 0);

    // move the dock below the center
    root->removeWidget(dock);
    root->removeWidget(center);
    root->setOrientation(iSplitterOrientation::Horizontal);
    root->setRatio(0.75f);
    root->addWidget(center);
    root->addWidget(dock);

    layoutDialog(dialog, 1000, 800);

    const int32 dockHeight = dock->getActualHeight();
    const int32 centerHeight = center->getActualHeight();
    IAUX_EXPECT_TRUE(dockHeight > 0);
    IAUX_EXPECT_TRUE(dockHeight != dockWidth);

    IAUX_EXPECT_TRUE(dock->isStickySize());

    layoutDialog(dialog, 1400, 1100);

    IAUX_EXPECT_EQUAL(dock->getActualHeight(), dockHeight);
    IAUX_EXPECT_EQUAL(center->getActualHeight(), centerHeight + 300);
    IAUX_EXPECT_EQUAL(dock->getActualWidth(), 1400);

    layoutDialog(dialog, 1000, 600);

    IAUX_EXPECT_EQUAL(dock->getActualHeight(), dockHeight);
    IAUX_EXPECT_EQUAL(center->getActualHeight(), centerHeight - 200);

    // moving back to the side restores the remembered width
    root->removeWidget(dock);
    root->removeWidget(center);
    root->setOrientation(iSplitterOrientation::Vertical);
    root->addWidget(dock);
    root->addWidget(center);

    layoutDialog(dialog, 1400, 1100);

    IAUX_EXPECT_EQUAL(dock->getActualWidth(), dockWidth);

    delete dialog;
    (iWidgetManager::getInstance().*getDockingTestAccess(DockingTestFlushDeleteQueue()))();
}
