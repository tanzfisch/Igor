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

#ifndef USERCONTROL_RESOURCE_ICON_H
#define USERCONTROL_RESOURCE_ICON_H

#include <igor/igor.h>

#include <array>
#include <string>
using namespace igor;

/*! an icon that represents a resource

adding information about the resources
*/
class UserControlResourceIcon : public iUserControl
{
public:
    /*! ctor

    \param filename the filename of the resource
    \param referencePath the optional reference path within the resource
    \param parent (optional) parent
    \param engineAsset true if the resource is a read-only built-in engine asset
    */
    UserControlResourceIcon(const iaString &filename, const iaString &referencePath = "", const iWidgetPtr parent = nullptr, bool engineAsset = false);

    /*! \returns resource id
    */
    iResourceID getResourceID() const;

    /*! \returns reference path within the resource

    ie a path to a mesh within a model resource
    */
    const iaString& getReferencePath() const;

    /*! switches this asset between a grid tile and a list row

    \param listView true to show a list row
    */
    void setListView(bool listView);

private:
    /*! true if this asset is shown as a list row
     */
    bool _listView = false;

    /*! displayed filename in UTF-8
     */
    std::string _displayName;

    /*! width used for the last text layout
     */
    float32 _layoutWidth = -1.0f;

    /*! font size used for the last text layout
     */
    float32 _layoutFontSize = -1.0f;

    /*! true if this icon represents a read-only built-in engine asset
     */
    bool _engineAsset = false;

    /*! the file name
     */
    iaString _filename;

    /*! the reference path
    */
    iaString _referencePath;

    /*! picture (thumbnail)
     */
    iWidgetPicturePtr _picture;

    /*! indicator picture if asset is in dictionary
     */
    iWidgetPicturePtr _dictPicture;

    /*! label with filename
     */
    std::array<iWidgetLabelPtr, 3> _labelFilename = {nullptr, nullptr, nullptr};

    /*! lock overlay for read-only engine assets
     */
    iWidgetPicturePtr _lockPicture = nullptr;

    /*! complete type and alias shown in list view
     */
    std::string _details;

    /*! label with type and alias in list view
     */
    iWidgetLabelPtr _labelDetails = nullptr;

    /*! label with reference path
     */
    iWidgetLabelPtr _labelReferencePath;

    /*! the context menu
     */
    iDialogMenu _contextMenu;

    /*! id of resource this icon represents
    */
    iResourceID _resourceID;

    /*! material shown as a preview sphere
     */
    iMaterialPtr _material;

    /*! true once the icon checked whether it represents a material
     */
    bool _materialRequested = false;

    /*! init ui
     */
    void onInitUI();

    /*! update ui values
    */
    void updateUI();

    /*! create menu based on context menu event

    \param source the calling withget
    */
    void OnContextMenu(iWidgetPtr source);

    /*! adds given resource to dictionary

    \param source the source widget of this event
    */
    void onAddDictionary(iWidgetPtr source);

    /*! unregister asset from dictionary

    \param source the source widget of this event
    */
    void onRemoveDictionary(iWidgetPtr source);

    /*! updates the visual dictionary state
    */
    void updateDictionaryState();

    /*! updates the displayed filename lines if the layout changed
     */
    void updateTextLayout();

    /*! updates size based on content
     */
    void calcMinSize() override;

    /*! calculates childrens offsets relative to their parent

    \param[out] offsets vector to be filled with childrens offsets
     */
    void calcChildOffsets(std::vector<iaRectanglef> &offsets) override;

    /*! draws the widget
        */
    void draw() override;

    /*! called when dragged
    */
    void onDrag() override;     

    /*! refresh thumbnail
     */
    void onRefresh() override;

};

#endif // USERCONTROL_RESOURCE_ICON_H