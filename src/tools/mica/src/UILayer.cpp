
// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UILayer.h"
#include "outliner/WriteProtection.h"

#include <igor/system/iApplication.h>

#include <cstdlib>

UILayer::UILayer(iWindowPtr window, int32 zIndex)
    : iLayerWidgets(iWidgetThemePtr(new iWidgetDefaultTheme(iResourceManager::getInstance().loadResource<iTexture>("igor_font_default"))), window, "Widgets", zIndex)
{
}

void UILayer::onInit()
{
    iLayerWidgets::onInit();

    _mainDialog = new MainDialog();
    _mainDialog->setEnabled();
    _mainDialog->setVisible();

    _splashDialog = new SplashDialog();
    _splashDialog->open(nullptr,true);

    _propertiesDialog = new PropertiesEditor();
    _propertiesDialog->setEnabled();
    _propertiesDialog->setVisible();

    _outliner = new Outliner();
    _outliner->setEnabled();
    _outliner->setVisible();

    _assetBrowser = new AssetBrowser();
    _assetBrowser->setEnabled();
    _assetBrowser->setVisible();
    _assetBrowser->getResourceSelectionChangedEvent().add(ResourceSelectionChangedDelegate(_propertiesDialog, &PropertiesEditor::setSelectionResource));

    _viewport = new Viewport();
    _viewport->setEnabled();
    _viewport->setVisible();

    _settings = new Settings();
    _voxelTerrainEditor = new VoxelTerrainEditor();
    _voxelTerrainEditor->setDockAnchor(_propertiesDialog);

    _mainDialog->getCreateProjectEvent().add(CreateProjectDelegate(this, &UILayer::onCreateProject));
    _mainDialog->getLoadProjectEvent().add(LoadProjectDelegate(this, &UILayer::onLoadProject));
    _mainDialog->getSaveProjectEvent().add(SaveProjectDelegate(this, &UILayer::onSaveProject));
    _mainDialog->getCloseProjectEvent().add(SaveProjectDelegate(this, &UILayer::onCloseProject));
    _mainDialog->getOpenSettingsEvent().add(SaveProjectDelegate(this, &UILayer::onOpenSettings));

    iProject::getInstance().setLoadProjectRequestCallback([this](const iaString &path, iProject::iMode mode) { return onLoadProjectRequest(path, mode); });
    iApplication::getInstance().setExitRequestCallback(std::bind(&UILayer::onExitRequest, this));

    iWidgetSplitterPtr rootSplitter = _mainDialog->getDockingLayout()->getRootSplitter();
    iWidgetSplitterPtr splitter0 = new iWidgetSplitter(true);
    iWidgetSplitterPtr splitter1 = new iWidgetSplitter(true);

    rootSplitter->setOrientation(iSplitterOrientation::Vertical);
    rootSplitter->setRatio(0.1f);
    rootSplitter->addWidget(_outliner);
    rootSplitter->addWidget(splitter0);

    _materialsPanel = new MaterialsPanel();
    _materialsPanel->setDockAnchor(_outliner);
    _materialsPanel->getResourceSelectionChangedEvent().add(ResourceSelectionChangedDelegate(_propertiesDialog, &PropertiesEditor::setSelectionResource));
    _materialsPanel->getMaterialDeletedEvent().add(MaterialDeletedDelegate(_propertiesDialog, &PropertiesEditor::onResourceDeleted));
    _materialsPanel->getMaterialDeletedEvent().add(MaterialDeletedDelegate(_assetBrowser, &AssetBrowser::onResourceDeleted));
    _mainDialog->getToggleMaterialsEvent().add(ToggleMaterialsDelegate(this, &UILayer::onToggleMaterials));

    splitter0->setOrientation(iSplitterOrientation::Vertical);
    splitter0->setRatio(0.8f);
    splitter0->addWidget(splitter1);
    splitter0->addWidget(_propertiesDialog);

    splitter1->setOrientation(iSplitterOrientation::Horizontal);
    splitter1->setRatio(0.7f);
    splitter1->addWidget(_viewport);
    splitter1->addWidget(_assetBrowser);

    // docked sections keep their size when the window is resized, the viewport takes the change
    _outliner->setStickySize();
    _propertiesDialog->setStickySize();
    _assetBrowser->setStickySize();

    _mainDialog->getSyncMaterialsEvent().add(SyncMaterialsDelegate(this, &UILayer::onSyncMaterials));

    if (!restoreLayout() &&
        iConfig::isInstantiated() &&
        iConfig::getInstance().hasValue("mica.materialsPanel.open") &&
        iConfig::getInstance().getValue("mica.materialsPanel.open") == "true")
    {
        _materialsPanel->showPanel();
    }

    onSyncMaterials();
}

