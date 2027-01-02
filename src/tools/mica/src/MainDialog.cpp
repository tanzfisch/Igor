// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "MainDialog.h"
#include "outliner/WriteProtection.h"

#include <codecvt>
#include <filesystem>
#include <fstream>
#include <locale>
#include <stdexcept>

MainDialog::MainDialog()
{
    onInitUI();

    iProject::getInstance().getProjectLoadedEvent().add(iProjectLoadedDelegate(this, &MainDialog::onProjectLoaded));
    iProject::getInstance().getProjectUnloadedEvent().add(iProjectUnloadedDelegate(this, &MainDialog::onProjectUnloaded));
}

MainDialog::~MainDialog()
{
    if (iProject::isInstantiated())
    {
        iProject::getInstance().getProjectLoadedEvent().remove(iProjectLoadedDelegate(this, &MainDialog::onProjectLoaded));
        iProject::getInstance().getProjectUnloadedEvent().remove(iProjectUnloadedDelegate(this, &MainDialog::onProjectUnloaded));
    }
}

void MainDialog::onInitUI()
{
    setTitle("Mica");
    setZValue(10000);
    setDockable(false);
    setMoveable(false);
    setHeaderEnabled(false);
    setHorizontalAlignment(iHorizontalAlignment::Stretch);
    setVerticalAlignment(iVerticalAlignment::Stretch);

    _playStopButton = new iWidgetButton();
    _playStopButton->setIcon("igor_icon_play");
    _playStopButton->setCheckable(true);
    _playStopButton->setChecked(false);
    _playStopButton->getClickEvent().add(iClickDelegate(this, &MainDialog::onPlayStop));
    _playStopButton->setEnabled(false);

    iWidgetBoxLayoutPtr playButtonBox = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal);
    playButtonBox->setHorizontalAlignment(iHorizontalAlignment::Right);
    playButtonBox->setVerticalAlignment(iVerticalAlignment::Stretch);
    playButtonBox->addWidget(_playStopButton);

    iWidgetGridLayoutPtr mainMenuLayout = new iWidgetGridLayout();
    mainMenuLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    mainMenuLayout->setVerticalAlignment(iVerticalAlignment::Top);
    mainMenuLayout->appendColumns(1);
    mainMenuLayout->addWidget(createMenu(), 0, 0);
    mainMenuLayout->addWidget(playButtonBox, 1, 0);

    iWidgetBoxLayoutPtr vbox = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, this);
    vbox->setStretchIndex(1);
    vbox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    vbox->setVerticalAlignment(iVerticalAlignment::Stretch);
    vbox->addWidget(mainMenuLayout);
    _dockingLayout = new iWidgetDockingLayout();
    vbox->addWidget(_dockingLayout);
}

void MainDialog::onPlayStop(iWidgetPtr source)
{
    _playStopButton->setChecked(!_playStopButton->isChecked());
    bool playing = _playStopButton->isChecked();
    _playStopButton->setIcon(playing ? "igor_icon_stop" : "igor_icon_play");

    iProject::getInstance().setMode(playing ? iProject::iMode::Runtime : iProject::iMode::Edit);
}

void MainDialog::onRecentProjectOpen(iWidgetMenuPtr menu)
{
    menu->clear();
    if (iConfig::getInstance().hasValue("mica.recentProjects"))
    {
        const std::vector<iaString> recent = iConfig::getInstance().getValueAsArray("mica.recentProjects");
        std::vector<iaString> cleanup;

        for (const auto &project : recent)
        {
            if (!iaPath::exists(project))
            {
                continue;
            }

            cleanup.push_back(project);

            iActionContextPtr actionContext = std::make_shared<iFilesystemActionContext>(project);
            menu->addAction("igor:load_project", actionContext);
        }

        iConfig::getInstance().setValue("mica.recentProjects", cleanup);
    }
}

