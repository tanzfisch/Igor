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

#ifndef ASSET_BROWSER_H
#define ASSET_BROWSER_H

#include <igor/igor.h>

#include "AssetBrowserFolderDialog.h"
using namespace igor;

IGOR_EVENT_DEFINITION(ResourceSelectionChanged, const iResourceID &);

/*! the asset browser
 */
class AssetBrowser : public iDialog
{
    friend class iWidgetManager;

public:
    /*! init UI
     */
    AssetBrowser();

    /*! does nothing
     */
    ~AssetBrowser();

    /*! sets project

    \param project the project to use
    */
    void setProjectFolder(const iaString &projectFolder);

    /*! \returns current project
     */
    const iaString &getProjectPath() const;

    /*! refreshes the asset browser after a project resource was deleted

    \param resourceID the deleted resource
     */
    void onResourceDeleted(const iResourceID &resourceID);

    /*! \returns resource selection changed event
     */
    ResourceSelectionChangedEvent &getResourceSelectionChangedEvent();

private:
    /*! tree view
     */
    iUserControlTreeViewPtr _treeView = nullptr;

    /*! separate tree view for built-in engine assets
     */
    iUserControlTreeViewPtr _engineTreeView = nullptr;

    /*! engine tree view data
     */
    std::unique_ptr<iItemData> _engineItemData;

    /*! true if the grid shows content of the engine tree
     */
    bool _showingEngineAssets = false;

    /*! grid view
     */
    iWidgetFixedGridLayoutPtr _gridView = nullptr;

    /*! button to toggle content mode
     */
    iWidgetButtonPtr _showFilesButton = nullptr;

    /*! button to show assets as a grid
     */
    iWidgetButtonPtr _gridViewButton = nullptr;

    /*! button to show assets as a list
     */
    iWidgetButtonPtr _listViewButton = nullptr;

    /*! true if assets are shown as a list
     */
    bool _listView = false;

    /*! true if the content contains model mesh references
     */
    bool _hasReferencePaths = false;

    /*! tree view data
     */
    std::unique_ptr<iItemData> _itemData;

    /*! the current project folder
     */
    iaString _projectFolder;

    /*! resource selection changed event
     */
    ResourceSelectionChangedEvent _resourceSelectionChanged;

    /*! what data to show in the asset browser
     */
    enum class ContentMode
    {
        Files,
        Assets
    };

    /*! what data to show
     */
    ContentMode _contentMode = ContentMode::Assets;

    /*! the context menu
     */
    iDialogMenu _contextMenu;

    /*! dialog for creating and renaming project folders
     */
    AssetBrowserFolderDialog _folderDialog;

    /*! confirmation dialog for deleting a project folder
     */
    iDialogMessageBox _deleteFolderDialog;

    /*! dialog showing folder operation errors
     */
    iDialogMessageBox _folderErrorDialog;

    /*! project folder targeted by the folder context menu
     */
    iaString _folderTarget;

    /*! project that was open when the folder context menu was opened
     */
    iaString _folderProject;

    /*! current selected path
     */
    iaString _currentPath;

    /*! some resources will be displayed in the file tree. these when selected will be represented by this variable
    */
    iResourceID _currentFocussedResource;

    /*! init UI
     */
    void initUI();

    /*! refresh grid view in an interval

    \param time the current time
    */
    void onRefreshGridView();

    /*! called when filesystem has changed
    */
    void onUpdateFilesystem();

    /*! recursive update of folder structure data

    \param dir the current directory
    \param item the item to store information to
    \param engineAssets true if the engine data folder is updated
    */
    void update(const iaPath &dir, iItemPtr item, bool engineAssets = false);

    /*! update engine tree view data
     */
    void onUpdateEngineFilesystem();

    /*! update appearance of content mode button
     */
    void updateContentModeButton();

    /*! handles toggle content mode (assets/all files)

    \param source the source widget of this event
    */
    void onClickShowAssetsButton(iWidgetPtr source);

    /*! switches to grid view

    \param source the source widget of this event
     */
    void onClickGridView(iWidgetPtr source);

    /*! switches to list view

    \param source the source widget of this event
     */
    void onClickListView(iWidgetPtr source);

    /*! changes the asset view and retains the current selection

    \param listView true to show assets as a list
     */
    void setListView(bool listView);

    /*! applies the current view to the layout and buttons
     */
    void updateViewLayout();

    /*! handles click in tree view

    \param source the source widget of this event
    */
    void onClickTreeView(const iWidgetPtr source);

    /*! updates grid view for given selected relative path
    */
    void onUpdateGridView();

    /*! triggered by selection changed event on grid

    \param source the source widget of this event
    */
    void onSelectionChangedGrid(const iWidgetPtr source);

    /*! triggered by selection changed event on tree

    \param source the source widget of this event
    */
   void onSelectionChangedTree(const iWidgetPtr source);

    /*! opens the context menu of a folder in the project tree

    \param source the clicked tree widget
     */
    void onContextMenuProjectTree(const iWidgetPtr source);

    /*! \returns true if the folder context menu target still belongs to the current editable project
     */
    bool isFolderTargetEditable() const;

    /*! opens the dialog to create a subfolder

    \param source the source widget
     */
    void onCreateFolder(iWidgetPtr source);

    /*! opens the dialog to rename the target folder

    \param source the source widget
     */
    void onRenameFolder(iWidgetPtr source);

    /*! opens the confirmation dialog to delete the target folder

    \param source the source widget
     */
    void onDeleteFolder(iWidgetPtr source);

    /*! deletes the target folder if the user confirmed

    \param dialog the confirmation dialog
     */
    void onDeleteFolderClosed(iDialogPtr dialog);

    /*! kinds of project folder operations
     */
    enum class FolderOperation
    {
        Create,
        Rename,
        Delete
    };

    /*! refreshes the project tree after a folder operation and selects the resulting folder

    \param operation the performed operation
    \param folder the folder that was the target of the operation
    \param result the resulting folder, or the parent after deletion
     */
    void refreshAfterFolderOperation(FolderOperation operation, const iaString &folder, const iaString &result);

    /*! handle context menu event

    \param source the source widget of this event
    */
    void OnContextMenu(iWidgetPtr source);

    /*! called when resource was loaded

    \param resourceID the id of the resource that was loaded
    */
    void onResourceLoaded(iResourceID resourceID);

    /*! handles incoming generic event

    \param event the event
    */
    bool onEvent(const iEvent &event) override;

    /*! called when project was loaded
     */
    void onProjectLoaded(const iaString &projectfile);

    /*! called when project was unloaded
     */
    void onProjectUnloaded();

    /*! called when project was unloaded
     */
    void onProjectReloaded();    
};

#endif // ASSET_BROWSER_H