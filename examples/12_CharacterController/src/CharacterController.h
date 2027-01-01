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

#ifndef IGOR_CHARACTER_CONTROLLER_H
#define IGOR_CHARACTER_CONTROLLER_H

#include <igor/igor.h>
using namespace igor;

/*! character controller
 */
class CharacterController
{
public:
    /*! character state
     */
    enum class State
    {
        Air,
        Jumped,
        Floor
    };

    /*! init character controller

    \param scene entity scene
    \param materialID physics material of character body
    \param matrix initial position/orientation of character
    */
    CharacterController(iEntityScenePtr scene, int64 materialID, const iaMatrixd &matrix);

    /*! cleanup
     */
    virtual ~CharacterController();

    /*! sets a force to be applied next tick

    \param force the force to apply
    */
    void setForce(const iaVector3d &force);

    /*! \returns the force to be applied next tick
     */
    iaVector3d getForce() const;

    /*! \returns root entity of character
     */
    iEntityPtr getRootEntity() const;

    /*! \returns heading entity of character
     */
    iEntityPtr getHeadingEntity() const;

    /*! \returns pitch entity of character
     */
    iEntityPtr getPitchEntity() const;

    /*! \returns head entity of character
     */
    iEntityPtr getHeadEntity() const;

    /*! \returns current state of character
     */
    State getState() const;

private:
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();
    iEntityID _rootEntityID = iEntityID::getInvalid();
    iEntityID _headingEntityID = iEntityID::getInvalid();
    iEntityID _pitchEntityID = iEntityID::getInvalid();
    iEntityID _headEntityID = iEntityID::getInvalid();
    uint64 _bodyID = iPhysicsBody::INVALID_PHYSICSBODY_ID;
    iPhysicsCollision *_collisionCast = nullptr;
    iaVector3d _force;
    State _state = State::Air;
    float64 _mass = 80.0;
    float64 _characterRadius = 0.4;
    float64 _characterHeight = 1.8;
    float64 _stepHeight = 0.3;
    float64 _headHeight = 1.6;

    void onApplyForceAndTorque(iPhysicsBody *body, float64 timestep);
    void onSubmitConstraints(iPhysicsJoint *joint, float64 timestep);
};

#endif // IGOR_CHARACTER_CONTROLLER_H
