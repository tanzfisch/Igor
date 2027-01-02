// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "AssetBrowser.h"

#include "UserControlResourceIcon.h"
#include "AssetBrowserFolders.h"

#include <algorithm>
#include <filesystem>
#include <vector>
#include <cmath>

AssetBrowser::AssetBrowser()
{
    _itemData = std::make_unique<iItemData>();
    _engineItemData = std::make_unique<iItemData>();

    initUI();

    iProject::getInstance().getProjectLoadedEvent().add(iProjectLoadedDelegate(this, &AssetBrowser::onProjectLoaded));
    iProject::getInstance().getProjectUnloadedEvent().add(iProjectUnloadedDelegate(this, &AssetBrowser::onProjectUnloaded));
    iProject::getInstance().getProjectReloadedEvent().add(iProjectReloadedDelegate(this, &AssetBrowser::onProjectReloaded));
}

AssetBrowser::~AssetBrowser()
{
    if (iProject::isInstantiated())
    {
        iProject::getInstance().getProjectLoadedEvent().remove(iProjectLoadedDelegate(this, &AssetBrowser::onProjectLoaded));
        iProject::getInstance().getProjectUnloadedEvent().remove(iProjectUnloadedDelegate(this, &AssetBrowser::onProjectUnloaded));
        iProject::getInstance().getProjectReloadedEvent().remove(iProjectReloadedDelegate(this, &AssetBrowser::onProjectReloaded));
    }
    iFilesystem::getInstance().stopListenToChanges(_projectFolder);
}

