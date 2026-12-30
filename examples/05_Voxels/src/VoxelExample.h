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

#ifndef IGOR_VOXELEXAMPLE_H
#define IGOR_VOXELEXAMPLE_H

#include <ExampleBase.h>

/*! the voxel terrain example
 */
class VoxelExample : public ExampleBase
{

public:
    /*! init

    \param window the given window
    */
    VoxelExample(iWindowPtr window);

    /*! does nothing
     */
    ~VoxelExample() = default;

private:
    /*! entity scene
     */
    iEntityScenePtr _entityScene = nullptr;

    /*! heading of camera
     */
    iEntityID _cameraHeading = iEntityID::getInvalid();

    /*! pitch of camera
     */
    iEntityID _cameraPitch = iEntityID::getInvalid();

    /*! camera entity
     */
    iEntityID _camera = iEntityID::getInvalid();

    /*! voxel terrain entity
     */
    iEntityID _terrain = iEntityID::getInvalid();

    /*! voxel mesh material
     */
    iMaterialPtr _voxelMaterial;

    /*! shared prop mesh
     */
    iMeshPtr _propMesh;

    /*! shared prop material
     */
    iMaterialPtr _propMaterial;

    /*! perlin noise generator
     */
    iPerlinNoise _perlinNoise;

    /*! random number generator
     */
    iaRandomNumberGenerator _rand;

    /*! camera yaw in radians
     */
    float64 _cameraYaw = 0.0;

    /*! camera pitch in radians
     */
    float64 _cameraPitchAngle = -0.35;

    /*! time of the last camera update
     */
    iaTime _lastUpdateTime;

    float64 _voxelSize;

    /*! movement keys held state
     */
    bool _moveForward = false;
    bool _moveBackward = false;
    bool _moveLeft = false;
    bool _moveRight = false;
    bool _moveDown = false;
    bool _moveUp = false;
    bool _leftShift = false;
    bool _rightShift = false;

    /*! stores the state of a camera movement key

    \param key the key code
    \param pressed true if the key is pressed, false if released
    \returns true if the key is a camera movement key
     */
    bool setCameraKey(iKeyCode key, bool pressed);

    /*! initialize scene
     */
    void initScene();

    /*! voxel generation callback (runs on worker threads)

    \param voxelBlockInfo block info and target voxel data
    */
    void onGenerateVoxelData(iVoxelBlockInfo *voxelBlockInfo);

    /*! props placement callback (runs on main thread when a LOD 0 block is ready)

    \param propsInfo block bounds and entity references
    */
    void onPlaceProps(iVoxelBlockPropsInfo propsInfo);

    /*! regenerates terrain with a new Perlin noise seed
     */
    void regenerateTerrain();

    /*! applies a sphere or box edit in front of the camera

    \param sphere true to carve a sphere, false to add a box
    */
    void modifyTerrainInFrontOfCamera(bool sphere);

    /*! initialize everything
     */
    void onInit() override;

    /*! deinitialize everything
     */
    void onDeinit() override;

    /*! moves the camera every frame
     */
    void onUpdate() override;

    /*! called on any other event

    \param event the event to handle
    */
    void onEvent(iEvent &event) override;

    /*! called when key was pressed

    \param event the event to handle
    */
    bool onKeyDown(iEventKeyDown &event);

    /*! called when key was released

    \param event the event to handle
    */
    bool onKeyUp(iEventKeyUp &event);

    /*! handles mouse key down event

    \param event the mouse key down event
    \returns true if consumed
    */
    bool onMouseKeyDownEvent(iEventMouseKeyDown &event);

    /*! handles mouse key up event

    \param event the mouse key up event
    \returns true if consumed
    */
    bool onMouseKeyUpEvent(iEventMouseKeyUp &event);

    /*! handles mouse move event

    \param event the mouse move event
    \returns true if consumed
    */
    bool onMouseMoveEvent(iEventMouseMove &event);

    /*! \returns help screen string
     */
    iaString getHelpString() override;
};

#endif // IGOR_VOXELEXAMPLE_H
