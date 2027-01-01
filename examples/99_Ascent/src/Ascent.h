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

#ifndef IGOR_ASCENT_H
#define IGOR_ASCENT_H

#include <ExampleBase.h>

/*! Ascent voxel terrain & physics example
 */
class Ascent : public ExampleBase
{
public:
    /*! initializes the example

    \param window the given window
    */
    Ascent(iWindowPtr window);

    /*! nothing to do
     */
    ~Ascent() = default;

private:
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();
    iEntityID _cameraEntityID = iEntityID::getInvalid();
    iEntityID _terrainEntityID = iEntityID::getInvalid();
    uint64 _terrainMaterialID = 0;

    bool _left = false;
    bool _right = false;
    bool _front = false;
    bool _back = false;
    bool _up = false;
    bool _down = false;

    void onInit() override;
    void onDeinit() override;
    void onUpdate() override;
    void onEvent(iEvent &event) override;
    bool onKeyDown(iEventKeyDown &event);
    bool onKeyUp(iEventKeyUp &event);
};

#endif // IGOR_ASCENT_H