void AssetBrowser::initUI()
{
    setTitle("Asset Browser");
    setDockable(true);
    setMinWidth(100);
    setMinHeight(100);

    auto vboxLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    vboxLayout->setVerticalAlignment(iVerticalAlignment::Stretch);
    vboxLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    vboxLayout->setStretchIndex(1);

    auto buttonLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal);
    vboxLayout->addWidget(buttonLayout);

    _showFilesButton = new iWidgetButton();
    _showFilesButton->setCheckable(true);
    _showFilesButton->setMinSize(30, 30);
    _showFilesButton->setBackgroundTexture("igor_icon_files");
    _showFilesButton->setTooltip("Show/Hide non registered project files");
    _showFilesButton->getClickEvent().add(iClickDelegate(this, &AssetBrowser::onClickShowAssetsButton));
    updateContentModeButton();
    buttonLayout->addWidget(_showFilesButton);

    _gridViewButton = new iWidgetButton();
    _gridViewButton->setCheckable(true);
    _gridViewButton->setMinSize(50, 30);
    _gridViewButton->setText("Grid");
    _gridViewButton->setTooltip("Show assets as a grid");
    _gridViewButton->getClickEvent().add(iClickDelegate(this, &AssetBrowser::onClickGridView));
    buttonLayout->addWidget(_gridViewButton);

    _listViewButton = new iWidgetButton();
    _listViewButton->setCheckable(true);
    _listViewButton->setMinSize(50, 30);
    _listViewButton->setText("List");
    _listViewButton->setTooltip("Show assets as a list");
    _listViewButton->getClickEvent().add(iClickDelegate(this, &AssetBrowser::onClickListView));
    buttonLayout->addWidget(_listViewButton);

    auto splitter = new iWidgetSplitter(false);
    splitter->setOrientation(iSplitterOrientation::Vertical);
    splitter->setVerticalAlignment(iVerticalAlignment::Stretch);
    splitter->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    splitter->setRatio(0.1);
    vboxLayout->addWidget(splitter);

    auto treeSplitter = new iWidgetSplitter(false);
    treeSplitter->setOrientation(iSplitterOrientation::Horizontal);
    treeSplitter->setVerticalAlignment(iVerticalAlignment::Stretch);
    treeSplitter->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    treeSplitter->setMinWidth(150);
    treeSplitter->setStickySize();
    treeSplitter->setRatio(0.6f);

    _treeView = new iUserControlTreeView();
    _treeView->setMinWidth(150);
    _treeView->setVerticalAlignment(iVerticalAlignment::Stretch);
    _treeView->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _treeView->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &AssetBrowser::onSelectionChangedTree));
    _treeView->getContextMenuTreeViewEvent().add(iContextMenuTreeViewDelegate(this, &AssetBrowser::onContextMenuProjectTree));
    _treeView->setFilter(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
    treeSplitter->addWidget(_treeView);

    _engineTreeView = new iUserControlTreeView();
    _engineTreeView->setMinWidth(150);
    _engineTreeView->setVerticalAlignment(iVerticalAlignment::Stretch);
    _engineTreeView->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _engineTreeView->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &AssetBrowser::onSelectionChangedTree));
    _engineTreeView->setFilter(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
    _engineTreeView->addTrailingColumn(
        [](iItemPtr item, const iItemPath &path)
        {
            iTreeViewColumnCell cell;
            cell._icon = path.getPath().size() == 1 ? "igor_icon_write_protected" : "igor_icon_write_protected_inherited";
            cell._tooltip = "Write protected";
            cell._enabled = false;
            return cell;
        },
        nullptr);
    auto engineLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical);
    engineLayout->setSpacing(0);
    engineLayout->setStretchIndex(1);
    engineLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    engineLayout->setVerticalAlignment(iVerticalAlignment::Stretch);

    auto divider = new iWidgetSpacer(0, 2, true);
    divider->setBackground(iaColor4f(0.55f, 0.55f, 0.57f, 1.0f));
    divider->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    divider->setVerticalAlignment(iVerticalAlignment::Top);
    engineLayout->addWidget(divider);
    engineLayout->addWidget(_engineTreeView);
    treeSplitter->addWidget(engineLayout);

    splitter->addWidget(treeSplitter);
    onUpdateEngineFilesystem();

    _gridView = new iWidgetFixedGridLayout();
    _gridView->setVerticalAlignment(iVerticalAlignment::Top);
    _gridView->setHorizontalAlignment(iHorizontalAlignment::Left);
    _gridView->setScaled(true);
    if (iConfig::isInstantiated() && iConfig::getInstance().hasValue("mica.assetBrowser.view"))
    {
        _listView = iConfig::getInstance().getValue("mica.assetBrowser.view") == "list";
    }
    updateViewLayout();
    _gridView->getSelectionChangedEvent().add(iSelectionChangedDelegate(this, &AssetBrowser::onSelectionChangedGrid));

    iWidgetScrollPtr scroll = new iWidgetScroll();
    scroll->getContextMenuEvent().add(iContextMenuDelegate(this, &AssetBrowser::OnContextMenu));
    scroll->addWidget(_gridView);
    splitter->addWidget(scroll);
}

void AssetBrowser::onClickGridView(iWidgetPtr source)
{
    setListView(false);
}

void AssetBrowser::onClickListView(iWidgetPtr source)
{
    setListView(true);
}

void AssetBrowser::setListView(bool listView)
{
    _listView = listView;
    updateViewLayout();

    for (auto child : _gridView->getChildren())
    {
        auto icon = static_cast<UserControlResourceIcon *>(child);
        icon->setListView(_listView);
    }

    if (iConfig::isInstantiated())
    {
        iConfig::getInstance().setValue("mica.assetBrowser.view", _listView ? "list" : "grid");
        iConfig::getInstance().write();
    }
}

