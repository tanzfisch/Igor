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

#ifndef IGOR_CHARACTER_CONTROLLER_COMPONENT_H
#define IGOR_CHARACTER_CONTROLLER_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/physics/iPhysicsQuery.h>

#include <iaux/math/iaVector3.h>
#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    /*! kinematic character controller component

    moves an upright capsule through the scene with collide and slide, using the physics queries of the scene.
    the entity transform is the center of the capsule. the controller is not a physics body itself, so it is
    never pushed by the simulation. it walks on static, dynamic and kinematic bodies, climbs steps up to the
    step height, slides along walls and steep slopes and is carried by moving ground such as kinematic bodies
     */
    class IGOR_API iCharacterControllerComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iCharacterControllerComponent() = default;

        /*! creates instance of this component type
         */
        static iEntityComponentPtr createInstance();

        /*! \returns type name of component
         */
        static const iaString &getTypeName();

        /*! \returns display name of component
         */
        static const iaString &getDisplayName();

        /*! \returns category of component for use in UI
         */
        static const iaString &getCategory();

        /*! sets capsule radius

        \param radius capsule radius in meters, must be greater than zero
        */
        void setRadius(float64 radius);

        /*! \returns capsule radius in meters
         */
        float64 getRadius() const;

        /*! sets capsule height from tip to tip

        \param height capsule height in meters, at least twice the radius
        */
        void setHeight(float64 height);

        /*! \returns capsule height from tip to tip in meters
         */
        float64 getHeight() const;

        /*! sets maximum walkable slope angle

        steeper surfaces are treated as walls and the character slides down them

        \param angle maximum slope angle in radians, clamped to 0 .. pi/2
        */
        void setMaxSlopeAngle(float64 angle);

        /*! \returns maximum walkable slope angle in radians
         */
        float64 getMaxSlopeAngle() const;

        /*! sets maximum height of steps the character climbs automatically

        \param height step height in meters
        */
        void setStepHeight(float64 height);

        /*! \returns step height in meters
         */
        float64 getStepHeight() const;

        /*! sets distance the capsule keeps from surfaces

        \param skinWidth skin width in meters, must be greater than zero
        */
        void setSkinWidth(float64 skinWidth);

        /*! \returns skin width in meters
         */
        float64 getSkinWidth() const;

        /*! moves the character by the given displacement and resolves collisions

        the displacement is the desired movement for this call, including gravity. the character slides along
        walls, climbs steps up to the step height, is blocked by steeper slopes and snaps down to walkable
        ground within the step height when it was grounded before. before moving, the character follows the
        motion of the ground it stood on after the previous call, if that ground moved

        \param displacement desired displacement in world space
        \returns actual displacement of the character in world space
        */
        iaVector3d move(const iaVector3d &displacement);

        /*! \returns true if the character stood on walkable ground after the last move
         */
        bool isGrounded() const;

        /*! \returns unit normal of the ground under the character, up if not grounded
         */
        const iaVector3d &getGroundNormal() const;

        /*! \returns entity of the ground under the character, invalid if not grounded
         */
        const iEntityID &getGroundEntity() const;

        /*! \returns contact point with the ground, zero if not grounded
         */
        const iaVector3d &getGroundPoint() const;

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! capsule radius
         */
        float64 _radius = 0.35;

        /*! capsule height from tip to tip
         */
        float64 _height = 1.8;

        /*! maximum walkable slope angle in radians
         */
        float64 _maxSlopeAngle = M_PI * 0.25;

        /*! step height
         */
        float64 _stepHeight = 0.35;

        /*! skin width
         */
        float64 _skinWidth = 0.02;

        /*! true if grounded after the last move
         */
        bool _grounded = false;

        /*! ground normal
         */
        iaVector3d _groundNormal = iaVector3d(0.0, 1.0, 0.0);

        /*! ground entity
         */
        iEntityID _groundEntity = iEntityID::getInvalid();

        /*! ground contact point
         */
        iaVector3d _groundPoint;

        /*! true if the ground matrix of the last move is valid
         */
        bool _hasGroundMatrix = false;

        /*! world matrix of the ground entity after the last move
         */
        iaMatrixd _groundMatrix;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! character controller component pointer definition
     */
    typedef iCharacterControllerComponent *iCharacterControllerComponentPtr;
}

#endif // IGOR_CHARACTER_CONTROLLER_COMPONENT_H
