//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'\__\    )   (    )   (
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

#ifndef IGOR_DOCKING_LAYOUT_STATE_H
#define IGOR_DOCKING_LAYOUT_STATE_H

#include <igor/ui/widgets/iWidgetSplitter.h>
#include <igor/ui/dialogs/iDialog.h>
#include <igor/ui/layouts/iWidgetDockingLayout.h>

#include <vector>

namespace igor
{

    /*! type of a node in a saved docking layout
     */
    enum class iDockingLayoutNodeType
    {
        Splitter,
        Panel
    };

    /*! node of a saved docking layout, either a splitter or a docked panel
     */
    struct IGOR_API iDockingLayoutNode
    {
        /*! type of this node
         */
        iDockingLayoutNodeType _type = iDockingLayoutNodeType::Splitter;

        /*! id of the panel, the title of the dialog, only used for panel nodes
         */
        iaString _panel;

        /*! if true the panel keeps its size, only used for panel nodes
         */
        bool _sticky = false;

        /*! orientation of the splitter, only used for splitter nodes
         */
        iSplitterOrientation _orientation = iSplitterOrientation::Vertical;

        /*! split ratio of the splitter, only used for splitter nodes
         */
        float32 _ratio = 0.5f;

        /*! children of the splitter, only used for splitter nodes
         */
        std::vector<iDockingLayoutNode> _children;
    };

    /*! floating panel of a saved docking layout
     */
    struct IGOR_API iDockingFloatingPanel
    {
        /*! id of the panel, the title of the dialog
         */
        iaString _panel;

        /*! horizontal position of the panel
         */
        int32 _x = 0;

        /*! vertical position of the panel
         */
        int32 _y = 0;

        /*! width of the panel
         */
        int32 _width = 0;

        /*! height of the panel
         */
        int32 _height = 0;
    };

    /*! saved layout of a docking layout and its dockable panels
     */
    struct IGOR_API iDockingLayoutState
    {
        /*! width of the main window, 0 if not saved
         */
        int32 _windowWidth = 0;

        /*! height of the main window, 0 if not saved
         */
        int32 _windowHeight = 0;

        /*! root of the docking tree
         */
        iDockingLayoutNode _root;

        /*! panels that are floating
         */
        std::vector<iDockingFloatingPanel> _floating;

        /*! ids of panels that are closed
         */
        std::vector<iaString> _hidden;
    };

    /*! captures the current layout of a docking layout and the given panels

    Docked panels are stored in the docking tree, panels that are not docked and visible are stored as floating panels
    and panels that are not docked and invisible are stored as hidden panels. The window size is not captured.

    \param dockingLayout the docking layout
    \param panels the dockable panels that belong to the layout
    \returns the captured layout
    */
    IGOR_API iDockingLayoutState captureDockingLayout(iWidgetDockingLayoutPtr dockingLayout, const std::vector<iDialogPtr> &panels);

    /*! applies a saved layout to a docking layout and the given panels

    Does nothing if the layout is not compatible with the given panels.

    \param dockingLayout the docking layout
    \param panels the dockable panels that belong to the layout
    \param state the layout to apply
    \returns true if the layout was applied
    */
    IGOR_API bool applyDockingLayout(iWidgetDockingLayoutPtr dockingLayout, const std::vector<iDialogPtr> &panels, const iDockingLayoutState &state);

    /*! checks if a saved layout contains exactly the given panels, each exactly once

    \param state the layout to check
    \param panels the dockable panels that belong to the layout
    \returns true if the layout is compatible
    */
    IGOR_API bool isDockingLayoutCompatible(const iDockingLayoutState &state, const std::vector<iDialogPtr> &panels);

    /*! serializes a layout as the "last" layout of a layout document

    The document keeps layouts by name under "layouts" so named layout profiles can be added later.

    \param state the layout to serialize
    \returns the serialized document
    */
    IGOR_API iaString serializeDockingLayouts(const iDockingLayoutState &state);

    /*! deserializes the "last" layout of a layout document

    \param text the serialized document
    \param[out] state the deserialized layout, unchanged if the document is invalid
    \returns false if the document is malformed or does not contain a valid "last" layout
    */
    IGOR_API bool deserializeDockingLayouts(const iaString &text, iDockingLayoutState &state);

    /*! loads the "last" layout from a layout file

    \param filename the layout file
    \param[out] state the loaded layout, unchanged if the file is missing or invalid
    \returns false if the file is missing or invalid
    */
    IGOR_API bool loadDockingLayouts(const iaString &filename, iDockingLayoutState &state);

    /*! saves a layout as the "last" layout of a layout file

    \param filename the layout file
    \param state the layout to save
    \returns true if the file was written
    */
    IGOR_API bool saveDockingLayouts(const iaString &filename, const iDockingLayoutState &state);

} // namespace igor

#endif // IGOR_DOCKING_LAYOUT_STATE_H