void AssetBrowser::updateViewLayout()
{
    _gridViewButton->setChecked(!_listView);
    _listViewButton->setChecked(_listView);
    _gridView->setListLayout(_listView);
    if (_listView)
    {
        _gridView->setCellSize(iaVector2f(200, 36));
        _gridView->setMinCellSpacing(8);
        _gridView->setVerticalCellSpacing(2);
    }
    else
    {
        auto theme = iWidgetManager::getInstance().getTheme();
        const float32 fontSize = theme != nullptr ? theme->getFontSize() / std::max(0.01f, iWidget::getScale()) : 14.0f;
        const float32 lineHeight = std::ceil(fontSize * 1.2f);
        const float32 lines = _hasReferencePaths ? 4.0f : 3.0f;
        _gridView->setCellSize(iaVector2f(180, 10.0f + 128.0f + 10.0f + lines * lineHeight + 12.0f));
        _gridView->setMinCellSpacing(20);
        _gridView->setVerticalCellSpacing(22);
    }
}

namespace
{
    struct FolderTreeEntry
    {
        iItemPath _path;
        iaString _relativePath;
        bool _folder = false;
    };

    void collectFolderTree(iItemPtr item, const iItemPath &path, std::vector<FolderTreeEntry> &entries)
    {
        FolderTreeEntry entry;
        entry._path = path;
        if (item->hasValue("relativePath"))
        {
            entry._relativePath = item->getValue<iaString>("relativePath");
        }
        entry._folder = item->hasValue(IGOR_ITEM_DATA_ICON) && item->getValue<iaString>(IGOR_ITEM_DATA_ICON) == iaString("igor_icon_folder");
        entries.push_back(entry);

        for (auto child : item->getItems())
        {
            iItemPath childPath = path;
            childPath += child->getID();
            collectFolderTree(child, childPath, entries);
        }
    }

    std::vector<FolderTreeEntry> getFolderTree(iItemData *data)
    {
        std::vector<FolderTreeEntry> entries;
        if (data != nullptr)
        {
            for (auto item : data->getItems())
            {
                collectFolderTree(item, iItemPath(item->getID()), entries);
            }
        }
        return entries;
    }

    bool isFolderOrBelow(const iaString &path, const iaString &folder)
    {
        const std::wstring p(path.getData());
        const std::wstring f(folder.getData());
        return p == f || (p.size() > f.size() && p.compare(0, f.size(), f) == 0 && p[f.size()] == L'/');
    }
}

void AssetBrowser::onContextMenuProjectTree(const iWidgetPtr source)
{
    if (source == nullptr || !source->getUserData().hasValue() ||
        source->getUserData().getType() != iAnyType::iItemPath || _itemData == nullptr)
    {
        return;
    }

    const iItemPath path = source->getUserData().getValue<iItemPath>();
    const iItemPtr item = _itemData->getItem(path);
    if (item == nullptr || !item->hasValue("relativePath") || !item->hasValue(IGOR_ITEM_DATA_ICON) ||
        item->getValue<iaString>(IGOR_ITEM_DATA_ICON) != iaString("igor_icon_folder"))
    {
        return;
    }

    _folderTarget = item->getValue<iaString>("relativePath");
    _folderProject = _projectFolder;
    if (!isFolderTargetEditable())
    {
        return;
    }

    _contextMenu.clear();
    _contextMenu.setPos(iMouse::getInstance().getPosition());
    _contextMenu.addCallback(iClickDelegate(this, &AssetBrowser::onCreateFolder), "Create Folder", "Create a subfolder");
    if (!_folderTarget.isEmpty() && path.getPath().size() > 1)
    {
        _contextMenu.addCallback(iClickDelegate(this, &AssetBrowser::onRenameFolder), "Rename Folder", "Rename this folder and update its registered assets");
        _contextMenu.addCallback(iClickDelegate(this, &AssetBrowser::onDeleteFolder), "Delete Folder", "Delete this folder and its contents");
    }
    _contextMenu.open();
}

bool AssetBrowser::isFolderTargetEditable() const
{
    if (_projectFolder.isEmpty() || _projectFolder != _folderProject)
    {
        return false;
    }
    if (iProject::isInstantiated() && iProject::getInstance().isLoaded() &&
        iProject::getInstance().getMode() != iProject::iMode::Edit)
    {
        return false;
    }

    const iaPath projectDir(_projectFolder);
    const iaString path = _folderTarget.isEmpty() ? projectDir.getAbsolutePath() : iaPath::fixPath(projectDir.getAbsolutePath() + IGOR_PATHSEPARATOR + _folderTarget);
    return !iResourceManager::getInstance().isInEngineDataFolder(path);
}

