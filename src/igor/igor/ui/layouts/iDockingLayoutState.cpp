// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/layouts/iDockingLayoutState.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/utils/iJsonUtil.h>

#include <iaux/system/iaPath.h>
using namespace iaux;

#include <fstream>
#include <sstream>

namespace igor
{
    static std::string toUTF8(const iaString &text)
    {
        std::vector<char> buffer(text.getUTF8Size() + 1);
        text.getUTF8(buffer.data(), buffer.size());
        return std::string(buffer.data());
    }

    static const int32 s_dockingLayoutVersion = 1;

    static iDockingLayoutNode captureNode(iWidgetPtr widget)
    {
        iDockingLayoutNode node;

        if (widget->getWidgetType() == iWidgetType::iWidgetSplitter)
        {
            iWidgetSplitterPtr splitter = static_cast<iWidgetSplitterPtr>(widget);
            node._type = iDockingLayoutNodeType::Splitter;
            node._orientation = splitter->getOrientation();
            node._ratio = splitter->getRatio();

            for (auto child : splitter->getChildren())
            {
                if (child->getWidgetType() == iWidgetType::iWidgetSplitter || child->getWidgetKind() == iWidgetKind::Dialog)
                {
                    node._children.push_back(captureNode(child));
                }
            }

            return node;
        }

        iDialogPtr dialog = static_cast<iDialogPtr>(widget);
        node._type = iDockingLayoutNodeType::Panel;
        node._panel = dialog->getTitle();
        node._sticky = dialog->isStickySize();
        return node;
    }

    iDockingLayoutState captureDockingLayout(iWidgetDockingLayoutPtr dockingLayout, const std::vector<iDialogPtr> &panels)
    {
        iDockingLayoutState state;
        state._root = captureNode(dockingLayout->getRootSplitter());

        for (auto panel : panels)
        {
            if (panel->isDocked())
            {
                continue;
            }

            if (panel->isVisible())
            {
                iDockingFloatingPanel floating;
                floating._panel = panel->getTitle();
                const bool absolute = panel->getHorizontalAlignment() == iHorizontalAlignment::Absolute && panel->getVerticalAlignment() == iVerticalAlignment::Absolute;
                const iaVector2f pos = absolute ? panel->getPos() : panel->getActualPos();
                floating._x = static_cast<int32>(pos._x);
                floating._y = static_cast<int32>(pos._y);
                floating._width = panel->getConfiguredMinWidth();
                floating._height = panel->getConfiguredMinHeight();
                state._floating.push_back(floating);
            }
            else
            {
                state._hidden.push_back(panel->getTitle());
            }
        }

        return state;
    }

    static void collectNodePanels(const iDockingLayoutNode &node, std::vector<iaString> &ids)
    {
        if (node._type == iDockingLayoutNodeType::Panel)
        {
            ids.push_back(node._panel);
            return;
        }

        for (const auto &child : node._children)
        {
            collectNodePanels(child, ids);
        }
    }

    bool isDockingLayoutCompatible(const iDockingLayoutState &state, const std::vector<iDialogPtr> &panels)
    {
        std::vector<iaString> ids;
        collectNodePanels(state._root, ids);

        for (const auto &floating : state._floating)
        {
            ids.push_back(floating._panel);
        }

        for (const auto &hidden : state._hidden)
        {
            ids.push_back(hidden);
        }

        if (ids.size() != panels.size())
        {
            return false;
        }

        for (auto panel : panels)
        {
            size_t count = 0;
            for (const auto &id : ids)
            {
                if (id == panel->getTitle())
                {
                    ++count;
                }
            }

            if (count != 1)
            {
                return false;
            }
        }

        return true;
    }

    static void detachPanels(const std::vector<iDialogPtr> &panels)
    {
        for (auto panel : panels)
        {
            if (panel->hasParent())
            {
                panel->getParent()->removeWidget(panel);
            }
        }
    }

    static void deleteSplitterTree(iWidgetPtr widget)
    {
        if (widget->getWidgetType() != iWidgetType::iWidgetSplitter)
        {
            return;
        }

        const auto children = widget->getChildren();
        for (auto child : children)
        {
            widget->removeWidget(child);
            deleteSplitterTree(child);
        }

        iWidgetManager::getInstance().deleteWidget(widget);
    }

