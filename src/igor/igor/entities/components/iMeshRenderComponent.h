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

#ifndef IGOR_MESH_RENDER_COMPONENT_H
#define IGOR_MESH_RENDER_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/material/iMaterial.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
    struct iMeshReference
    {
        iMeshReference(iMeshPtr mesh, iMaterialPtr material, const iaMatrixd &offset)
            : _mesh(mesh), _material(material), _offset(offset)
        {
        }

        /*! the mesh to render
         */
        iMeshPtr _mesh;

        /*! the material to render with
         */
        iMaterialPtr _material;

        /*! offset matrix
         */
        iaMatrixd _offset;
    };

    /*! mesh render component
     */
    class iMeshRenderComponent : public iEntityComponent
    {
        friend class iPrefabIO;

    public:
        /*! default ctor
         */
        iMeshRenderComponent();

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

        /*! adds mesh to render component

        \param mesh the mesh to add
        \param material the material to use
        \param offset the offset matrix to apply
        */
        void addMesh(iMeshPtr mesh, iMaterialPtr material, const iaMatrixd &offset = iaMatrixd());

        /*! clears all mesh references
        */
        void clearMeshes();

        /*! \returns all mesh references
         */
        const std::vector<iMeshReference> &getMeshReferences() const;

        /*! overrides the material on all mesh references

        \param material the material to apply
        */
        void setMaterial(iMaterialPtr material);

        /*! \returns combined local-space bounding box of all meshes including offsets
         */
        iAABoxd getBoundingBox() const;

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

        /*! \returns material overriding the materials of all meshes, or nullptr if the meshes use their original materials
         */
        iMaterialPtr getMaterialOverride() const;

    private:
        /*! list of mesh references
         */
        std::vector<iMeshReference> _meshReferences;

        /*! material overriding the original materials of all meshes
         */
        iMaterialPtr _materialOverride;

        /*! callback for loading component

        \param entity the entity this component relates to
        \param[out] asyncLoad if true try again if unsuccessful
        \returns true when loading was successful
        */
        bool onLoad(iEntityPtr entity, bool &asyncLoad) override;

        /*! callback for unload component
         */
        void onUnLoad(iEntityPtr entity) override;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;

        /*! finds and adds all meshes to component

        (recursive)

        \param node the current node to traverse
        */
        void findAndAddMeshes(iEntityPtr entity, const iaMatrixd &parentMatrix);

        /*! loads the meshes of the referenced model

        \param entity the entity this component relates to
        \param[out] asyncLoad if true try again if unsuccessful
        \returns true if meshes were loaded
        */
        bool loadMeshes(iEntityPtr entity, bool &asyncLoad);
    };

    /*! mesh render component pointer definition
     */
    typedef iMeshRenderComponent *iMeshRenderComponentPtr;
}

#endif // IGOR_MESH_RENDER_COMPONENT_H