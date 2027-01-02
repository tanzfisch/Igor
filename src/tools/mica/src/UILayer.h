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

#ifndef MICA_UILAYER_H
#define MICA_UILAYER_H

#include "outliner/Outliner.h"
#include "asset_browser/AssetBrowser.h"
#include "materials/MaterialsPanel.h"
#include "MainDialog.h"

#include <vector>
#include "SplashDialog.h"
#include "properties_editor/PropertiesEditor.h"
#include "viewport/Viewport.h"
#include "settings/Settings.h"
#include "voxel_terrain_editor/VoxelTerrainEditor.h"

#include <igor/ui/dialogs/iDialogMessageBox.h>

/*! ui layer handling all widget things
 */
class UILayer : public iLayerWidgets
{

public:
    /*! init members
     */
    UILayer(iWindowPtr window, int32 zIndex);

    /*! nothing to do
     */
    ~UILayer() = default;

private:
    /*! the main dialog
     */
    MainDialog *_mainDialog = nullptr;

    /*! the splash dialog
    */
    SplashDialog* _splashDialog = nullptr;

    /*! entities outliner
     */
    Outliner *_outliner = nullptr;

    /*! settings dialog
    */
    Settings *_settings = nullptr;

    /*! voxel terrain editor dialog
     */
    VoxelTerrainEditor *_voxelTerrainEditor = nullptr;

    /*! the asset browser
     */
    AssetBrowser *_assetBrowser = nullptr;

    /*! the materials panel
     */
    MaterialsPanel *_materialsPanel = nullptr;

    /*! view port dialog
     */
    Viewport *_viewport = nullptr;

    /*! the properties dialog or editor
     */
    PropertiesEditor *_propertiesDialog = nullptr;

    /*! file open/close dialog
     */
    iDialogFileSelect _fileDialog;

    /*! dialog asking what to do with unsaved changes
     */
    iDialogMessageBox _unsavedChangesDialog;

    /*! what to do once unsaved changes are saved or discarded
     */
    enum class PendingAction
    {
        None,
        CloseProject,
        Quit,
        LoadProject,
        CreateProject
    };

    /*! pending action waiting for the unsaved changes dialog
     */
    PendingAction _pendingAction = PendingAction::None;

    /*! path of the project to load or create once unsaved changes are handled
     */
    iaString _pendingPath;

    /*! mode of the project to load once unsaved changes are handled
     */
    iProject::iMode _pendingMode = iProject::iMode::Edit;

    /*! true once quitting was approved, so the exit request is not asked again
     */
    bool _quitApproved = false;

    /*! last title shown in the window
     */
    iaString _windowTitle;

    /*! asks Save / Discard / Cancel if the project has unsaved changes

    \param action the action to perform afterwards
    \returns true if the action has to wait for the dialog
    */
    bool askUnsavedChanges(PendingAction action);

    /*! performs the pending action
     */
    void performPendingAction();

    /*! handles the answer of the unsaved changes dialog

    \param dialog the dialog
    */
    void onUnsavedChangesDialogClosed(iDialogPtr dialog);

    /*! called before loading a project replaces a loaded project with unsaved changes

    \param path the project to load
    \param mode the mode to load it in
    \returns true, the load is taken over until the user decided
    */
    bool onLoadProjectRequest(const iaString &path, iProject::iMode mode);

    /*! called before the application exits

    \returns false if quitting has to wait for the unsaved changes dialog
    */
    bool onExitRequest();

    /*! updates the window title to show the project and unsaved changes
     */
    void updateWindowTitle();

    /*! called every frame
     */
    void onUpdate() override;

    /*! opens the create project dialog
     */
    void onCreateProject();

    /*! opens the load project dialog
     */
    void onLoadProject();

    /*! saves the current project
     */
    void onSaveProject();

    /*! closes the current project
     */
    void onCloseProject();

    /*! opens settings dialog
    */
    void onOpenSettings();

    /*! shows or hides the materials panel
     */
    void onToggleMaterials();

    /*! updates the view menu to match the visibility of the materials panel
     */
    void onSyncMaterials();

    /*! handles closing the create project dialog

    \param dialog the calling widget
    */
    void onCreateProjectDialogClosed(iDialogPtr dialog);

    /*! handles closing the load project dialog

    \param dialog the calling widget
    */
    void onLoadProjectDialogClosed(iDialogPtr dialog);

    /*! \returns the dockable panels whose layout is saved and restored
     */
    std::vector<iDialogPtr> getLayoutPanels() const;

    /*! \returns the file the layout is saved to, empty if it can't be determined
     */
    iaString getLayoutFilename() const;

    /*! restores the layout saved when Mica was closed last time

    \returns true if a saved layout was restored, false if the default layout stays
    */
    bool restoreLayout();

    /*! saves the current layout so it is restored on the next launch
     */
    void saveLayout();

    /*! init ui
     */
    void onInit() override;

    /*! clear resources
     */
    void onDeinit() override;

    /*! called on any other event
     */
    void onEvent(iEvent &event) override;

    /*! called when key was pressed

    \param event the event to handle
    \returns true if event was consumed
    */
    bool onKeyDown(iEventKeyDown &event);
};

#endif // MICA_UILAYER_H
