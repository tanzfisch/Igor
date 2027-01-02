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

#ifndef IGOR_WIDGET_MATERIAL_PREVIEW_H
#define IGOR_WIDGET_MATERIAL_PREVIEW_H

#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/resources/material/iMaterial.h>

namespace igor
{

    /*! picture widget that shows a cached lit sphere with a material applied

    the preview is updated automatically when the material, its textures or its shader change
     */
    class IGOR_API iWidgetMaterialPreview : public iWidgetPicture
    {

    public:
        /*! initializes the preview widget

        \param parent optional parent widget
        */
        iWidgetMaterialPreview(const iWidgetPtr parent = nullptr);

        /*! clean up
         */
        virtual ~iWidgetMaterialPreview() = default;

        /*! sets the material to preview

        \param material the material or nullptr to clear the preview
        */
        void setPreviewMaterial(iMaterialPtr material);

        /*! \returns the material being previewed
         */
        const iMaterialPtr &getPreviewMaterial() const;

        /*! sets the material to preview by resource id

        the resource is loaded asynchronously when the preview is drawn

        \param materialID the material resource id or an invalid id to clear the preview
        */
        void setPreviewMaterialID(const iResourceID &materialID);

    private:
        /*! material to preview
         */
        iMaterialPtr _previewMaterial;

        /*! material resource id if the material was set by id
         */
        iResourceID _previewMaterialID;

        /*! true if the material was set by resource id
         */
        bool _previewByID = false;

        /*! true if loading the material by id was requested
         */
        bool _previewRequested = false;

        /*! updates and draws the preview
         */
        void draw() override;
    };

    /*! pointer to a material preview widget
     */
    typedef iWidgetMaterialPreview *iWidgetMaterialPreviewPtr;

}

#endif // IGOR_WIDGET_MATERIAL_PREVIEW_H