void AssetBrowser::onCreateFolder(iWidgetPtr source)
{
    if (!isFolderTargetEditable())
    {
        return;
    }
    _folderDialog.open("Create Folder", "", "Create", [this](const iaString &name, iaString &error)
                       {
                           if (!isFolderTargetEditable())
                           {
                               error = "The project is no longer editable.";
                               return false;
                           }
                           if (!AssetBrowserFolders::create(_projectFolder, _folderTarget, name, error))
                           {
                               return false;
                           }
                           const iaString result = _folderTarget.isEmpty() ? name : _folderTarget + IGOR_PATHSEPARATOR + name;
                           refreshAfterFolderOperation(FolderOperation::Create, _folderTarget, result);
                           return true;
                       });
}

void AssetBrowser::onRenameFolder(iWidgetPtr source)
{
    if (!isFolderTargetEditable() || _folderTarget.isEmpty())
    {
        return;
    }
    const std::filesystem::path folder(_folderTarget.getData());
    const iaString initial(folder.filename().wstring().c_str());
    _folderDialog.open("Rename Folder", initial, "Rename", [this](const iaString &name, iaString &error)
                       {
                           if (!isFolderTargetEditable())
                           {
                               error = "The project is no longer editable.";
                               return false;
                           }
                           if (!AssetBrowserFolders::rename(_projectFolder, _folderTarget, name, error))
                           {
                               return false;
                           }
                           const std::filesystem::path result = std::filesystem::path(_folderTarget.getData()).parent_path() / std::filesystem::path(name.getData());
                           refreshAfterFolderOperation(FolderOperation::Rename, _folderTarget, iaString(result.wstring().c_str()));
                           return true;
                       });
}

void AssetBrowser::onDeleteFolder(iWidgetPtr source)
{
    if (!isFolderTargetEditable() || _folderTarget.isEmpty())
    {
        return;
    }
    _deleteFolderDialog.open(iaString("Do you really want to delete the folder \"") + _folderTarget + "\" and all of its contents?",
                             iMessageBoxButtons::YesNo, iDialogCloseDelegate(this, &AssetBrowser::onDeleteFolderClosed));
}

void AssetBrowser::onDeleteFolderClosed(iDialogPtr dialog)
{
    if (dialog->getReturnState() != iDialogReturnState::Yes || !isFolderTargetEditable() || _folderTarget.isEmpty())
    {
        return;
    }

    iaString error;
    const bool deleted = AssetBrowserFolders::remove(_projectFolder, _folderTarget, error);
    const std::filesystem::path folder(_folderTarget.getData());
    const bool exists = std::filesystem::exists(std::filesystem::path(_projectFolder.getData()) / folder);
    const iaString parent(folder.parent_path().wstring().c_str());
    refreshAfterFolderOperation(FolderOperation::Delete, _folderTarget, exists ? _folderTarget : parent);
    if (!deleted)
    {
        _folderErrorDialog.open(error, iMessageBoxButtons::Ok);
    }
}

