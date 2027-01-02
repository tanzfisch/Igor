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

#ifndef IGOR_MODEL_FACTORY_H
#define IGOR_MODEL_FACTORY_H

#include <igor/resources/iFactory.h>
#include <igor/resources/model/iModel.h>

namespace igor
{
    class iModelDataIO;
    class iMesh;

    IGOR_FUNCTION_POINTER(iCreateModelDataIOInstance, iModelDataIO *, ());

    /*! this factory creates model resources
     */
    class IGOR_API iModelFactory : public iFactory
    {
        friend class iResourceManager;

    public:
        /*! init members
         */
        iModelFactory();

        /*! registers generator

        \param identifier format identifier or extension
        \param functionPointer factory function to register
        */
        static void registerModelDataIO(const iaString &identifier, iCreateModelDataIOInstance functionPointer);

        /*! unregisters generator

        \param identifier format identifier or extension
        */
        static void unregisterModelDataIO(const iaString &identifier);

        /*! exports entity hierarchy to file

        \param filename the file to export to
        \param entity the root entity of the hierarchy to export
        \param saveMode the mode to handle external references
        \param formatIdentifier name of type to export with (if not specified the file extension will be used)
        */
        static void exportToFile(const iaString &filename, iEntityPtr entity, iSaveMode saveMode = iSaveMode::KeepExternals, const iaString &formatIdentifier = "");

    private:
        /*! reloads a model and restores the raw data of one of its meshes

        \param mesh the mesh whose raw data is restored
        \param parameters the resolved parameters the model was loaded with
        \param formatIdentifier the identifier of the model loader
        \param meshIndex the index of the mesh within the model
        \param meshCount the number of meshes in the original model
        \returns true if the raw data was restored
        */
        static bool restoreMeshData(iMesh &mesh, const iParameters &parameters, const iaString &formatIdentifier, size_t meshIndex, size_t meshCount);

        /*! figures out what format we are dealing with and creates a loader for it

        \param identifier format identifier
        \returns model data io instance
        */
        static std::unique_ptr<iModelDataIO> getModelDataIO(const iaString &identifier);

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
    };

}; // namespace igor

#endif // IGOR_MODEL_FACTORY_H
