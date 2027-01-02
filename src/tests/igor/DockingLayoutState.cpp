//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'\__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#include <iaux/test/iaTest.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/layouts/iWidgetDockingLayout.h>
#include <igor/ui/layouts/iDockingLayoutState.h>
#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/system/iMouse.h>

#include <json.hpp>

using namespace igor;

namespace
{
    struct LayoutTestFlushDeleteQueue
    {
        typedef void (iWidgetManager::*type)();
        friend type getLayoutTestAccess(LayoutTestFlushDeleteQueue);
    };

    template <typename Tag, typename Tag::type Member>
    struct LayoutTestAccess
    {
        friend typename Tag::type getLayoutTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct LayoutTestAccess<LayoutTestFlushDeleteQueue, &iWidgetManager::flushDeleteQueue>;

    void flushDeletedWidgets()
    {
        (iWidgetManager::getInstance().*getLayoutTestAccess(LayoutTestFlushDeleteQueue()))();
    }

    iDialogPtr createPanel(const iaString &title)
    {
        iDialogPtr dialog = new iDialog();
        dialog->setTitle(title);
        dialog->setDockable(true);
        dialog->setMinSize(10, 10);
        dialog->setEnabled();
        dialog->setVisible();
        return dialog;
    }

    /*! builds the Mica layout: outliner | (viewport / asset browser) | properties, plus the materials panel below the outliner

    outliner and materials share a horizontal splitter that sits in the left slot of the root splitter
    */
    struct MicaLayout
    {
        iDialogPtr _dialog;
        iWidgetDockingLayoutPtr _docking;
        iWidgetSplitterPtr _root;
        iWidgetSplitterPtr _left;
        iWidgetSplitterPtr _splitter0;
        iWidgetSplitterPtr _splitter1;
        iDialogPtr _outliner;
        iDialogPtr _materials;
        iDialogPtr _viewport;
        iDialogPtr _assetBrowser;
        iDialogPtr _properties;
        iDialogPtr _terrainEditor;

        std::vector<iDialogPtr> panels() const
        {
            return {_outliner, _materials, _viewport, _assetBrowser, _properties, _terrainEditor};
        }
    };

    MicaLayout createMicaLayout()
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

        layout._docking = new iWidgetDockingLayout(layout._dialog);
        layout._root = layout._docking->getRootSplitter();
        layout._left = new iWidgetSplitter(true);
        layout._splitter0 = new iWidgetSplitter(true);
        layout._splitter1 = new iWidgetSplitter(true);

        layout._outliner = createPanel("Outliner");
        layout._materials = createPanel("Materials");
        layout._viewport = createPanel("Viewport");
        layout._assetBrowser = createPanel("Asset Browser");
        layout._properties = createPanel("Properties Editor");
        layout._terrainEditor = createPanel("Voxel Terrain Editor");
        layout._terrainEditor->setEnabled(false);
        layout._terrainEditor->setVisible(false);

        layout._root->setOrientation(iSplitterOrientation::Vertical);
        layout._root->setRatio(0.15f);
        layout._root->addWidget(layout._left);
        layout._root->addWidget(layout._splitter0);

        layout._left->setOrientation(iSplitterOrientation::Horizontal);
        layout._left->setRatio(0.6f);
        layout._left->addWidget(layout._outliner);
        layout._left->addWidget(layout._materials);

        layout._splitter0->setOrientation(iSplitterOrientation::Vertical);
        layout._splitter0->setRatio(0.8f);
        layout._splitter0->addWidget(layout._splitter1);
        layout._splitter0->addWidget(layout._properties);

        layout._splitter1->setOrientation(iSplitterOrientation::Horizontal);
        layout._splitter1->setRatio(0.7f);
        layout._splitter1->addWidget(layout._viewport);
        layout._splitter1->addWidget(layout._assetBrowser);

        layout._outliner->setStickySize();
        layout._materials->setStickySize();
        layout._properties->setStickySize();
        layout._assetBrowser->setStickySize();