void AssetBrowser::refreshAfterFolderOperation(FolderOperation operation, const iaString &folder, const iaString &result)
{
    std::vector<iaString> expanded;
    for (const auto &entry : getFolderTree(_itemData.get()))
    {
        if (!entry._folder || !_treeView->isExpanded(entry._path))
        {
            continue;
        }
        iaString relative = entry._relativePath;
        if (isFolderOrBelow(relative, folder) && !folder.isEmpty())
        {
            if (operation == FolderOperation::Rename)
            {
                const std::wstring oldPath(relative.getData());
                const std::wstring suffix = oldPath.substr(folder.getLength());
                relative = result + iaString(suffix.c_str());
            }
            else if (operation == FolderOperation::Delete && result != folder)
            {
                continue;
            }
        }
        expanded.push_back(relative);
    }

    _gridView->clear();
    onUpdateFilesystem();

    std::vector<iItemPath> selection;
    for (const auto &entry : getFolderTree(_itemData.get()))
    {
        if (!entry._folder)
        {
            continue;
        }
        if (std::find(expanded.begin(), expanded.end(), entry._relativePath) != expanded.end())
        {
            _treeView->setExpanded(entry._path, true);
        }
        if (entry._relativePath == result || result.isEmpty() && entry._path.getPath().size() == 1)
        {
            selection = {entry._path};
        }
        if (operation == FolderOperation::Create)
        {
            if (entry._relativePath == result || (isFolderOrBelow(result, entry._relativePath)) || entry._relativePath.isEmpty())
            {
                _treeView->setExpanded(entry._path, true);
            }
        }
        else if ((entry._relativePath.isEmpty() || isFolderOrBelow(result, entry._relativePath)) && entry._relativePath != result)
        {
            _treeView->setExpanded(entry._path, true);
        }
    }

    _showingEngineAssets = false;
    _treeView->setSelectedItemPaths(selection);
}

void AssetBrowser::OnContextMenu(iWidgetPtr source)
{
    _contextMenu.clear();
    _contextMenu.setPos(iMouse::getInstance().getPosition());

    if (_currentPath.isEmpty() ||
        _showingEngineAssets ||
        iResourceManager::getInstance().isInEngineDataFolder(_currentPath))
    {
        return;
    }

    iActionContextPtr actionContext = std::make_shared<iFilesystemActionContext>(_currentPath);

    iWidgetMenuPtr createMenu = new iWidgetMenu("Create");
    _contextMenu.addMenu(createMenu);

    createMenu->addAction("igor:create_scene", actionContext);
    createMenu->addAction("igor:create_material", actionContext);
    createMenu->addAction("igor:create_shader", actionContext);
    createMenu->addAction("igor:create_sprite", actionContext);
    createMenu->addAction("igor:create_script", actionContext);

    // TODO create all the assets

    // TODO create folder

    _contextMenu.open();
}

void AssetBrowser::onSelectionChangedTree(const iWidgetPtr source)
{
    _showingEngineAssets = source == _engineTreeView;
    onUpdateGridView();
}

void AssetBrowser::onSelectionChangedGrid(const iWidgetPtr source)
{
    auto selection = source->getSelection();
    if (selection.empty())
    {
        return;
    }

    // only care about first for now
    UserControlResourceIcon *icon = static_cast<UserControlResourceIcon *>(selection[0]);
    iResourceID id = icon->getResourceID();

    _resourceSelectionChanged(id);
}

void AssetBrowser::onClickShowAssetsButton(iWidgetPtr source)
{
    if (_contentMode == ContentMode::Assets)
    {
        _contentMode = ContentMode::Files;
    }
    else
    {
        _contentMode = ContentMode::Assets;
    }

    updateContentModeButton();
    onUpdateFilesystem();
}

void AssetBrowser::updateContentModeButton()
{
    _showFilesButton->setChecked(_contentMode == ContentMode::Files);
}