    static iDialogPtr findPanel(const std::vector<iDialogPtr> &panels, const iaString &id)
    {
        for (auto panel : panels)
        {
            if (panel->getTitle() == id)
            {
                return panel;
            }
        }

        return nullptr;
    }

    static void buildNode(iWidgetSplitterPtr splitter, const iDockingLayoutNode &node, const std::vector<iDialogPtr> &panels)
    {
        splitter->setOrientation(node._orientation);
        splitter->setRatio(node._ratio);

        for (const auto &child : node._children)
        {
            if (child._type == iDockingLayoutNodeType::Splitter)
            {
                iWidgetSplitterPtr childSplitter = new iWidgetSplitter(true);
                splitter->addWidget(childSplitter);
                buildNode(childSplitter, child, panels);
            }
            else
            {
                iDialogPtr panel = findPanel(panels, child._panel);
                splitter->addWidget(panel);
                panel->setStickySize(child._sticky);
                panel->setEnabled();
                panel->setVisible();
            }
        }
    }

    bool applyDockingLayout(iWidgetDockingLayoutPtr dockingLayout, const std::vector<iDialogPtr> &panels, const iDockingLayoutState &state)
    {
        if (!isDockingLayoutCompatible(state, panels) || state._root._type != iDockingLayoutNodeType::Splitter)
        {
            return false;
        }

        detachPanels(panels);

        iWidgetSplitterPtr root = dockingLayout->getRootSplitter();
        const auto children = root->getChildren();
        for (auto child : children)
        {
            root->removeWidget(child);
            deleteSplitterTree(child);
        }

        buildNode(root, state._root, panels);

        for (const auto &floating : state._floating)
        {
            iDialogPtr panel = findPanel(panels, floating._panel);
            panel->setHorizontalAlignment(iHorizontalAlignment::Absolute);
            panel->setVerticalAlignment(iVerticalAlignment::Absolute);
            panel->setMinSize(floating._width, floating._height);
            panel->setPos(iaVector2f(static_cast<float32>(floating._x), static_cast<float32>(floating._y)));
            panel->open(iDialogCloseDelegate(), false, false);
        }

        for (const auto &hidden : state._hidden)
        {
            findPanel(panels, hidden)->close();
        }

        return true;
    }

    static json nodeToJson(const iDockingLayoutNode &node)
    {
        json result;

        if (node._type == iDockingLayoutNodeType::Panel)
        {
            result["type"] = "panel";
            result["id"] = node._panel;
            result["sticky"] = node._sticky;
            return result;
        }

        result["type"] = "splitter";
        result["orientation"] = node._orientation == iSplitterOrientation::Vertical ? "vertical" : "horizontal";
        result["ratio"] = node._ratio;
        result["children"] = json::array();

        for (const auto &child : node._children)
        {
            result["children"].push_back(nodeToJson(child));
        }

        return result;
    }

    iaString serializeDockingLayouts(const iDockingLayoutState &state)
    {
        json layout;
        layout["window"]["width"] = state._windowWidth;
        layout["window"]["height"] = state._windowHeight;
        layout["root"] = nodeToJson(state._root);
        layout["floating"] = json::array();
        layout["hidden"] = json::array();

        for (const auto &floating : state._floating)
        {
            json entry;
            entry["id"] = floating._panel;
            entry["x"] = floating._x;
            entry["y"] = floating._y;
            entry["width"] = floating._width;
            entry["height"] = floating._height;
            layout["floating"].push_back(entry);
        }

        for (const auto &hidden : state._hidden)
        {
            layout["hidden"].push_back(hidden);
        }

        json document;
        document["version"] = s_dockingLayoutVersion;
        document["layouts"]["last"] = layout;

        return iaString(document.dump(4).c_str());
    }

