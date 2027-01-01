
// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UILayer.h"
#include "outliner/WriteProtection.h"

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

    // TODO load layout configuration here instead of this hack
    iWidgetSplitterPtr rootSplitter = static_cast<iWidgetSplitterPtr>(_mainDialog->getChildren()[0]->getChildren()[1]->getChildren()[0]);
    iWidgetSplitterPtr splitter0 = new iWidgetSplitter(true);
    iWidgetSplitterPtr splitter1 = new iWidgetSplitter(true);

    rootSplitter->setOrientation(iSplitterOrientation::Vertical);
    rootSplitter->setRatio(0.1f);
    rootSplitter->addWidget(_outliner);
    rootSplitter->addWidget(splitter0);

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

}

void UILayer::onDeinit()
{
    // TODO unique pointers
    delete _propertiesDialog;
    _propertiesDialog = nullptr;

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

    iProject::getInstance().create(_fileDialog.getFullPath());
    _assetBrowser->setProjectFolder(iProject::getInstance().getProjectPath());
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

    iProject::getInstance().unload();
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
            iProject::getInstance().unload();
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
