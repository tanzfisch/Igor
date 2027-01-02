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

#ifndef USERCONTROL_COMPONENT_PHYSICS_BODY_H
#define USERCONTROL_COMPONENT_PHYSICS_BODY_H

#include "UserControlComponent.h"

/*! property editor for iPhysicsBodyComponent
 */
class UserControlComponentPhysicsBody : public UserControlComponent
{
public:
    /*! init user control
     */
    UserControlComponentPhysicsBody(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! does nothing
     */
    virtual ~UserControlComponentPhysicsBody() = default;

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
    iWidgetLineTextEditPtr _mass = nullptr;
    iWidgetLineTextEditPtr _materialID = nullptr;
    iWidgetLineTextEditPtr _linearDamping = nullptr;
    iUserControlVectorPtr _angularDamping = nullptr;
    iWidgetCheckBoxPtr _kinematic = nullptr;

    void onValueChanged(iWidgetPtr source);
    void onAddBoxClicked(iWidgetPtr source);
    void onAddSphereClicked(iWidgetPtr source);
    void onDestroyComponent(iEntityPtr entity) override;
};

#endif // USERCONTROL_COMPONENT_PHYSICS_BODY_H