    static bool nodeFromJson(const json &value, iDockingLayoutNode &node)
    {
        if (!value.is_object() || !value.contains("type") || !value["type"].is_string())
        {
            return false;
        }

        const std::string type = value["type"].get<std::string>();

        if (type == "panel")
        {
            if (!value.contains("id") || !value["id"].is_string())
            {
                return false;
            }

            node._type = iDockingLayoutNodeType::Panel;
            node._panel = value["id"].get<iaString>();

            if (value.contains("sticky"))
            {
                if (!value["sticky"].is_boolean())
                {
                    return false;
                }

                node._sticky = value["sticky"].get<bool>();
            }

            return !node._panel.isEmpty();
        }

        if (type != "splitter")
        {
            return false;
        }

        node._type = iDockingLayoutNodeType::Splitter;

        if (!value.contains("orientation") || !value["orientation"].is_string() ||
            !value.contains("ratio") || !value["ratio"].is_number() ||
            !value.contains("children") || !value["children"].is_array())
        {
            return false;
        }

        const std::string orientation = value["orientation"].get<std::string>();
        if (orientation == "vertical")
        {
            node._orientation = iSplitterOrientation::Vertical;
        }
        else if (orientation == "horizontal")
        {
            node._orientation = iSplitterOrientation::Horizontal;
        }
        else
        {
            return false;
        }

        node._ratio = value["ratio"].get<float32>();
        if (!(node._ratio >= 0.0f && node._ratio <= 1.0f))
        {
            return false;
        }

        if (value["children"].size() > 2)
        {
            return false;
        }

        for (const auto &child : value["children"])
        {
            iDockingLayoutNode childNode;
            if (!nodeFromJson(child, childNode))
            {
                return false;
            }

            node._children.push_back(childNode);
        }

        return true;
    }

    static bool readInt(const json &value, const char *name, int32 &result)
    {
        if (!value.contains(name))
        {
            return true;
        }

        if (!value[name].is_number_integer())
        {
            return false;
        }

        result = value[name].get<int32>();
        return true;
    }

    bool deserializeDockingLayouts(const iaString &text, iDockingLayoutState &state)
    {
        json document = json::parse(toUTF8(text), nullptr, false);
        if (document.is_discarded() || !document.is_object())
        {
            return false;
        }

        if (!document.contains("version") || !document["version"].is_number_integer() || document["version"].get<int32>() != s_dockingLayoutVersion)
        {
            return false;
        }

        if (!document.contains("layouts") || !document["layouts"].is_object() || !document["layouts"].contains("last"))
        {
            return false;
        }

        const json &layout = document["layouts"]["last"];
        if (!layout.is_object() || !layout.contains("root"))
        {
            return false;
        }

        iDockingLayoutState result;

        if (layout.contains("window"))
        {
            if (!layout["window"].is_object() ||
                !readInt(layout["window"], "width", result._windowWidth) ||
                !readInt(layout["window"], "height", result._windowHeight))
            {
                return false;
            }
        }

        if (!nodeFromJson(layout["root"], result._root) || result._root._type != iDockingLayoutNodeType::Splitter)
        {
            return false;
        }

        if (layout.contains("floating"))
        {
            if (!layout["floating"].is_array())
            {
                return false;
            }

            for (const auto &entry : layout["floating"])
            {
                if (!entry.is_object() || !entry.contains("id") || !entry["id"].is_string())
                {
                    return false;
                }

                iDockingFloatingPanel floating;
                floating._panel = entry["id"].get<iaString>();

                if (floating._panel.isEmpty() ||
                    !readInt(entry, "x", floating._x) ||
                    !readInt(entry, "y", floating._y) ||
                    !readInt(entry, "width", floating._width) ||
                    !readInt(entry, "height", floating._height) ||
                    floating._width <= 0 || floating._height <= 0)
                {
                    return false;
                }

                result._floating.push_back(floating);
            }
        }

        if (layout.contains("hidden"))
        {
            if (!layout["hidden"].is_array())
            {
                return false;
            }

            for (const auto &entry : layout["hidden"])
            {
                if (!entry.is_string())
                {
                    return false;
                }

                result._hidden.push_back(entry.get<iaString>());
            }
        }

        state = result;
        return true;
    }

    bool loadDockingLayouts(const iaString &filename, iDockingLayoutState &state)
    {
        if (!iaPath::exists(filename))
        {
            return false;
        }

        std::ifstream stream(toUTF8(filename));
        if (!stream.is_open())
        {
            return false;
        }

        std::stringstream buffer;
        buffer << stream.rdbuf();

        return deserializeDockingLayouts(iaString(buffer.str().c_str()), state);
    }

    bool saveDockingLayouts(const iaString &filename, const iDockingLayoutState &state)
    {
        std::ofstream stream(toUTF8(filename));
        if (!stream.is_open())
        {
            con_err("can't write docking layout \"" << filename << "\"");
            return false;
        }

        stream << toUTF8(serializeDockingLayouts(state)) << std::endl;
        return true;
    }

} // namespace igor
