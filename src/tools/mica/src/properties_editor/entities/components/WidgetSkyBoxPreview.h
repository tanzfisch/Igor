//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \_/__/                     ) )     ((
//                                           (_(       \)
//    (c) Copyright 2012-2026 by Martin A. Loga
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

#ifndef MICA_WIDGET_SKYBOX_PREVIEW_H
#define MICA_WIDGET_SKYBOX_PREVIEW_H

#include <igor/ui/widgets/iWidgetPicture.h>
#include <igor/renderer/environment/iSkyBox.h>

#include <memory>

using namespace iaux;
using namespace igor;

/*! previews a sky box texture from inside the sky box cube

dragging with the left mouse button turns the camera
*/
class WidgetSkyBoxPreview : public iWidgetPicture
{
public:
    /*! initializes the preview

    \param parent the optional parent widget
    */
    WidgetSkyBoxPreview(const iWidgetPtr parent = nullptr);

    /*! clean up
     */
    virtual ~WidgetSkyBoxPreview() = default;

    /*! sets the texture to preview

    \param texture the sky box texture or nullptr to clear the preview
    */
    void setSkyBoxTexture(iTexturePtr texture);

    /*! sets the camera orientation

    \param yaw horizontal angle in radians, positive turns to the right
    \param pitch vertical angle in radians, positive looks up; clamped to just below the poles
    */
    void setOrientation(float64 yaw, float64 pitch);

    /*! \returns horizontal camera angle in radians
     */
    float64 getYaw() const;

    /*! \returns vertical camera angle in radians
     */
    float64 getPitch() const;

private:
    /*! texture to preview
     */
    iTexturePtr _skyBoxTexture;

    /*! sky box renderer, created on first draw
     */
    std::unique_ptr<iSkyBox> _skyBox;

    /*! texture holding the rendered preview
     */
    iTexturePtr _previewTexture;

    /*! horizontal camera angle in radians
     */
    float64 _yaw = 0.0;

    /*! vertical camera angle in radians
     */
    float64 _pitch = 0.0;

    /*! true if the preview needs to be rendered again
     */
    bool _dirty = true;

    /*! true while dragging the preview
     */
    bool _dragging = false;

    /*! true if the mouse reported the left button as pressed when dragging started
     */
    bool _trackMouseButton = false;

    /*! last mouse position while dragging
     */
    iaVector2f _lastDragPos;

    /*! renders the preview into a texture
     */
    void renderPreview();

    /*! draws the widget
     */
    void draw() override;

    /*! starts dragging

    \param event the mouse event
    \returns true if the event was consumed
    */
    bool onMouseKeyDown(const iEventMouseKeyDown &event) override;

    /*! ends dragging

    \param event the mouse event
    \returns true if the event was consumed
    */
    bool onMouseKeyUp(const iEventMouseKeyUp &event) override;

    /*! turns the camera while dragging

    \param event the mouse event
    */
    void onMouseMove(const iEventMouseMove &event) override;
};

#endif // MICA_WIDGET_SKYBOX_PREVIEW_H
