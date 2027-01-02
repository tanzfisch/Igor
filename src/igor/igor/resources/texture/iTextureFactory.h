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

#ifndef IGOR_TEXTURE_FACTORY_H
#define IGOR_TEXTURE_FACTORY_H

#include <igor/resources/iFactory.h>
#include <igor/resources/texture/iTexture.h>

namespace igor
{

    class iPixmap;

    /*! this factory creates texture resources
     */
    class iTextureFactory : public iFactory
    {
        friend class iResourceManager;

    public:

        /*! loads pixmap from file

        \param filename the file to load
        \returns pixmap
        */
        static iPixmapPtr loadPixmap(const iaString &filename);

        /*! generate a thumbnail for given texture

        \param source the source texture
        \param destination the thumbnail
        \param width the new width
        \param height the new height
        \param keepAspectRatio if true thumbnail will keep aspect ratio
        \returns true if successful 
        */
        static bool createThumbnail(const iaString &source, const iaString &destination, uint32 width, uint32 height, bool keepAspectRatio = true);

        /*! writes pixmap to disc

        \param pixmap the given pixmap data
        \param dst the file destination to write to
        \returns true if successful 
        */
        static bool writePixmap(iPixmapPtr pixmap, const iaString &dst);

        /*! generates a texture from given pixmap

        \param shader the given shader
        \param width width of texture
        \param height height of texture
        \returns generated texture
        */
        static iTexturePtr pixmapToTexture(iPixmapPtr pixmap);

        /*! uploads a pixmap into an existing texture

        the upload is synchronous and replaces the texture's previous content

        \param pixmap the pixmap to load in to the texture
        \param texture the texture resource to upload into
        \returns true if successful
        */
        static bool pixmapToTexture(iPixmapPtr pixmap, iTexturePtr texture);

    private:
        /*! init members
         */
        iTextureFactory();

        /*! \returns resource type specific hash data
         */
        iaString getHashData(const iParameters &parameters) const override;

        /*! creates a resource object

        \param parameters the resource parameters
        \returns loaded or created new resource
        */
        iResourcePtr createResource(const iParameters &parameters) override;

        /*! loads the resource

        \param resource the resource to load
        \returns true if loading the resource was successful
        */
        bool loadResource(iResourcePtr resource) override;

        /*! unloads the resource

        \param resource the resource to unload
        */
        void unloadResource(iResourcePtr resource) override;

        /*! mutex to protect the image lib interface
         */
        static iaMutex _mutexImageLibrary;

        /*! loads texture from given file

        \param filename the given filename
        \param texture the texture resource
        */
        bool loadTexture(const iaString &filename, iTexturePtr texture);

        /*! generates some simple textures

        \param texture the texture resource
        \param parameters parameters to generate a texture
        */
        bool generateTexture(iTexturePtr texture, const iParameters &parameters);

        /*! use pixmap as textures

        \param pixmap the pixmap to load in to the texture
        \param texture the texture resource
        */
    };

}; // namespace igor

#endif // IGOR_TEXTURE_FACTORY_H