iWidgetMenuBarPtr MainDialog::createMenu()
{
    iWidgetMenuBarPtr menuBar = new iWidgetMenuBar();
    menuBar->setHorizontalAlignment(iHorizontalAlignment::Left);

    iWidgetMenuPtr fileMenu = new iWidgetMenu("File");
    fileMenu->addCallback(iClickDelegate(this, &MainDialog::onCreateProject), "New Project", "Create a new project");
    fileMenu->addSeparator();
    fileMenu->addCallback(iClickDelegate(this, &MainDialog::onLoadProject), "Open Project", "Loading an existing project", "igor_icon_load");
    iWidgetMenuPtr recentMenu = new iWidgetMenu("Open Recent");
    recentMenu->getPreMenuOpenEvent().add(iPreMenuOpenDelegate(this, &MainDialog::onRecentProjectOpen));
    fileMenu->addMenu(recentMenu);
    fileMenu->addSeparator();
    fileMenu->addCallback(iClickDelegate(this, &MainDialog::onSaveProject), "Save", "Saving the current project", "igor_icon_save");
    fileMenu->addSeparator();
    fileMenu->addCallback(iClickDelegate(this, &MainDialog::onCloseProject), "Close Project", "Closing the current project");
    fileMenu->addSeparator();
    fileMenu->addCallback(iClickDelegate(this, &MainDialog::onOpenSettings), "Settings", "Open Settings");

    fileMenu->addSeparator();
    fileMenu->addAction("igor:exit");
    menuBar->addMenu(fileMenu);

    iWidgetMenuPtr editMenu = new iWidgetMenu("Edit");
    // TODO copy paste etc
    menuBar->addMenu(editMenu);

    iWidgetMenuPtr viewMenu = new iWidgetMenu("View");
    // TODO move viewport buttons in here
    viewMenu->getPreMenuOpenEvent().add(iPreMenuOpenDelegate(this, &MainDialog::onViewMenuOpen));
    onViewMenuOpen(viewMenu);
    menuBar->addMenu(viewMenu);

    iWidgetMenuPtr createMenu = new iWidgetMenu("Create");
    createMenu->getPreMenuOpenEvent().add(iPreMenuOpenDelegate(this, &MainDialog::onCreateMenuOpen));
    menuBar->addMenu(createMenu);

    iWidgetMenuPtr projectMenu = new iWidgetMenu("Project");
    projectMenu->addCallback(iClickDelegate(this, &MainDialog::onSaveProjectTree), "Save Project Tree", "Saves the current project tree to a text file");
    menuBar->addMenu(projectMenu);

    return menuBar;
}

iWidgetDockingLayoutPtr MainDialog::getDockingLayout() const
{
    return _dockingLayout;
}

CreateProjectEvent &MainDialog::getCreateProjectEvent()
{
    return _createProject;
}

LoadProjectEvent &MainDialog::getLoadProjectEvent()
{
    return _loadProject;
}

SaveProjectEvent &MainDialog::getSaveProjectEvent()
{
    return _saveProject;
}

CloseProjectEvent &MainDialog::getCloseProjectEvent()
{
    return _closeProject;
}

CloseProjectEvent &MainDialog::getOpenSettingsEvent()
{
    return _openSettings;
}

void MainDialog::onViewMenuOpen(iWidgetMenuPtr menu)
{
    _syncMaterials();

    if (_materialsMenuItem == nullptr)
    {
        _materialsMenuItem = menu->addCheckableCallback(iClickDelegate(this, &MainDialog::onToggleMaterials), "Materials", _materialsPanelOpen, "Show or hide the Materials panel");
    }

    _materialsMenuItem->setChecked(_materialsPanelOpen);
}

SyncMaterialsEvent &MainDialog::getSyncMaterialsEvent()
{
    return _syncMaterials;
}

void MainDialog::onToggleMaterials(const iWidgetPtr source)
{
    _toggleMaterials();
}

ToggleMaterialsEvent &MainDialog::getToggleMaterialsEvent()
{
    return _toggleMaterials;
}

void MainDialog::setMaterialsPanelOpen(bool open)
{
    _materialsPanelOpen = open;
    if (_materialsMenuItem != nullptr)
    {
        _materialsMenuItem->setChecked(open);
    }
}

void MainDialog::onCreateProject(const iWidgetPtr source)
{
    _createProject();
}

void MainDialog::onLoadProject(const iWidgetPtr source)
{
    _loadProject();
}

void MainDialog::onSaveProject(const iWidgetPtr source)
{
    _saveProject();
}

