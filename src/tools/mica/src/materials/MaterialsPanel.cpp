// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "MaterialsPanel.h"

#include <igor/data/iMimeData.h>

#include <algorithm>

namespace
{
    void replaceSplitterChild(iWidgetSplitterPtr splitter, iWidgetPtr previous, iWidgetPtr next)
    {
        auto children = splitter->getChildren();
        const float32 ratio = splitter->getRatio();
        splitter->removeWidget(previous);
        for (auto child : children)
        {
            if (child != previous)
            {
                splitter->removeWidget(child);
            }
        }
        for (auto child : children)
        {
            splitter->addWidget(child == previous ? next : child);
        }
        splitter->setRatio(ratio);
    }
}

MaterialPanelItem::MaterialPanelItem(const iResourceID &id, iWidgetPtr parent)
    : iUserControl(iWidgetType::iUserControl, parent), _id(id)
{
    setHorizontalAlignment(iHorizontalAlignment::Stretch);
    setVerticalAlignment(iVerticalAlignment::Top);
    setGrowingByContent(true);
    setIgnoreChildEventConsumption(true);
    setSelectable(true);

    auto &resources = iResourceManager::getInstance();
    const iaString filename = resources.getFilename(_id);

    auto layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, this);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setVerticalAlignment(iVerticalAlignment::Top);
    layout->setSpacing(6);
    layout->setStretchIndex(1);

    _preview = new iWidgetMaterialPreview(layout);
    _preview->setMinSize(48, 48);
    _preview->setMaxSize(48, 48);
    _preview->setHorizontalAlignment(iHorizontalAlignment::Left);
    _preview->setVerticalAlignment(iVerticalAlignment::Center);
    _preview->setPreviewMaterialID(_id);

    auto label = new iWidgetLabel(layout);
    label->setText(iaPath::getName(filename));
    label->setHorizontalAlignment(iHorizontalAlignment::Left);
    label->setVerticalAlignment(iVerticalAlignment::Center);

    iaString tooltip = filename;
    tooltip += " (";
    tooltip += _id.toString();
    tooltip += ")";
    setTooltip(tooltip);
}

const iResourceID &MaterialPanelItem::getResourceID() const
{
    return _id;
}

bool MaterialPanelItem::onMouseKeyDown(const iEventMouseKeyDown &event)
{
    const bool result = iUserControl::onMouseKeyDown(event);
    if (result && isMouseOver() && event.getKey() == iKeyCode::MouseLeft)
    {
        _dragPressed = true;
        _dragPressPosition = event.getPosition();
    }
    return result;
}

void MaterialPanelItem::onMouseMove(const iEventMouseMove &event)
{
    if (_dragPressed)
    {
        if (!isEnabled() || !iMouse::getInstance().getLeftButton())
        {
            _dragPressed = false;
        }
        else if (_dragPressPosition.distance(event.getPosition()) > 3.0)
        {
            _dragPressed = false;
            if (!iWidgetManager::getInstance().inDrag())
            {
                onDrag();
            }
        }
    }

    iUserControl::onMouseMove(event);
}

bool MaterialPanelItem::onMouseKeyUp(const iEventMouseKeyUp &event)
{
    _dragPressed = false;
    return iUserControl::onMouseKeyUp(event);
}

void MaterialPanelItem::onDrag()
{
    iDrag drag(this);
    iMimeData mimeData;
    mimeData.setResourceID(_id);
    mimeData.setText(iaPath::getName(iResourceManager::getInstance().getFilename(_id)));
    drag.setMimeData(mimeData);
    drag.setTexture(_preview->getTexture());
    drag.execute();
}

void MaterialPanelItem::draw()
{
    if (!isVisible())
    {
        return;
    }

    if (isSelected())
    {
        iWidgetManager::getInstance().getTheme()->drawSelection(getActualRect());
    }

    iUserControl::draw();
}

MaterialsPanel::MaterialsPanel()
{
    setTitle("Materials");
    setDockable(true);
    setMinWidth(250);
    setMinHeight(200);

    auto splitter = new iWidgetSplitter(false);
    splitter->setOrientation(iSplitterOrientation::Horizontal);
    splitter->setVerticalAlignment(iVerticalAlignment::Stretch);
    splitter->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    splitter->setRatio(0.65f);
    addWidget(splitter);

    _projectList = createSection("Project Materials", false, splitter);
    _engineList = createSection("Igor Materials (read-only)", true, splitter);
    getContextMenuEvent().add(iContextMenuDelegate(this, &MaterialsPanel::onContextMenu));

    iProject::getInstance().getProjectUnloadedEvent().add(iProjectUnloadedDelegate(this, &MaterialsPanel::onProjectUnloaded));
}

MaterialsPanel::~MaterialsPanel()
{
    if (iProject::isInstantiated())
    {
        iProject::getInstance().getProjectUnloadedEvent().remove(iProjectUnloadedDelegate(this, &MaterialsPanel::onProjectUnloaded));
    }
}

