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

#ifndef IGOR_EXAMPLE_CHARACTER_CONTROLLER_H
#define IGOR_EXAMPLE_CHARACTER_CONTROLLER_H

#include <ExampleBase.h>
#include "CharacterController.h"

/*! character controller example
 */
class ExampleCharacterController : public ExampleBase
{
public:
    /*! init

    \param window the given window
    */
    ExampleCharacterController(iWindowPtr window);

    /*! does nothing
     */
    ~ExampleCharacterController() = default;

private:
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();
    CharacterController *_characterController = nullptr;
    iPhysicsMaterialID _terrainMaterialID = 0;
    iPhysicsMaterialID _entityMaterialID = 0;

    void onInit() override;
    void onDeinit() override;
    void onEvent(iEvent &event) override;
    bool onKeyDown(iEventKeyDown &event);
    bool onKeyUp(iEventKeyUp &event);
};

#endif // IGOR_EXAMPLE_CHARACTER_CONTROLLER_H