std::vector<iDialogPtr> UILayer::getLayoutPanels() const
{
    return {_outliner, _viewport, _assetBrowser, _propertiesDialog, _materialsPanel, _voxelTerrainEditor};
}

iaString UILayer::getLayoutFilename() const
{
    const char *home = std::getenv("HOME");
    if (home == nullptr)
    {
        return "";
    }

    return iaString(home) + "/.config/igor/mica_layout.json";
}

bool UILayer::restoreLayout()
{
    const iaString filename = getLayoutFilename();
    if (filename.isEmpty())
    {
        return false;
    }

    iDockingLayoutState state;
    if (!loadDockingLayouts(filename, state))
    {
        return false;
    }

    if (!applyDockingLayout(_mainDialog->getDockingLayout(), getLayoutPanels(), state))
    {
        return false;
    }

    if (state._windowWidth > 0 && state._windowHeight > 0 && !getWindow()->isFullscreen())
    {
        getWindow()->setSize(state._windowWidth, state._windowHeight);
    }

    return true;
}

void UILayer::saveLayout()
{
    const iaString filename = getLayoutFilename();
    if (filename.isEmpty())
    {
        return;
    }

    iDockingLayoutState state = captureDockingLayout(_mainDialog->getDockingLayout(), getLayoutPanels());
    state._windowWidth = getWindow()->getWidth();
    state._windowHeight = getWindow()->getHeight();
    saveDockingLayouts(filename, state);
}

void UILayer::onDeinit()
{
    // TODO unique pointers
    saveLayout();

    delete _propertiesDialog;
    _propertiesDialog = nullptr;

    _materialsPanel->saveLayout();
    delete _materialsPanel;
    _materialsPanel = nullptr;

    delete _assetBrowser;
    _assetBrowser = nullptr;

    delete _viewport;
    _viewport = nullptr;

    delete _outliner;
    _outliner = nullptr;

    delete _mainDialog;
    _mainDialog = nullptr;

    delete _splashDialog;
    _splashDialog = nullptr;

    delete _voxelTerrainEditor;
    _voxelTerrainEditor = nullptr;

    delete _settings;
    _settings = nullptr;


    iProject::getInstance().setLoadProjectRequestCallback(nullptr);
    iApplication::getInstance().setExitRequestCallback(nullptr);

    // call base class
    iLayerWidgets::onDeinit();
}

void UILayer::onCreateProject()
{
    _fileDialog.open(iDialogCloseDelegate(this, &UILayer::onCreateProjectDialogClosed), iFileDialogPurpose::SelectFolder, iaPath::getCurrentDirectory());
}

void UILayer::onCreateProjectDialogClosed(iDialogPtr dialog)
{
    if (_fileDialog.getReturnState() != iDialogReturnState::Ok)
    {
        return;
    }

    _pendingPath = _fileDialog.getFullPath();
    if (askUnsavedChanges(PendingAction::CreateProject))
    {
        return;
    }

    _pendingAction = PendingAction::CreateProject;
    performPendingAction();
}

void UILayer::onLoadProject()
{
    _fileDialog.open(iDialogCloseDelegate(this, &UILayer::onLoadProjectDialogClosed), iFileDialogPurpose::Load, iaPath::getCurrentDirectory(), {"project"});
}

void UILayer::onLoadProjectDialogClosed(iDialogPtr dialog)
{
    if (_fileDialog.getReturnState() != iDialogReturnState::Ok)
    {
        return;
    }

    iProject::getInstance().load(_fileDialog.getFullPath(), iProject::iMode::Edit);
}

void UILayer::onSaveProject()
{
    iProject::getInstance().save();
}

void UILayer::onOpenSettings()
{
    _settings->open();
}

void UILayer::onCloseProject()
{
    if (askUnsavedChanges(PendingAction::CloseProject))
    {
        return;
    }

    iProject::getInstance().unload();
}

void UILayer::onEvent(iEvent &event)
{
    iLayerWidgets::onEvent(event);

    event.dispatch<iEventKeyDown>(IGOR_BIND_EVENT_FUNCTION(UILayer::onKeyDown));
}

