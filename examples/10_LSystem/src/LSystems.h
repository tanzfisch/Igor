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

#ifndef __LSYSTEMS_EXAMPLE__
#define __LSYSTEMS_EXAMPLE__

#include <ExampleBase.h>

/*! the LSystems example class
 */
class LSystems : public ExampleBase
{
public:
    /*! init

    \param window the given window
    */
    LSystems(iWindowPtr window);

    /*! does nothing
     */
    ~LSystems() = default;

private:
    /*! entity scene id
     */
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();

    /*! camera heading entity id
     */
    iEntityID _cameraHeading = iEntityID::getInvalid();

    /*! camera pitch entity id
     */
    iEntityID _cameraPitch = iEntityID::getInvalid();

    /*! camera translation entity id
     */
    iEntityID _cameraTranslation = iEntityID::getInvalid();

    /*! current plant entity id
     */
    iEntityID _plantEntity = iEntityID::getInvalid();

    /*! counter to switch between styles of L-Systems
     */
    uint32 _styleCounter = 0;

    /*! incarnation counter
     */
    uint32 _incarnation = 1;

    /*! the L-System
     */
    iLSystem _lSystem;

    /*! segment length
     */
    float32 _segmentLength = 0.25f;

    /*! angle between bones
     */
    float32 _angle = 0.25f;

    /*! color of trunk
     */
    iaColor3f _trunkColor;

    /*! color of branch
     */
    iaColor3f _branchColor;

    /*! color of bud
     */
    iaColor3f _budColor;

    /*! color of flower
     */
    iaColor3f _flowerColor;

    /*! color of leaf
     */
    iaColor3f _leafColor;

    /*! L-System axiom
     */
    iaString _axiom;

    /*! L-System iterations
     */
    uint32 _iterations = 4;

    /*! shader for plant meshes
     */
    iShaderPtr _shader;

    /*! configures the active L-system style and regenerates the plant
     */
    void generatePlant();

    /*! called on any other event

    \param event the event to handle
    */
    void onEvent(iEvent &event) override;

    /*! called when key was pressed

    \param event the event to handle
    */
    bool onKeyDown(iEventKeyDown &event);

    /*! handles mouse move event

    \param event the mouse move event
    \returns true if consumed
    */
    bool onMouseMoveEvent(iEventMouseMove &event);

    /*! handles mouse wheel event

    \param event the mouse wheel event
    \returns true if consumed
    */
    bool onMouseWheelEvent(iEventMouseWheel &event);

    /*! init example
     */
    void onInit() override;

    /*! deinit example
     */
    void onDeinit() override;

    /*! \returns help screen string
     */
    iaString getHelpString() override;
};

#endif // __LSYSTEMS_EXAMPLE__
