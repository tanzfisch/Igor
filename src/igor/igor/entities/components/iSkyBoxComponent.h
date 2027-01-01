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

#ifndef IGOR_SKYBOX_COMPONENT_H
#define IGOR_SKYBOX_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/resources/texture/iTexture.h>
#include <igor/renderer/environment/iSkyBox.h>

#include <memory>

namespace igor
{
    /*! sky box component rendering a camera-centered textured sky cube
     */
    class IGOR_API iSkyBoxComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iSkyBoxComponent() = default;

        /*! ctor with texture and box size

        \param texture skybox texture
        \param boxSize skybox half-extent / scale
        */
        iSkyBoxComponent(iTexturePtr texture, float64 boxSize = 100.0);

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

        /*! sets the skybox texture

        \param texture the texture to use
        */
        void setTexture(iTexturePtr texture);

        /*! \returns the skybox texture
         */
        iTexturePtr getTexture() const;

        /*! sets the skybox size

        \param boxSize the skybox size
        */
        void setBoxSize(float64 boxSize);

        /*! \returns the skybox size
         */
        float64 getBoxSize() const;

        /*! renders the skybox
         */
        void render();

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! skybox texture
         */
        iTexturePtr _texture;

        /*! skybox size
         */
        float64 _boxSize = 100.0;

        /*! underlying skybox renderer
         */
        std::unique_ptr<iSkyBox> _skyBox;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! skybox component pointer definition
     */
    typedef iSkyBoxComponent *iSkyBoxComponentPtr;
}

#endif // IGOR_SKYBOX_COMPONENT_H