iWidgetBoxLayoutPtr MaterialsPanel::createSection(const iaString &title, bool divider, iWidgetSplitterPtr splitter)
{
    auto section = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    section->setSpacing(2);
    section->setStretchIndex(divider ? 2 : 1);
    section->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    section->setVerticalAlignment(iVerticalAlignment::Stretch);

    if (divider)
    {
        auto line = new iWidgetSpacer(0, 2, true);
        line->setBackground(iaColor4f(0.55f, 0.55f, 0.57f, 1.0f));
        line->setHorizontalAlignment(iHorizontalAlignment::Stretch);
        line->setVerticalAlignment(iVerticalAlignment::Top);
        section->addWidget(line);
    }

    auto label = new iWidgetLabel(section);
    label->setText(title);
    label->setHorizontalAlignment(iHorizontalAlignment::Left);

    auto scroll = new iWidgetScroll();
    section->addWidget(scroll);

    auto list = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    list->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    list->setVerticalAlignment(iVerticalAlignment::Top);
    list->setSpacing(2);
    scroll->addWidget(list);
    list->getSelectionChangedEvent().unblock();
    list->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &MaterialsPanel::onSelectionChanged));

    if (!divider)
    {
        scroll->getContextMenuEvent().add(iContextMenuDelegate(this, &MaterialsPanel::onContextMenu));
        list->getContextMenuEvent().add(iContextMenuDelegate(this, &MaterialsPanel::onContextMenu));
        section->getContextMenuEvent().add(iContextMenuDelegate(this, &MaterialsPanel::onContextMenu));
    }

    splitter->addWidget(section);
    return list;
}

void MaterialsPanel::setDockAnchor(iDialogPtr anchor)
{
    _dockAnchor = anchor;
}

ResourceSelectionChangedEvent &MaterialsPanel::getResourceSelectionChangedEvent()
{
    return _resourceSelectionChanged;
}

void MaterialsPanel::showPanel()
{
    refresh(true);

    if (!isVisible())
    {
        dock();
        if (!isDocked())
        {
            setHorizontalAlignment(iHorizontalAlignment::Center);
            setVerticalAlignment(iVerticalAlignment::Center);
        }
    }

    iDialog::open(iDialogCloseDelegate(), false, false);

    if (iConfig::isInstantiated())
    {
        iConfig::getInstance().setValue("mica.materialsPanel.open", "true");
        iConfig::getInstance().write();
    }
}

void MaterialsPanel::dock()
{
    if (isDocked() || _dockAnchor == nullptr || !_dockAnchor->isDocked())
    {
        return;
    }

    iWidgetPtr parent = _dockAnchor->getParent();
    if (parent == nullptr || parent->getWidgetType() != iWidgetType::iWidgetSplitter)
    {
        return;
    }

    iWidgetSplitterPtr parentSplitter = static_cast<iWidgetSplitterPtr>(parent);
    iWidgetSplitterPtr splitter = new iWidgetSplitter(true);
    splitter->setOrientation(iSplitterOrientation::Horizontal);
    splitter->setRatio(0.5f);

    if (iConfig::isInstantiated() && iConfig::getInstance().hasValue("mica.materialsPanel.ratio"))
    {
        const float32 ratio = static_cast<float32>(iConfig::getInstance().getValueAsFloat("mica.materialsPanel.ratio"));
        if (ratio > 0.05f && ratio < 0.95f)
        {
            splitter->setRatio(ratio);
        }
    }

    setStickySize();
    replaceSplitterChild(parentSplitter, _dockAnchor, splitter);
    splitter->addWidget(_dockAnchor);
    splitter->addWidget(this);

    setHorizontalAlignment(iHorizontalAlignment::Stretch);
    setVerticalAlignment(iVerticalAlignment::Stretch);
}

void MaterialsPanel::undock()
{
    if (!isDocked())
    {
        return;
    }

    iWidgetPtr parent = getParent();
    if (parent == nullptr || parent->getWidgetType() != iWidgetType::iWidgetSplitter)
    {
        return;
    }

    iWidgetSplitterPtr splitter = static_cast<iWidgetSplitterPtr>(parent);
    if (iConfig::isInstantiated() && _dockAnchor != nullptr && _dockAnchor->getParent() == splitter &&
        splitter->getOrientation() == iSplitterOrientation::Horizontal)
    {
        iConfig::getInstance().setValue("mica.materialsPanel.ratio", iaString::toString(splitter->getRatio()));
    }

    splitter->removeWidget(this);

    const auto remaining = splitter->getChildren();
    iWidgetPtr grandParent = splitter->getParent();
    if (remaining.size() == 1 && grandParent != nullptr && grandParent->getWidgetType() == iWidgetType::iWidgetSplitter)
    {
        iWidgetSplitterPtr outer = static_cast<iWidgetSplitterPtr>(grandParent);
        iWidgetPtr child = remaining[0];
        splitter->removeWidget(child);
        replaceSplitterChild(outer, splitter, child);
        iWidgetManager::getInstance().deleteWidget(splitter);
    }
}

