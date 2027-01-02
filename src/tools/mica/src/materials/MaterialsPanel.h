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

#ifndef MICA_MATERIALS_PANEL_H
#define MICA_MATERIALS_PANEL_H

#include "../asset_browser/AssetBrowser.h"
#include <igor/ui/dialogs/iDialogMessageBox.h>

#include <chrono>

IGOR_EVENT_DEFINITION(MaterialDeleted, const iResourceID &)

/*! selectable material entry with a preview thumbnail
 */
class MaterialPanelItem : public iUserControl
{
public:
    /*! creates the material entry

    \param id the material resource
    \param parent the parent list
     */
    MaterialPanelItem(const iResourceID &id, iWidgetPtr parent);

    /*! \returns material resource id
     */
    const iResourceID &getResourceID() const;

private:
    /*! material resource id
     */
    iResourceID _id;

    /*! preview thumbnail
     */
    iWidgetMaterialPreview *_preview = nullptr;

    /*! true while the left mouse button is pressed on this entry and a drag has not started yet
     */
    bool _dragPressed = false;

    /*! position where the left mouse button was pressed
     */
    iaVector2f _dragPressPosition;

    /*! starts dragging the material
     */
    void onDrag() override;

    /*! records a left mouse press on this entry

    \param event mouse button event
    \returns true if the event was consumed
     */
    bool onMouseKeyDown(const iEventMouseKeyDown &event) override;

    /*! starts dragging this entry after it was pressed

    \param event mouse move event
     */
    void onMouseMove(const iEventMouseMove &event) override;

    /*! cancels a pending drag when the mouse button is released

    \param event mouse button event
    \returns true if the event was consumed
     */
    bool onMouseKeyUp(const iEventMouseKeyUp &event) override;

    /*! draws the entry and its selection
     */
    void draw() override;
};

/*! dockable panel listing project materials and built-in igor materials
 */
class MaterialsPanel : public iDialog
{
public:
    /*! creates the panel
     */
    MaterialsPanel();

    /*! unregisters from project events
     */
    ~MaterialsPanel();

    /*! sets the dialog next to which the panel docks

    \param anchor the anchor dialog
     */
    void setDockAnchor(iDialogPtr anchor);

    /*! shows the panel docked next to its anchor or as a floating dialog
     */
    void showPanel();

    /*! closes the panel and removes it from the docking layout
     */
    void close() override;

    /*! \returns resource selection changed event
     */
    ResourceSelectionChangedEvent &getResourceSelectionChangedEvent();

    /*! eturns event emitted after a project material was deleted
     */
    MaterialDeletedEvent &getMaterialDeletedEvent();

    /*! saves the position of the panel relative to its anchor
     */
    void saveLayout();

private:
    /*! material as listed in the resource dictionary
     */
    struct Entry
    {
        /*! resource id
         */
        iResourceID _id;

        /*! resource filename
         */
        iaString _filename;

        /*! true for built-in engine materials
         */
        bool _engine = false;
    };

    /*! dialog next to which the panel docks
     */
    iDialogPtr _dockAnchor = nullptr;

    /*! list of project materials
     */
    iWidgetBoxLayoutPtr _projectList = nullptr;

    /*! list of built-in engine materials
     */
    iWidgetBoxLayoutPtr _engineList = nullptr;

    /*! materials currently shown
     */
    std::vector<Entry> _entries;

    /*! selected material
     */
    iResourceID _selected;

    /*! true once the panel listed materials at least once
     */
    bool _initialized = false;

    /*! true while the panel changes its own selection
     */
    bool _changingSelection = false;

    /*! time of the next check for changed materials
     */
    std::chrono::steady_clock::time_point _nextRefresh;

    /*! resource selection changed event
     */
    ResourceSelectionChangedEvent _resourceSelectionChanged;

    /*! context menu
     */
    iDialogMenu _contextMenu;

    /*! material targeted by the context menu
     */
    iResourceID _contextMaterial;

    /*! material awaiting confirmation of deletion
     */
    iResourceID _deleteMaterial;

    /*! filename of the material awaiting confirmation of deletion
     */
    iaString _deleteFilename;

    /*! project that was open when deletion was requested
     */
    iaString _deleteProject;

    /*! material deleted event
     */
    MaterialDeletedEvent _materialDeleted;

    /*! confirmation dialog for deleting a project material
     */
    iDialogMessageBox _deleteDialog;

    /*! dialog showing errors when deleting a material
     */
    iDialogMessageBox _deleteErrorDialog;

    /*! creates one scrollable section

    \param title the section title
    \param divider true to draw a divider above the section
    \param splitter the splitter the section is added to
    \returns the list containing the section's materials
     */
    iWidgetBoxLayoutPtr createSection(const iaString &title, bool divider, iWidgetSplitterPtr splitter);

    /*! rebuilds the lists if the available materials changed

    \param force true to rebuild even if nothing changed
     */
    void refresh(bool force = false);

    /*! checks periodically for changed materials
     */
    void onUpdate() override;

    /*! shows the selected material

    \param source the list whose selection changed
     */
    void onSelectionChanged(const iWidgetPtr source);

    /*! opens the context menu for creating materials in the materials subfolder of the project

    \param source the widget that opened the menu
     */
    void onContextMenu(iWidgetPtr source);

    /*! asks for confirmation before deleting the material targeted by the context menu

    \param source the menu entry
     */
    void onDeleteMaterial(iWidgetPtr source);

    /*! deletes the target material from disk and unregisters it if the user confirmed

    existing references in scenes, prefabs and scripts are left unchanged

    \param dialog the confirmation dialog
     */
    void onDeleteMaterialClosed(iDialogPtr dialog);

    /*! clears the lists when a project is unloaded
     */
    void onProjectUnloaded();

    /*! docks the panel next to its anchor
     */
    void dock();

    /*! removes the panel from the docking layout
     */
    void undock();
};

#endif // MICA_MATERIALS_PANEL_H
