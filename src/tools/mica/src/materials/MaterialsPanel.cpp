// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "MaterialsPanel.h"

#include <igor/data/iMimeData.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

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

    iaString pathToString(const std::filesystem::path &path)
    {
        return iaString(path.wstring().c_str());
    }

    std::filesystem::path normalizedProjectPath(const iaString &filename)
    {
        std::error_code ec;
        const auto root = std::filesystem::absolute(std::filesystem::path(iProject::getInstance().getProjectPath().getData()), ec).lexically_normal();
        return (root / std::filesystem::path(filename.getData())).lexically_normal();
    }

    bool isProjectMaterial(const iResourceID &id)
    {
        auto &resources = iResourceManager::getInstance();
        return id.isValid() && !resources.isEngineResource(id) &&
               !resources.getFilename(id).isEmpty() &&
               resources.getType(id) == IGOR_RESOURCE_MATERIAL;
    }

    bool resolveDeletableMaterial(const iResourceID &id, std::filesystem::path &target, iaString &error)
    {
        namespace fs = std::filesystem;
        auto &project = iProject::getInstance();
        auto &resources = iResourceManager::getInstance();
        error = "This material cannot be deleted.";

        if (!project.isLoaded() || project.getMode() != iProject::iMode::Edit ||
            project.getProjectPath().isEmpty() || !isProjectMaterial(id))
        {
            return false;
        }

        const iaString filename = resources.getFilename(id);
        std::error_code ec;
        const fs::path root = fs::absolute(fs::path(project.getProjectPath().getData()), ec).lexically_normal();
        if (ec)
        {
            return false;
        }

        fs::path relative(filename.getData());
        if (relative.is_absolute())
        {
            relative = relative.lexically_normal().lexically_relative(root);
        }
        if (relative.empty() || relative.has_root_path())
        {
            return false;
        }

        target = root;
        bool hasFile = false;
        for (const auto &part : relative)
        {
            if (part.empty() || part == ".")
            {
                continue;
            }
            if (part == "..")
            {
                return false;
            }
            target /= part;
            hasFile = true;
            ec.clear();
            const auto status = fs::symlink_status(target, ec);
            if (status.type() == fs::file_type::not_found)
            {
                continue;
            }
            if (ec || fs::is_symlink(status))
            {
                return false;
            }
        }

        if (!hasFile || resources.isInEngineDataFolder(pathToString(target)))
        {
            return false;
        }

        ec.clear();
        const auto status = fs::symlink_status(target, ec);
        if (fs::exists(status))
        {
            if (!fs::is_regular_file(status))
            {
                return false;
            }
        }
        else
        {
            const iaString resolved = resources.resolvePath(filename);
            if (resolved != filename || fs::path(resolved.getData()).is_absolute())
            {
                ec.clear();
                const fs::path resolvedPath(resolved.getData());
                if (fs::exists(resolvedPath, ec) &&
                    resolvedPath.lexically_normal() != target &&
                    !resources.isInEngineDataFolder(resolved))
                {
                    error = iaString("The material file is outside the expected project location: ") + resolved;
                    return false;
                }
            }
        }

        for (const auto &other : resources.getDictionaryResourceIDs())
        {
            if (other != id && normalizedProjectPath(resources.getFilename(other)) == target)
            {
                error = "Another registered asset uses the same file.";
                return false;
            }
        }

        error = "";
        return true;
    }

    bool containsReference(const std::wstring &content, const std::vector<std::wstring> &references)
    {
        for (const auto &reference : references)
        {
            if (!reference.empty() && content.find(reference) != std::wstring::npos)
            {
                return true;
            }
        }
        return false;
    }

    std::wstring readMaterialReferenceFile(const std::filesystem::path &path)
    {
        std::ifstream stream(path, std::ios::binary);
        if (!stream.is_open())
        {
            return std::wstring();
        }
        const std::string content((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        return std::wstring(iaString(content.c_str()).getData());
    }

    bool entityUsesMaterial(iEntityPtr entity, const iResourceID &id)
    {
        std::vector<iMaterialPtr> materials;
        if (auto mesh = entity->getComponent<iMeshRenderComponent>())
        {
            materials.push_back(mesh->getMaterialOverride());
        }
        if (auto particles = entity->getComponent<iParticleSystemComponent>())
        {
            materials.push_back(particles->getMaterial());
        }
        if (auto terrain = entity->getComponent<iVoxelTerrainComponent>())
        {
            materials.push_back(terrain->getMaterial());
        }
        for (const auto &material : materials)
        {
            if (material != nullptr && material->getID() == id)
            {
                return true;
            }
        }
        return false;
    }

    bool sceneUsesMaterial(iEntityScenePtr scene, const iResourceID &id)
    {
        if (scene == nullptr)
        {
            return false;
        }
        for (const auto entity : scene->getEntities())
        {
            if (entityUsesMaterial(entity, id))
            {
                return true;
            }
        }
        return false;
    }

    bool rootEntityUsesMaterial(iEntityPtr entity, const iResourceID &id)
    {
        if (entity == nullptr)
        {
            return false;
        }
        if (entityUsesMaterial(entity, id))
        {
            return true;
        }
        for (const auto child : entity->getChildren())
        {
            if (rootEntityUsesMaterial(child, id))
            {
                return true;
            }
        }
        for (const auto child : entity->getInactiveChildren())
        {
            if (rootEntityUsesMaterial(child, id))
            {
                return true;
            }
        }
        return false;
    }

    std::vector<iaString> findMaterialReferences(const iResourceID &id)
    {
        auto &resources = iResourceManager::getInstance();
        auto &project = iProject::getInstance();
        const iaString idString = id.toString();
        const iaString alias = resources.getAlias(id);
        std::vector<std::wstring> references = {std::wstring(idString.getData())};
        if (!alias.isEmpty())
        {
            references.emplace_back(alias.getData());
        }

        std::vector<iaString> result;
        auto addResult = [&](const iaString &name) {
            if (std::find(result.begin(), result.end(), name) == result.end())
            {
                result.push_back(name);
            }
        };

        const auto root = project.getRootScene();
        if (root != nullptr && root->getRootEntity() != nullptr)
        {
            std::vector<iEntityPtr> children = root->getRootEntity()->getChildren();
            const auto &inactive = root->getRootEntity()->getInactiveChildren();
            children.insert(children.end(), inactive.begin(), inactive.end());
            for (const auto child : children)
            {
                if (rootEntityUsesMaterial(child, id))
                {
                    auto prefabComponent = child->getComponent<iPrefabComponent>();
                    auto prefab = prefabComponent != nullptr ? prefabComponent->getPrefab() : nullptr;
                    const iaString filename = prefab != nullptr ? resources.getFilename(prefab->getID()) : iaString();
                    addResult(filename.isEmpty() ? child->getName() : filename);
                }
            }
        }

        for (const auto &other : resources.getDictionaryResourceIDs())
        {
            const iaString type = resources.getType(other);
            if (type != IGOR_RESOURCE_PREFAB && type != IGOR_RESOURCE_SCRIPT)
            {
                continue;
            }

            const iaString filename = resources.getFilename(other);
            bool referenced = containsReference(readMaterialReferenceFile(normalizedProjectPath(filename)), references);
            auto resource = resources.getResource(other);
            if (!referenced && resource != nullptr && resource->isValid())
            {
                if (type == IGOR_RESOURCE_PREFAB)
                {
                    auto prefab = std::dynamic_pointer_cast<iPrefab>(resource);
                    if (prefab != nullptr)
                    {
                        referenced = sceneUsesMaterial(iEntitySystemModule::getInstance().getScene(prefab->getSceneID()), id);
                    }
                }
                else
                {
                    auto script = std::dynamic_pointer_cast<iScript>(resource);
                    if (script != nullptr && script->getScript() != nullptr)
                    {
                        const iaString content(script->getScript());
                        referenced = containsReference(std::wstring(content.getData()), references);
                    }
                }
            }

            if (referenced)
            {
                addResult(filename);
            }
        }
        return result;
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

MaterialDeletedEvent &MaterialsPanel::getMaterialDeletedEvent()
{
    return _materialDeleted;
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

    _contextMaterial = iResourceID::getInvalid();
    auto item = dynamic_cast<MaterialPanelItem *>(source);
    if (item != nullptr && item->getParent() == _projectList && isProjectMaterial(item->getResourceID()))
    {
        _contextMaterial = item->getResourceID();
        _contextMenu.addCallback(iClickDelegate(this, &MaterialsPanel::onDeleteMaterial), "Delete material", "Delete this material from the project");
    }
    _contextMenu.open();
}

void MaterialsPanel::onDeleteMaterial(iWidgetPtr source)
{
    iProject &project = iProject::getInstance();
    std::filesystem::path target;
    iaString error;
    if (!resolveDeletableMaterial(_contextMaterial, target, error))
    {
        _deleteErrorDialog.open(error, iMessageBoxButtons::Ok);
        return;
    }

    _deleteMaterial = _contextMaterial;
    _deleteFilename = iResourceManager::getInstance().getFilename(_deleteMaterial);
    _deleteProject = project.getProjectPath();

    iaString message = iaString("Do you really want to delete the material \"") + _deleteFilename + "\"?";
    const auto references = findMaterialReferences(_deleteMaterial);
    if (!references.empty())
    {
        message += " It is still referenced by ";
        const size_t count = std::min<size_t>(references.size(), 5);
        for (size_t i = 0; i < count; ++i)
        {
            if (i > 0)
            {
                message += ", ";
            }
            message += references[i];
        }
        if (references.size() > count)
        {
            message += " and others";
        }
        message += ". These references will no longer find the material.";
    }

    _deleteDialog.open(message, iMessageBoxButtons::YesNo, iDialogCloseDelegate(this, &MaterialsPanel::onDeleteMaterialClosed));
}

void MaterialsPanel::onDeleteMaterialClosed(iDialogPtr dialog)
{
    const iResourceID id = _deleteMaterial;
    const iaString filename = _deleteFilename;
    const iaString projectPath = _deleteProject;
    _deleteMaterial = iResourceID::getInvalid();
    _deleteFilename = "";
    _deleteProject = "";

    auto &resources = iResourceManager::getInstance();
    auto &project = iProject::getInstance();
    if (dialog->getReturnState() != iDialogReturnState::Yes || !id.isValid() ||
        !project.isLoaded() || project.getProjectPath() != projectPath ||
        resources.getFilename(id) != filename)
    {
        return;
    }

    std::filesystem::path target;
    iaString error;
    if (!resolveDeletableMaterial(id, target, error))
    {
        _deleteErrorDialog.open(error, iMessageBoxButtons::Ok);
        return;
    }

    std::error_code ec;
    std::filesystem::remove(target, ec);
    if (ec)
    {
        _deleteErrorDialog.open(iaString("Could not delete the material: ") + iaString(ec.message().c_str()), iMessageBoxButtons::Ok);
        return;
    }

    resources.removeFromDictionary(id);
    const bool wasSelected = _selected == id;
    if (wasSelected)
    {
        _selected = iResourceID::getInvalid();
    }
    refresh(true);

    if (wasSelected)
    {
        _resourceSelectionChanged(iResourceID::getInvalid());
    }
    _materialDeleted(id);
}

void MaterialsPanel::onProjectUnloaded()
{
    _contextMaterial = iResourceID::getInvalid();
    _deleteMaterial = iResourceID::getInvalid();
    if (_deleteDialog.isOpen())
    {
        _deleteDialog.close();
    }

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