void MaterialsPanel::close()
{
    undock();
    iDialog::close();

    if (iConfig::isInstantiated())
    {
        iConfig::getInstance().setValue("mica.materialsPanel.open", "false");
        iConfig::getInstance().write();
    }
}

void MaterialsPanel::refresh(bool force)
{
    auto &resources = iResourceManager::getInstance();
    std::vector<Entry> entries;

    if (iProject::getInstance().isLoaded())
    {
        for (const auto &id : resources.getDictionaryResourceIDs())
        {
            if (!resources.isEngineResource(id) && resources.getType(id) == IGOR_RESOURCE_MATERIAL)
            {
                entries.push_back({id, resources.getFilename(id), false});
            }
        }
    }

    for (const auto &id : resources.getEngineResourceIDs())
    {
        if (resources.getType(id) == IGOR_RESOURCE_MATERIAL)
        {
            entries.push_back({id, resources.getFilename(id), true});
        }
    }

    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b)
              {
                  if (a._engine != b._engine)
                  {
                      return !a._engine;
                  }
                  if (a._filename != b._filename)
                  {
                      return a._filename < b._filename;
                  }
                  return a._id.toString() < b._id.toString();
              });

    bool changed = force || !_initialized || entries.size() != _entries.size();
    for (size_t i = 0; !changed && i < entries.size(); ++i)
    {
        changed = entries[i]._id != _entries[i]._id ||
                  entries[i]._filename != _entries[i]._filename ||
                  entries[i]._engine != _entries[i]._engine;
    }

    if (!changed)
    {
        return;
    }

    _initialized = true;
    _entries = std::move(entries);
    _changingSelection = true;
    _projectList->clear();
    _engineList->clear();

    bool selectedFound = false;
    for (const auto &entry : _entries)
    {
        auto item = new MaterialPanelItem(entry._id, entry._engine ? _engineList : _projectList);
        if (!entry._engine)
        {
            item->getContextMenuEvent().add(iContextMenuDelegate(this, &MaterialsPanel::onContextMenu));
        }
        if (entry._id == _selected)
        {
            item->setSelect(true);
            selectedFound = true;
        }
    }
    if (!selectedFound)
    {
        _selected = iResourceID::getInvalid();
    }
    _changingSelection = false;
}

void MaterialsPanel::onUpdate()
{
    const auto now = std::chrono::steady_clock::now();
    if (isVisible() && now >= _nextRefresh && !iWidgetManager::getInstance().inDrag())
    {
        _nextRefresh = now + std::chrono::milliseconds(300);
        refresh();
    }
}

void MaterialsPanel::onSelectionChanged(const iWidgetPtr source)
{
    if (_changingSelection)
    {
        return;
    }

    auto selection = source->getSelection();
    if (selection.empty())
    {
        return;
    }

    MaterialPanelItem *item = static_cast<MaterialPanelItem *>(selection[0]);
    _selected = item->getResourceID();

    _changingSelection = true;
    if (source == _projectList)
    {
        _engineList->clearSelection();
    }
    else
    {
        _projectList->clearSelection();
    }
    _changingSelection = false;

    _resourceSelectionChanged(_selected);
}

void MaterialsPanel::onContextMenu(iWidgetPtr source)
{
    _contextMenu.clear();

    iProject &project = iProject::getInstance();
    if (!project.isLoaded() || project.getMode() != iProject::iMode::Edit)
    {
        return;
    }

    iActionContextPtr actionContext = std::make_shared<iFilesystemActionContext>(project.getProjectPath() + IGOR_PATHSEPARATOR + "materials");
    _contextMenu.setPos(iMouse::getInstance().getPosition());
    _contextMenu.addAction("igor:create_material", actionContext);
    _contextMenu.open();
}

void MaterialsPanel::onProjectUnloaded()
{
    _selected = iResourceID::getInvalid();
    refresh(true);
}

void MaterialsPanel::saveLayout()
{
    if (iConfig::isInstantiated() && isDocked() && _dockAnchor != nullptr &&
        _dockAnchor->getParent() == getParent() &&
        getParent()->getWidgetType() == iWidgetType::iWidgetSplitter)
    {
        iWidgetSplitterPtr splitter = static_cast<iWidgetSplitterPtr>(getParent());
        if (splitter->getOrientation() == iSplitterOrientation::Horizontal)
        {
            iConfig::getInstance().setValue("mica.materialsPanel.ratio", iaString::toString(splitter->getRatio()));
            iConfig::getInstance().write();
        }
    }
}
