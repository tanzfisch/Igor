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

#ifndef USERCONTROL_COMPONENT_H
#define USERCONTROL_COMPONENT_H

#include "../../../MicaDefines.h"

#include <igor/igor.h>
using namespace iaux;
using namespace igor;

class UserControlComponent : public iUserControl
{
public:
    /*! init user control

    \param scene the given scene
    \param entity the given entity
    \param typeName name of component
    \param parent the optional parent widget
    */
    UserControlComponent(const iEntitySceneID &scene, const iEntityID &entity, const iaString &typeName, const iWidgetPtr parent = nullptr);

    /*! does nothing
     */
    virtual ~UserControlComponent() = default;

    /*! init ui
     */
    virtual void onInit();

    /*! update ui with node data
     */
    virtual void onUpdateUI();

    /*! update entity
     */
    virtual void onUpdateComponent();

protected:
    /*! scene id
     */
    iEntitySceneID _sceneID;

    /*! entity id
     */
    iEntityID _entityID;

    /*! name of component type
     */
    iaString _typeName;

    /*! flag to prevent endless update loop
     */
    bool _ignoreUpdate = false;

    /*! main layout
     */
    iWidgetBoxLayoutPtr _layout = nullptr;

    /*! button layout
    */
    iWidgetBoxLayoutPtr _buttonlayout = nullptr;

    /*! remembers whether this component type is collapsed for the current session

    \param source the component's group box
    */
    void onCollapseChanged(iWidgetPtr source);

    /*! delete button was clicked

    \param source the source widget
    */
    void onClickDelete(iWidgetPtr source);

    /*! called when component is supposed to be destroyed

    deriving class decides what type component to destroy

    \param entity the entity to destroy the component from
    */
    virtual void onDestroyComponent(iEntityPtr entity) = 0;
};

#endif // USERCONTROL_COMPONENT_H