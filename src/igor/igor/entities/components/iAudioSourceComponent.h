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

#ifndef IGOR_AUDIO_SOURCE_COMPONENT_H
#define IGOR_AUDIO_SOURCE_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/resources/sound/iSound.h>
#include <igor/audio/iAudio.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    /*! positional 3D audio source component
     */
    class IGOR_API iAudioSourceComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iAudioSourceComponent() = default;

        /*! dtor
         */
        ~iAudioSourceComponent() override;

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

        /*! sets the sound resource played by this source

        \param sound the sound to bind
        */
        void setSound(iSoundPtr sound);

        /*! \returns the currently bound sound
         */
        iSoundPtr getSound() const;

        /*! starts sound playback
         */
        void play();

        /*! stops sound playback
         */
        void stop();

        /*! sets audio source pitch

        \param pitch the pitch multiplier
        */
        void setPitch(float32 pitch);

        /*! \returns audio source pitch
         */
        float32 getPitch() const;

        /*! sets audio source gain

        \param gain the volume gain
        */
        void setGain(float32 gain);

        /*! \returns audio source gain
         */
        float32 getGain() const;

        /*! sets audio source loop mode

        \param loop if true playback loops
        */
        void setLoop(bool loop);

        /*! \returns true if loop mode is enabled
         */
        bool isLooped() const;

        /*! updates source position and velocity from world matrix

        \param worldMatrix the entity world transform matrix
        */
        void updateTransform(const iaMatrixd &worldMatrix);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! internal audio source handle
         */
        iAudioSource _source;

        /*! true once OpenAL source handle is allocated
         */
        bool _sourceCreated = false;

        /*! bound sound resource
         */
        iSoundPtr _sound;

        /*! pitch value
         */
        float32 _pitch = 1.0f;

        /*! gain value
         */
        float32 _gain = 1.0f;

        /*! loop mode flag
         */
        bool _loop = false;

        /*! last known world position for velocity calculation
         */
        iaVector3d _lastPosition;

        /*! true after first transform update
         */
        bool _hasLastPosition = false;

        /*! ensures OpenAL source exists and has current properties applied
         */
        void ensureSource();

        /*! callback on activation
         */
        void onActivate(iEntityPtr entity) override;

        /*! callback on deactivation
         */
        void onDeactivate(iEntityPtr entity) override;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! audio source component pointer definition
     */
    typedef iAudioSourceComponent *iAudioSourceComponentPtr;
}

#endif // IGOR_AUDIO_SOURCE_COMPONENT_H