void MainDialog::onCloseProject(const iWidgetPtr source)
{
    _closeProject();
}

void MainDialog::onOpenSettings(const iWidgetPtr source)
{
    _openSettings();
}

void MainDialog::onSaveProjectTree(const iWidgetPtr source)
{
    iProject &project = iProject::getInstance();
    if (!project.isLoaded())
    {
        con_err("can't save project tree: no project loaded");
        return;
    }

    iaString name = project.getName();
    for (int64 i = 0; i < name.getLength(); ++i)
    {
        if (name[i] == L'/' || name[i] == L'\\')
        {
            name[i] = L'_';
        }
    }

    if (name.isEmpty())
    {
        name = iaPath::getName(project.getProjectPath());
    }
    if (name.isEmpty())
    {
        name = "project";
    }

    const iaString path = project.getProjectPath() + IGOR_PATHSEPARATOR + name + "_tree.txt";
    _projectTreeFileDialog.open(iDialogCloseDelegate(this, &MainDialog::onSaveProjectTreeDialogClosed), iFileDialogPurpose::Save, path, {"txt"});
    _projectTreeFileDialog.setReturnState(iDialogReturnState::Cancel);
}

void MainDialog::onSaveProjectTreeDialogClosed(iDialogPtr dialog)
{
    if (_projectTreeFileDialog.getReturnState() != iDialogReturnState::Ok)
    {
        return;
    }

    if (_projectTreeFileDialog.getFilename().isEmpty())
    {
        con_err("can't save project tree: no file name given");
        return;
    }

    const iaString path = _projectTreeFileDialog.getFullPath();

    iEntityPrintTraverser print(true);
    print.traverse(iProject::getInstance().getRootScene());
    const iaString output = print.getOutput();

    std::ofstream stream;
    stream.open(std::filesystem::path(path.getData()));

    bool success = stream.is_open();

    if (success &&
        !output.isEmpty())
    {
        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
        try
        {
            stream << converter.to_bytes(output.getData());
        }
        catch (const std::range_error &)
        {
            success = false;
        }
    }

    if (stream.is_open())
    {
        stream.close();
        success = success && !stream.fail();
    }

    if (success)
    {
        con_info("project tree written to \"" << path << "\"");
    }
    else
    {
        con_err("can't write project tree to \"" << path << "\"");
    }
}

static std::shared_ptr<iEntityActionContext> getMainCreateEntityContext()
{
    iProject &project = iProject::getInstance();
    iEntityScenePtr scene = project.isLoaded() ? project.getRootScene() : nullptr;
    if (scene == nullptr)
    {
        return nullptr;
    }

    iEntityPtr parent = scene->getRootEntity();
    for (const auto &entityID : scene->getSelection())
    {
        iEntityPtr selected = scene->getEntity(entityID);
        if (selected != nullptr)
        {
            parent = selected;
            break;
        }
    }

    return std::make_shared<iEntityActionContext>(scene->getID(), std::vector<iEntityID>{parent->getID()});
}

void MainDialog::onCreateMenuOpen(iWidgetMenuPtr menu)
{
    menu->clear();

    auto context = getMainCreateEntityContext();
    if (context == nullptr)
    {
        iActionPtr action = iActionManager::getInstance().getAction("igor:create_new_entity");
        menu->addCallback(iClickDelegate(this, &MainDialog::onCreateEntity), action->getBrief(), action->getDescription(), action->getIcon(), false);
        return;
    }

    const bool editable = !WriteProtection::getInstance().isAnyWriteProtected(context->getSceneID(), context->getEntities());
    menu->getDialogMenu()->addAction("igor:create_new_entity", context, editable);
}

void MainDialog::onCreateEntity(const iWidgetPtr source)
{
    auto context = getMainCreateEntityContext();
    if (context != nullptr &&
        !WriteProtection::getInstance().isAnyWriteProtected(context->getSceneID(), context->getEntities()))
    {
        iActionManager::getInstance().getAction("igor:create_new_entity")->execute(*context);
    }
}

void MainDialog::onProjectLoaded(const iaString &projectfile)
{
    _playStopButton->setEnabled(true);
}

void MainDialog::onProjectUnloaded()
{
    _playStopButton->setEnabled(false);
}