void AssetBrowser::onUpdateGridView()
{
    _gridView->clear();
    _hasReferencePaths = false;
    updateViewLayout();

    iUserControlTreeViewPtr treeView = _showingEngineAssets ? _engineTreeView : _treeView;
    iItemData *itemData = _showingEngineAssets ? _engineItemData.get() : _itemData.get();
    if (treeView->getSelectedItemPaths().empty())
    {
        _currentPath = "";
        return;
    }

    const iItemPtr item = itemData->getItem(treeView->getSelectedItemPaths()[0]);
    if (item == nullptr)
    {
        return;
    }

    if (!item->hasValue("relativePath"))
    {
        return;
    }
    const iaString path = item->getValue<iaString>("relativePath");

    auto &resources = iResourceManager::getInstance();
    const iaString baseFolder = _showingEngineAssets ? resources.getEngineDataFolder() : _projectFolder;
    if (baseFolder.isEmpty())
    {
        _currentPath = "";
        return;
    }

    const iaPath projectDir(baseFolder);
    const auto newPath = iaPath::fixPath(projectDir.getAbsolutePath() + IGOR_PATHSEPARATOR + path);

    _currentPath = newPath;

    if (iaPath::isDirectory(_currentPath))
    {
        iResourceManager::getInstance().getResourceProcessedEvent().remove(iResourceProcessedDelegate(this, &AssetBrowser::onResourceLoaded));

        const iaPath dir(_currentPath);
        auto files = dir.getFiles();
        for (const auto &file : files)
        {
            const iaString relativePath = iaPath::getRelativePath(projectDir.getAbsolutePath(), file.getFullFileName());
            const iResourceID resourceID = _showingEngineAssets ? resources.getEngineResourceID(relativePath) : resources.getResourceID(relativePath);
            if (_contentMode == ContentMode::Assets &&
                resourceID == iResourceID(IGOR_INVALID_ID))
            {
                continue;
            }

            UserControlResourceIcon *icon = new UserControlResourceIcon(relativePath, "", _gridView, _showingEngineAssets);
            icon->setListView(_listView);
        }

        const auto resourceIDs = _showingEngineAssets ? resources.getEngineResourceIDs() : resources.getDictionaryResourceIDs();
        for (const auto &resourceID : resourceIDs)
        {
            const iaString relativePath = iResourceManager::getInstance().getFilename(resourceID);
            const iaPath resourcePath(iaPath::fixPath(projectDir.getAbsolutePath() + IGOR_PATHSEPARATOR + relativePath));
            if (resourcePath.exists() ||
                iaPath::fixPath(resourcePath.getParentPath()) != iaPath::fixPath(_currentPath))
            {
                continue;
            }

            UserControlResourceIcon *icon = new UserControlResourceIcon(relativePath, "", _gridView, _showingEngineAssets);
            icon->setListView(_listView);
        }
    }
    else
    {
        const iaFile file(_currentPath);
        if (!IGOR_SUPPORTED_MODEL_EXTENSION(file.getExtension()))
        {
            return;
        }

        iResourceManager::getInstance().getResourceProcessedEvent().add(iResourceProcessedDelegate(this, &AssetBrowser::onResourceLoaded), false, iaExecuteType::NextFrameMainThread);

        const iaString relativePath = iaPath::getRelativePath(projectDir.getAbsolutePath(), file.getFullFileName());
        _currentFocussedResource = _showingEngineAssets ? resources.getEngineResourceID(relativePath) : resources.getResourceID(relativePath);
        _hasReferencePaths = true;
        updateViewLayout();
        iModelPtr model = iResourceManager::getInstance().requestResource<iModel>(_currentFocussedResource);
        if (model->isValid())
        {
            std::vector<iaString> meshPaths;
            model->findMeshPaths(meshPaths);

            for (const auto &path : meshPaths)
            {
                UserControlResourceIcon *icon = new UserControlResourceIcon(relativePath, path, _gridView, _showingEngineAssets);
                icon->setListView(_listView);
            }
        }
    }
}

void AssetBrowser::onResourceLoaded(iResourceID resourceID)
{
    if (_currentFocussedResource != resourceID)
    {
        return;
    }

    onUpdateGridView();
}

void AssetBrowser::onRefreshGridView()
{
    for (auto child : _gridView->getChildren())
    {
        UserControlResourceIcon *icon = static_cast<UserControlResourceIcon *>(child);
        icon->refresh();
    }
}

