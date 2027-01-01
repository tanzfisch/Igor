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

#ifndef IGOR_AUDIO_LISTENER_COMPONENT_H
#define IGOR_AUDIO_LISTENER_COMPONENT_H

#include <igor/entities/iEntity.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    /*! positional 3D audio listener component
     */
    class IGOR_API iAudioListenerComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iAudioListenerComponent() = default;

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

        /*! sets whether this listener is active

        \param active true to make this listener active
        */
        void setActiveListener(bool active = true);

        /*! \returns true if this listener is active
         */
        bool isActiveListener() const;

        /*! updates listener position, orientation and velocity from world matrix

        \param worldMatrix the entity world transform matrix
        */
        void updateTransform(const iaMatrixd &worldMatrix);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! active listener flag
         */
        bool _activeListener = false;

        /*! last known world matrix
         */
        iaMatrixd _lastWorldMatrix;

        /*! true after first transform update
         */
        bool _hasLastMatrix = false;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! audio listener component pointer definition
     */
    typedef iAudioListenerComponent *iAudioListenerComponentPtr;
}

#endif // IGOR_AUDIO_LISTENER_COMPONENT_H