bool UILayer::onKeyDown(iEventKeyDown &event)
{
    switch (event.getKey())
    {
    case iKeyCode::N:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl))
        {
            onCloseProject();
            return true;
        }

    case iKeyCode::D:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl) &&
            iProject::getInstance().isLoaded())
        {
            if (WriteProtection::getInstance().isAnyWriteProtected(iProject::getInstance().getRootScene()->getID(), iProject::getInstance().getRootScene()->getSelection()))
            {
                return true;
            }
            iProject::getInstance().getRootScene()->duplicate();
            return true;
        }

    case iKeyCode::X:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl) &&
            iProject::getInstance().isLoaded())
        {
            if (WriteProtection::getInstance().isAnyWriteProtected(iProject::getInstance().getRootScene()->getID(), iProject::getInstance().getRootScene()->getSelection(), true))
            {
                return true;
            }
            iProject::getInstance().getRootScene()->cut();
            return true;
        }

    case iKeyCode::C:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl) &&
            iProject::getInstance().isLoaded())
        {
            iProject::getInstance().getRootScene()->copy();
            return true;
        }

    case iKeyCode::V:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl) &&
            iProject::getInstance().isLoaded())
        {
            const auto &selection = iProject::getInstance().getRootScene()->getSelection();
            if (selection.size() == 1 &&
                WriteProtection::getInstance().isPasteWriteProtected(iProject::getInstance().getRootScene()->getID(), selection[0]))
            {
                return true;
            }
            iProject::getInstance().getRootScene()->paste();
            return true;
        }

    case iKeyCode::O:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl))
        {
            onLoadProject();
            return true;
        }

    case iKeyCode::S:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl))
        {
            iProject::getInstance().save();
            return true;
        }

    case iKeyCode::Delete:
        if (iProject::getInstance().isLoaded())
        {
            if (WriteProtection::getInstance().isAnyWriteProtected(iProject::getInstance().getRootScene()->getID(),
                                                                   iProject::getInstance().getRootScene()->getSelection(), true))
            {
                return true;
            }

            const auto &selection = iProject::getInstance().getRootScene()->getSelection();
            for (const auto &entityID : selection)
            {
                iProject::getInstance().getRootScene()->destroyEntity(entityID);
            }
            return true;
        }

        /* TODO cycle through layouts ie maximal viewport size or even full screen
    case iKeyCode::Space:
        if (iKeyboard::getInstance().keyPressed(iKeyCode::LControl))
        {
        }
        return true; */
    }

    return false;
}


bool UILayer::askUnsavedChanges(PendingAction action)
{
    if (!iProject::getInstance().isLoaded() ||
        !iProject::getInstance().isModified())
    {
        return false;
    }

    _pendingAction = action;
    _unsavedChangesDialog.open(iaString("The project \"") + iProject::getInstance().getName() + "\" has unsaved changes.", iMessageBoxButtons::YesNoCancel,
                               iDialogCloseDelegate(this, &UILayer::onUnsavedChangesDialogClosed), "Save", "Discard", "Cancel");
    return true;
}

void UILayer::performPendingAction()
{
    const PendingAction action = _pendingAction;
    _pendingAction = PendingAction::None;

    switch (action)
    {
    case PendingAction::CloseProject:
        iProject::getInstance().unload();
        break;

    case PendingAction::Quit:
        _quitApproved = true;
        iApplication::getInstance().exit();
        break;

    case PendingAction::LoadProject:
        iProject::getInstance().approveNextLoad();
        iProject::getInstance().load(_pendingPath, _pendingMode);
        break;

    case PendingAction::CreateProject:
        iProject::getInstance().unload();
        iProject::getInstance().create(_pendingPath);
        _assetBrowser->setProjectFolder(iProject::getInstance().getProjectPath());
        break;

    case PendingAction::None:
        break;
    }
}

void UILayer::onUnsavedChangesDialogClosed(iDialogPtr dialog)
{
    switch (_unsavedChangesDialog.getReturnState())
    {
    case iDialogReturnState::Yes:
        iProject::getInstance().save();
        performPendingAction();
        break;

    case iDialogReturnState::No:
        iProject::getInstance().discardChanges();
        performPendingAction();
        break;

    default:
        _pendingAction = PendingAction::None;
        break;
    }
}

bool UILayer::onLoadProjectRequest(const iaString &path, iProject::iMode mode)
{
    _pendingPath = path;
    _pendingMode = mode;
    return askUnsavedChanges(PendingAction::LoadProject);
}

bool UILayer::onExitRequest()
{
    if (_quitApproved)
    {
        return true;
    }

    return !askUnsavedChanges(PendingAction::Quit);
}

void UILayer::onToggleMaterials()
{
    if (_materialsPanel->isVisible())
    {
        _materialsPanel->close();
    }
    else
    {
        _materialsPanel->showPanel();
    }

    onSyncMaterials();
}

void UILayer::onSyncMaterials()
{
    if (_materialsPanel != nullptr)
    {
        _mainDialog->setMaterialsPanelOpen(_materialsPanel->isVisible());
    }
}

void UILayer::updateWindowTitle()
{
    onSyncMaterials();
    iaString title = "Mica";
    if (iProject::getInstance().isLoaded())
    {
        title += iaString(" - ") + iProject::getInstance().getName();
        if (iProject::getInstance().isModified())
        {
            title += "*";
        }
    }

    if (title != _windowTitle)
    {
        _windowTitle = title;
        getWindow()->setTitle(title);
    }
}

void UILayer::onUpdate()
{
    iLayerWidgets::onUpdate();

    updateWindowTitle();
}