        return layout;
    }

    void destroyLayout(MicaLayout &layout)
    {
        for (auto panel : layout.panels())
        {
            if (panel->hasParent())
            {
                panel->getParent()->removeWidget(panel);
            }
            delete panel;
        }

        delete layout._dialog;
        flushDeletedWidgets();
    }

    const iDockingLayoutNode *findPanel(const iDockingLayoutNode &node, const iaString &id)
    {
        if (node._type == iDockingLayoutNodeType::Panel)
        {
            return node._panel == id ? &node : nullptr;
        }

        for (const auto &child : node._children)
        {
            const iDockingLayoutNode *found = findPanel(child, id);
            if (found != nullptr)
            {
                return found;
            }
        }

        return nullptr;
    }
}

IAUX_TEST(DockingLayoutStateTests, CapturesNestedSplittersWithRatiosAndStickyFlags)
{
    MicaLayout layout = createMicaLayout();

    const iDockingLayoutState state = captureDockingLayout(layout._docking, layout.panels());

    IAUX_EXPECT_TRUE(state._root._type == iDockingLayoutNodeType::Splitter);
    IAUX_EXPECT_TRUE(state._root._orientation == iSplitterOrientation::Vertical);
    IAUX_EXPECT_NEAR(state._root._ratio, 0.15f, 1e-5f);
    IAUX_EXPECT_EQUAL(state._root._children.size(), 2u);

    const iDockingLayoutNode &left = state._root._children[0];
    IAUX_EXPECT_TRUE(left._type == iDockingLayoutNodeType::Splitter);
    IAUX_EXPECT_TRUE(left._orientation == iSplitterOrientation::Horizontal);
    IAUX_EXPECT_NEAR(left._ratio, 0.6f, 1e-5f);
    IAUX_EXPECT_EQUAL(left._children.size(), 2u);
    IAUX_EXPECT_EQUAL(left._children[0]._panel, iaString("Outliner"));
    IAUX_EXPECT_TRUE(left._children[0]._sticky);
    IAUX_EXPECT_EQUAL(left._children[1]._panel, iaString("Materials"));
    IAUX_EXPECT_TRUE(left._children[1]._sticky);

    const iDockingLayoutNode &splitter0 = state._root._children[1];
    IAUX_EXPECT_NEAR(splitter0._ratio, 0.8f, 1e-5f);
    const iDockingLayoutNode &splitter1 = splitter0._children[0];
    IAUX_EXPECT_TRUE(splitter1._orientation == iSplitterOrientation::Horizontal);
    IAUX_EXPECT_NEAR(splitter1._ratio, 0.7f, 1e-5f);
    IAUX_EXPECT_EQUAL(splitter1._children[0]._panel, iaString("Viewport"));
    IAUX_EXPECT_FALSE(splitter1._children[0]._sticky);
    IAUX_EXPECT_TRUE(splitter1._children[1]._sticky);

    IAUX_EXPECT_TRUE(state._floating.empty());
    IAUX_EXPECT_EQUAL(state._hidden.size(), 1u);
    IAUX_EXPECT_EQUAL(state._hidden[0], iaString("Voxel Terrain Editor"));

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutStateTests, SerializationRoundTripKeepsTreeFloatingAndHiddenPanels)
{
    MicaLayout layout = createMicaLayout();

    layout._properties->getParent()->removeWidget(layout._properties);
    layout._properties->setHorizontalAlignment(iHorizontalAlignment::Absolute);
    layout._properties->setVerticalAlignment(iVerticalAlignment::Absolute);
    layout._properties->setPos(iaVector2f(640, 120));
    layout._properties->setMinSize(320, 480);

    iDockingLayoutState state = captureDockingLayout(layout._docking, layout.panels());
    state._windowWidth = 1600;
    state._windowHeight = 900;

    const iaString text = serializeDockingLayouts(state);
    iDockingLayoutState restored;
    IAUX_EXPECT_TRUE(deserializeDockingLayouts(text, restored));

    IAUX_EXPECT_EQUAL(restored._windowWidth, 1600);
    IAUX_EXPECT_EQUAL(restored._windowHeight, 900);
    IAUX_EXPECT_NEAR(restored._root._ratio, 0.15f, 1e-5f);
    IAUX_EXPECT_EQUAL(restored._root._children[0]._children[1]._panel, iaString("Materials"));
    IAUX_EXPECT_TRUE(restored._root._children[0]._children[1]._sticky);

    const iDockingLayoutNode &splitter1 = restored._root._children[1]._children[0];
    IAUX_EXPECT_TRUE(splitter1._orientation == iSplitterOrientation::Horizontal);
    IAUX_EXPECT_NEAR(splitter1._ratio, 0.7f, 1e-5f);

    IAUX_EXPECT_EQUAL(restored._floating.size(), 1u);
    IAUX_EXPECT_EQUAL(restored._floating[0]._panel, iaString("Properties Editor"));
    IAUX_EXPECT_EQUAL(restored._floating[0]._x, 640);
    IAUX_EXPECT_EQUAL(restored._floating[0]._y, 120);
    IAUX_EXPECT_EQUAL(restored._floating[0]._width, 320);
    IAUX_EXPECT_EQUAL(restored._floating[0]._height, 480);
    IAUX_EXPECT_TRUE(restored._floating[0]._width >= 320);
    IAUX_EXPECT_TRUE(restored._floating[0]._height >= 480);

    IAUX_EXPECT_EQUAL(restored._hidden.size(), 1u);
    IAUX_EXPECT_EQUAL(restored._hidden[0], iaString("Voxel Terrain Editor"));

    IAUX_EXPECT_TRUE(isDockingLayoutCompatible(restored, layout.panels()));

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutStateTests, SerializedFormatKeepsRoomForNamedProfiles)
{
    iDockingLayoutState state;
    state._root._type = iDockingLayoutNodeType::Splitter;
    state._hidden.push_back("Materials");

    const iaString text = serializeDockingLayouts(state);
    std::vector<char> buffer(text.getUTF8Size() + 1);
    text.getUTF8(buffer.data(), buffer.size());
    const json document = json::parse(buffer.data());

    IAUX_EXPECT_TRUE(document.contains("version"));
    IAUX_EXPECT_TRUE(document.contains("layouts"));
    IAUX_EXPECT_TRUE(document["layouts"].is_object());
    IAUX_EXPECT_TRUE(document["layouts"].contains("last"));
    IAUX_EXPECT_TRUE(document["layouts"]["last"].contains("root"));
    IAUX_EXPECT_TRUE(document["layouts"]["last"].contains("hidden"));
}

