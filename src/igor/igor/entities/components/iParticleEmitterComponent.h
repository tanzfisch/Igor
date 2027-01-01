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

#ifndef IGOR_PARTICLE_EMITTER_COMPONENT_H
#define IGOR_PARTICLE_EMITTER_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/simulation/iParticleEmitter.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    /*! 3D particle emitter component wrapping iParticleEmitter
     */
    class IGOR_API iParticleEmitterComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iParticleEmitterComponent() = default;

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

        /*! sets the type of the emitter

        \param emitterType emitter shape type
        */
        void setEmitterType(iEmitterType emitterType);

        /*! \returns the type of the emitter
         */
        iEmitterType getEmitterType() const;

        /*! sets the size of the emitter

        \param size emitter size (radius or half edge length depending on type)
        */
        void setSize(float32 size);

        /*! \returns the size of the emitter
         */
        float32 getSize() const;

        /*! adds a triangle to a mesh emitter

        \param triangle triangle to add
        */
        void addTriangle(const iEmitterTriangle &triangle);

        /*! clears all mesh emitter triangles
         */
        void clearTriangles();

        /*! updates emitter world matrix

        \param worldMatrix world transformation matrix
        */
        void setWorldMatrix(const iaMatrixd &worldMatrix);

        /*! \returns current emitter world matrix
         */
        const iaMatrixd &getWorldMatrix() const;

        /*! \returns underlying particle emitter
         */
        iParticleEmitter &getParticleEmitter();

        /*! \returns underlying particle emitter (const)
         */
        const iParticleEmitter &getParticleEmitter() const;

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! underlying particle emitter
         */
        iParticleEmitter _emitter;

        /*! current world matrix
         */
        iaMatrixd _worldMatrix;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! particle emitter component pointer definition
     */
    typedef iParticleEmitterComponent *iParticleEmitterComponentPtr;
}

#endif // IGOR_PARTICLE_EMITTER_COMPONENT_H
