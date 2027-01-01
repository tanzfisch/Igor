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

#ifndef IGOR_PARTICLE_SYSTEM_COMPONENT_H
#define IGOR_PARTICLE_SYSTEM_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/simulation/iParticleSystem.h>
#include <igor/resources/material/iMaterial.h>

#include <iaux/system/iaEvent.h>
using namespace iaux;

namespace igor
{
    /*! event triggered when an entity particle system finishes
     */
    IGOR_EVENT_DEFINITION(iEntityParticleSystemFinished, iEntityID);

    /*! 3D particle system component wrapping iParticleSystem
     */
    class IGOR_API iParticleSystemComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iParticleSystemComponent() = default;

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

        /*! clears all particles
         */
        void reset();

        /*! starts or resumes the particle system
         */
        void start();

        /*! stops or pauses the particle system
         */
        void stop();

        /*! \returns true if the particle system is running
         */
        bool isRunning();

        /*! \returns true if the particle system has finished
         */
        bool isFinished() const;

        /*! sets maximum particle count

        \param max maximum number of particles (0 for unlimited)
        */
        void setMaxParticleCount(uint16 max);

        /*! \returns maximum particle count
         */
        uint16 getMaxParticleCount() const;

        /*! sets whether the particle system loops

        \param loop true to loop
        */
        void setLoop(bool loop = true);

        /*! \returns true if looping
         */
        bool isLooped() const;

        /*! sets emitter entity ID

        \param emitterID entity ID of the emitter
        */
        void setEmitter(const iEntityID &emitterID);

        /*! \returns emitter entity ID
         */
        const iEntityID &getEmitter() const;

        /*! sets rendering material for particles

        \param material particle material
        */
        void setMaterial(iMaterialPtr material);

        /*! \returns rendering material
         */
        iMaterialPtr getMaterial() const;

        /*! \returns underlying particle system for full parameter configuration
         */
        iParticleSystem &getParticleSystem();

        /*! \returns underlying particle system (const)
         */
        const iParticleSystem &getParticleSystem() const;

        /*! \returns finished event
         */
        iEntityParticleSystemFinishedEvent &getFinishedEvent();

        /*! \returns current particle bounding box
         */
        const iAABoxd &getBoundingBox() const;

        /*! updates particle simulation with the given emitter

        \param emitter the emitter to spawn from
        */
        void updateSimulation(iParticleEmitter &emitter);

        /*! renders particles using given world matrix

        \param worldMatrix world transformation matrix
        */
        void render(const iaMatrixd &worldMatrix);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! underlying 3D particle system
         */
        iParticleSystem _particleSystem;

        /*! emitter entity ID
         */
        iEntityID _emitterID = iEntityID::getInvalid();

        /*! particle rendering material
         */
        iMaterialPtr _material;

        /*! event triggered when non-looping simulation finishes
         */
        iEntityParticleSystemFinishedEvent _finishedEvent;

        /*! tracks whether finished event was already emitted for current run
         */
        bool _finishedNotified = false;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! particle system component pointer definition
     */
    typedef iParticleSystemComponent *iParticleSystemComponentPtr;
}

#endif // IGOR_PARTICLE_SYSTEM_COMPONENT_H