IAUX_TEST(DockingLayoutStateTests, MalformedOrMissingLayoutIsRejected)
{
    iDockingLayoutState state;

    IAUX_EXPECT_FALSE(deserializeDockingLayouts("", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{ this is not json", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("[]", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 1}", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 1, \"layouts\": {\"profiles\": {}}}", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 1, \"layouts\": {\"last\": {\"root\": {\"type\": \"panel\"}}}}", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 1, \"layouts\": {\"last\": {\"root\": {\"type\": \"splitter\", \"orientation\": \"diagonal\", \"ratio\": 0.5, \"children\": []}}}}", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 1, \"layouts\": {\"last\": {\"root\": {\"type\": \"splitter\", \"orientation\": \"vertical\", \"ratio\": \"half\", \"children\": []}}}}", state));
    IAUX_EXPECT_FALSE(deserializeDockingLayouts("{\"version\": 99, \"layouts\": {\"last\": {\"root\": {\"type\": \"splitter\", \"orientation\": \"vertical\", \"ratio\": 0.5, \"children\": []}}}}", state));
}

IAUX_TEST(DockingLayoutStateTests, UnknownOrMissingPanelsAreIncompatible)
{
    MicaLayout layout = createMicaLayout();
    const iDockingLayoutState state = captureDockingLayout(layout._docking, layout.panels());

    IAUX_EXPECT_TRUE(isDockingLayoutCompatible(state, layout.panels()));

    iDockingLayoutState unknown = state;
    unknown._hidden[0] = "Some Future Panel";
    IAUX_EXPECT_FALSE(isDockingLayoutCompatible(unknown, layout.panels()));

    iDockingLayoutState missing = state;
    missing._hidden.clear();
    IAUX_EXPECT_FALSE(isDockingLayoutCompatible(missing, layout.panels()));

    iDockingLayoutState duplicate = state;
    duplicate._hidden.push_back("Outliner");
    IAUX_EXPECT_FALSE(isDockingLayoutCompatible(duplicate, layout.panels()));

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutStateTests, ApplyRestoresDockedFloatingAndHiddenPanels)
{
    MicaLayout layout = createMicaLayout();

    layout._properties->getParent()->removeWidget(layout._properties);
    layout._properties->setPos(iaVector2f(600, 100));
    layout._properties->setMinSize(300, 400);

    layout._materials->getParent()->removeWidget(layout._materials);
    layout._materials->setVisible(false);
    layout._materials->setEnabled(false);

    layout._viewport->setStickySize(true);

    const iDockingLayoutState saved = captureDockingLayout(layout._docking, layout.panels());
    const iaString text = serializeDockingLayouts(saved);

    destroyLayout(layout);
    layout = createMicaLayout();

    iDockingLayoutState restored;
    IAUX_EXPECT_TRUE(deserializeDockingLayouts(text, restored));
    IAUX_EXPECT_TRUE(applyDockingLayout(layout._docking, layout.panels(), restored));

    IAUX_EXPECT_TRUE(layout._outliner->isDocked());
    IAUX_EXPECT_TRUE(layout._viewport->isDocked());
    IAUX_EXPECT_TRUE(layout._assetBrowser->isDocked());
    IAUX_EXPECT_TRUE(layout._viewport->isStickySize());

    IAUX_EXPECT_FALSE(layout._properties->isDocked());
    IAUX_EXPECT_TRUE(layout._properties->isVisible());
    IAUX_EXPECT_EQUAL(layout._properties->getConfiguredMinWidth(), 300);
    IAUX_EXPECT_EQUAL(layout._properties->getConfiguredMinHeight(), 400);
    IAUX_EXPECT_TRUE(layout._properties->getHorizontalAlignment() == iHorizontalAlignment::Absolute);
    IAUX_EXPECT_NEAR(layout._properties->getPos()._x, 600.0f, 1e-3f);
    IAUX_EXPECT_NEAR(layout._properties->getPos()._y, 100.0f, 1e-3f);

    IAUX_EXPECT_FALSE(layout._materials->isDocked());
    IAUX_EXPECT_FALSE(layout._materials->isVisible());
    IAUX_EXPECT_FALSE(layout._terrainEditor->isVisible());

    const iDockingLayoutState again = captureDockingLayout(layout._docking, layout.panels());
    IAUX_EXPECT_EQUAL(serializeDockingLayouts(again), text);

    destroyLayout(layout);
}

IAUX_TEST(DockingLayoutStateTests, ApplyRejectsIncompatibleLayoutAndKeepsCurrentLayout)
{
    MicaLayout layout = createMicaLayout();

    iDockingLayoutState state = captureDockingLayout(layout._docking, layout.panels());
    state._hidden[0] = "Unknown";

    IAUX_EXPECT_FALSE(applyDockingLayout(layout._docking, layout.panels(), state));
    IAUX_EXPECT_TRUE(layout._materials->isDocked());
    IAUX_EXPECT_TRUE(layout._properties->isDocked());
    IAUX_EXPECT_EQUAL(layout._root->getChildren().size(), 2u);

    destroyLayout(layout);
}
