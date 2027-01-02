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

#ifndef USERCONTROL_COMPONENT_VOXEL_TERRAIN_H
#define USERCONTROL_COMPONENT_VOXEL_TERRAIN_H

#include "UserControlComponent.h"

class UserControlComponentVoxelTerrain : public UserControlComponent
{
public:
    /*! init user control

    \param scene the given scene
    \param entity the given entity
    \param parent the optional parent widget
    */
    UserControlComponentVoxelTerrain(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! does nothing
     */
    virtual ~UserControlComponentVoxelTerrain() = default;

    /*! init ui
     */
    void onInit() override;

    /*! update ui with component data
     */
    void onUpdateUI() override;

    /*! update component with ui data
     */
    void onUpdateComponent() override;

private:
    /*! base shape of the terrain generator
     */
    iWidgetSelectBoxPtr _shapeType = nullptr;

    /*! discovery boundaries in lowest-LOD blocks (X, Y, Z)
     */
    iUserControlVectorPtr _size = nullptr;

    /*! lower discovery boundaries in lowest-LOD blocks (X, Y, Z)
     */
    iUserControlVectorPtr _min = nullptr;

    /*! per-axis discovery distance around the observer in lowest-LOD blocks (X, Y, Z)
     */
    iUserControlVectorPtr _discoveryDistance = nullptr;

    /*! number of LOD levels (2-11)
     */
    iWidgetNumberChooserPtr _lodCount = nullptr;

    /*! clipmap ring radius R in blocks of each LOD
     */
    iWidgetNumberChooserPtr _lodRingRadius = nullptr;

    /*! power of two of one voxel's world size (-30 to 30)
     */
    iWidgetNumberChooserPtr _voxelSizeExponent = nullptr;

    /*! iso level used by contouring cubes (0.0-1.0)
     */
    iWidgetLineTextEditPtr _isoLevel = nullptr;

    /*! if true physics colliders are created for the terrain blocks
     */
    iWidgetCheckBoxPtr _collisionEnabled = nullptr;

    /*! radius around the observer and the collision anchors in finest-detail blocks
     */
    iWidgetNumberChooserPtr _collisionRadius = nullptr;

    /*! opens the voxel terrain editor dialog
     */
    void onEditTerrain(iWidgetPtr source);

    /*! called when any value changes

    \param source the source widget
    */
    void onValueChanged(iWidgetPtr source);

    /*! called when component is supposed to be destroyed

    \param entity the entity to destroy the component from
    */
    void onDestroyComponent(iEntityPtr entity) override;
};

#endif // USERCONTROL_COMPONENT_VOXEL_TERRAIN_H