void AssetBrowser::update(const iaPath &dir, iItemPtr item, bool engineAssets)
{
    const iaPath projectDir(engineAssets ? iResourceManager::getInstance().getEngineDataFolder() : _projectFolder);
    auto dirs = dir.getDirectories();
    auto files = dir.getFiles();

    for (const auto &subDir : dirs)
    {
        iItemPtr child = item->addItem(subDir.getName());
        child->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
        iaString relativePath = iaPath::getRelativePath(projectDir.getAbsolutePath(), subDir.getAbsolutePath());
        child->setValue<iaString>("relativePath", relativePath);

        update(subDir, child, engineAssets);
    }

    for (const auto &file : files)
    {
        const iaString relativePath = iaPath::getRelativePath(projectDir.getAbsolutePath(), file.getFullFileName());
        const iResourceID resourceID = engineAssets ? iResourceManager::getInstance().getEngineResourceID(relativePath) : iResourceManager::getInstance().getResourceID(relativePath);
        if (_contentMode == ContentMode::Assets &&
            resourceID == iResourceID(IGOR_INVALID_ID))
        {
            continue;
        }

        iItemPtr child = item->addItem(file.getStem());
        child->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_file_model");
        child->setValue<iaString>("relativePath", relativePath);
    }
}

bool AssetBrowser::onEvent(const iEvent &event)
{
    iWidget::onEvent(event);

    if (!event.isOfKind(iEventKind::Filesystem))
    {
        return false;
    }

    onUpdateFilesystem();

    return false;
}

void AssetBrowser::onUpdateEngineFilesystem()
{
    _engineItemData = std::make_unique<iItemData>();

    iItemPtr engineRoot = _engineItemData->addItem("igor");
    engineRoot->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
    engineRoot->setValue<iaString>("relativePath", "");

    const iaString engineFolder = iResourceManager::getInstance().getEngineDataFolder();
    if (!engineFolder.isEmpty() && iaPath::isDirectory(engineFolder))
    {
        update(iaPath(engineFolder), engineRoot, true);
    }
    _engineTreeView->setItems(_engineItemData.get());
}

void AssetBrowser::onUpdateFilesystem()
{
    onUpdateEngineFilesystem();

    if (_projectFolder.isEmpty())
    {
        if (_showingEngineAssets)
        {
            onUpdateGridView();
        }
        return;
    }

    _itemData = std::unique_ptr<iItemData>(new iItemData());

    const iaPath projectDir(_projectFolder);
    iItemPtr projectRoot = _itemData->addItem(projectDir.getName());
    projectRoot->setValue<iaString>(IGOR_ITEM_DATA_ICON, "igor_icon_folder");
    projectRoot->setValue<iaString>("relativePath", "");
    update(projectDir, projectRoot);
    _treeView->setItems(_itemData.get());
    onUpdateGridView();
}

void AssetBrowser::onResourceDeleted(const iResourceID &resourceID)
{
    if (!_showingEngineAssets)
    {
        onUpdateFilesystem();
    }
}

void AssetBrowser::setProjectFolder(const iaString &projectFolder)
{
    iFilesystem::getInstance().stopListenToChanges(_projectFolder);
    _projectFolder = projectFolder;
    iFilesystem::getInstance().listenToChanges(_projectFolder, true);

    onUpdateFilesystem();
}

const iaString &AssetBrowser::getProjectPath() const
{
    return _projectFolder;
}

ResourceSelectionChangedEvent &AssetBrowser::getResourceSelectionChangedEvent()
{
    return _resourceSelectionChanged;
}

void AssetBrowser::onProjectLoaded(const iaString &projectfile)
{
    setProjectFolder(iProject::getInstance().getProjectPath());
}

void AssetBrowser::onProjectUnloaded()
{
    _folderProject = "";
    if (_folderDialog.isOpen())
    {
        _folderDialog.close();
    }
    if (_deleteFolderDialog.isOpen())
    {
        _deleteFolderDialog.close();
    }
}

void AssetBrowser::onProjectReloaded()
{
}