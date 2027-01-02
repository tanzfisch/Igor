//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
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

#ifndef MICA_MAIN_LAYOUT_H
#define MICA_MAIN_LAYOUT_H

#include <igor/igor.h>
using namespace igor;

IGOR_EVENT_DEFINITION_NO_ARGS(CreateProject);
IGOR_EVENT_DEFINITION_NO_ARGS(LoadProject);
IGOR_EVENT_DEFINITION_NO_ARGS(SaveProject);
IGOR_EVENT_DEFINITION_NO_ARGS(CloseProject);
IGOR_EVENT_DEFINITION_NO_ARGS(OpenSettings);
IGOR_EVENT_DEFINITION_NO_ARGS(ToggleMaterials);
IGOR_EVENT_DEFINITION_NO_ARGS(SyncMaterials);

/*! main dialog
 */
class MainDialog : public iDialog
{
public:
    /*! init
     */
    MainDialog();

    /*! unregisters from project events
     */
    ~MainDialog();

    /*! \returns create project event
     */
    CreateProjectEvent &getCreateProjectEvent();

    /*! \returns load project event
     */
    LoadProjectEvent &getLoadProjectEvent();

    /*! \returns save project event
     */
    SaveProjectEvent &getSaveProjectEvent();

    /*! \returns close project event
     */
    CloseProjectEvent &getCloseProjectEvent();

    /*! \returns open settings event
     */
    CloseProjectEvent &getOpenSettingsEvent();

    /*! \returns event to show or hide the materials panel
     */
    ToggleMaterialsEvent &getToggleMaterialsEvent();

    /*! \returns event requesting the current visibility of the materials panel
     */
    SyncMaterialsEvent &getSyncMaterialsEvent();

    /*! \returns the docking layout that holds the dockable dialogs
     */
    iWidgetDockingLayoutPtr getDockingLayout() const;

    /*! sets whether the materials panel is open

    \param open true if the materials panel is open
     */
    void setMaterialsPanelOpen(bool open);

private:
    /*! the docking layout that holds the dockable dialogs
     */
    iWidgetDockingLayoutPtr _dockingLayout = nullptr;

    /*! event to show or hide the materials panel
     */
    ToggleMaterialsEvent _toggleMaterials;

    /*! event requesting the current visibility of the materials panel
     */
    SyncMaterialsEvent _syncMaterials;

    /*! checkable materials entry of the view menu
     */
    iWidgetButtonPtr _materialsMenuItem = nullptr;

    /*! true if the materials panel is open
     */
    bool _materialsPanelOpen = false;

    /*! create project event
     */
    CreateProjectEvent _createProject;

    /*! load project event
     */
    LoadProjectEvent _loadProject;

    /*! save project event
     */
    SaveProjectEvent _saveProject;

    /*! save project event
     */
    CloseProjectEvent _closeProject;

    /*! open settings event
     */
    OpenSettingsEvent _openSettings;

    /*! play button
     */
    iWidgetButtonPtr _playStopButton = nullptr;

    /*! file dialog for saving the project tree
     */
    iDialogFileSelect _projectTreeFileDialog;

    /*! init ui
     */
    void onInitUI();

    /*! triggers create project event

    \param source the event source
    */
    void onCreateProject(const iWidgetPtr source);

    /*! triggers load project event

    \param source the event source
    */
    void onLoadProject(const iWidgetPtr source);

    /*! triggers save project event

    \param source the event source
    */
    void onSaveProject(const iWidgetPtr source);

    /*! triggers close project event

    \param source the event source
    */
    void onCloseProject(const iWidgetPtr source);

    /*! triggers open settings event
     */
    void onOpenSettings(const iWidgetPtr source);

    /*! rebuilds the view menu

    \param menu the view menu
     */
    void onViewMenuOpen(iWidgetMenuPtr menu);

    /*! shows or hides the materials panel

    \param source the event source
     */
    void onToggleMaterials(const iWidgetPtr source);

    /*! creates main application menu

    \returns created menu
    */
    iWidgetMenuBarPtr createMenu();

    /*! opens dialog to choose where to save the project tree

    \param source the event source
     */
    void onSaveProjectTree(const iWidgetPtr source);

    /*! writes the project tree to the file chosen in the dialog

    \param dialog the file dialog
     */
    void onSaveProjectTreeDialogClosed(iDialogPtr dialog);

    /*! on pre recent project menu open

    \param menu the recent project menu
    */
    void onRecentProjectOpen(iWidgetMenuPtr menu);

    /*! on play button pressed
     */
    void onPlayStop(iWidgetPtr source);

    /*! populates the create menu for the current project and selection

    \param menu the create menu
    */
    void onCreateMenuOpen(iWidgetMenuPtr menu);

    /*! executes the create entity action for the current project and selection

    \param source the event source
    */
    void onCreateEntity(const iWidgetPtr source);

    /*! on project loaded event

    \param projectfile the project file loaded
    */
    void onProjectLoaded(const iaString &projectfile);

    /*! on project unloaded event
     */
    void onProjectUnloaded();
};

#endif // MICA_MAIN_LAYOUT_H
