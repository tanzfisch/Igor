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

#ifndef IGOR_RENDER_ENGINE_H
#define IGOR_RENDER_ENGINE_H

#include <igor/entities/iEntityScene.h>
#include <igor/data/iFrustum.h>
#include <igor/renderer/buffers/iInstancingBuffer.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/mesh/iMesh.h>

#include <iaux/math/iaMatrix.h>

namespace igor
{

    /*! feeds the renderer with pre filtered data
     */
    class iRenderEngine
    {
    public:
        /*! does nothing
         */
        iRenderEngine() = default;

        /*! does nothing
         */
        virtual ~iRenderEngine() = default;

        /*! add mesh for render queue

        \param mesh entity that contains iTransformComponent and iMeshRenderComponent
        */
        void addMesh(iEntityPtr mesh);

        /*! renders given data

        \param viewport the given viewport to render in
        */
        void render();

        /*! \returns current frustum
         */
        const iFrustumd &getFrustum() const;

        /*! set frustum

        \param frustum the frustum to set
        */
        void setFrustum(const iFrustumd &frustum);

        /*! set frustum by matrix

        \param matrix the matrix for the frustum
        */
        void setFrustum(const iaMatrixd &matrix);

        /*! defines if bounding boxes are shown or not

        \param boundingBox if true bounding boxes are shown
        */
        void setBoundingBoxVisible(bool boundingBox = true);

        /*! \returns true if bounding boxes are shown
         */
        bool isBoundingBoxVisible() const;

        /*! defines if sky boxes are drawn or not

        \param skyBox if true sky boxes are drawn
        */
        void setSkyBoxVisible(bool skyBox = true);

        /*! \returns true if sky boxes are shown
         */
        bool isSkyBoxVisible() const;

        /*! defines if the octree is shown or not

        \param octree if true octree is shown
        */
        void setOctreeVisible(bool octree = true);

        /*! \returns true if octree is shown
         */
        bool isOctreeVisible() const;

        /*! defines if physics colliders are shown or not

        \param colliders if true physics colliders are shown
        */
        void setPhysicsCollidersVisible(bool colliders = true);

        /*! \returns true if physics colliders are shown
         */
        bool isPhysicsCollidersVisible() const;

        /*! renders the given octree

        \param octree the octree to render
        */
        void renderOctree(const iOctreed &octree);

    private: 

        /*! current frustum
         */
        iFrustumd _frustum;

        /*! data for rendering one instancing buffer
         */
        struct iInstaningPackage
        {
            /*! buffer containing the instances
             */
            iInstancingBufferPtr _buffer = nullptr;

            /*! material used to render the instances
             */
            iMaterialPtr _material = nullptr; // TODO needs to be part of the buffer so individual instances can have different colors etc
        };

        /*! data for rendering one mesh
         */
        struct iRegularPackage
        {
            /*! mesh to render
             */
            iMeshPtr _mesh;

            /*! world matrix of the mesh
             */
            iaMatrixd _matrix;

            /*! material used to render the mesh
             */
            iMaterialPtr _material;

            /*! creates a render package

            \param mesh the mesh to render
            \param matrix the world matrix of the mesh
            \param material the material used to render the mesh
             */
            iRegularPackage(iMeshPtr mesh, const iaMatrixd &matrix, iMaterialPtr material)
            : _mesh(mesh), _matrix(matrix), _material(material)
            {

            }
        };

        /*! bringing all nodes using the same material together for more efficient rendering
         */
        struct iMaterialGroup
        {
            /*! the shader used
             */
            iShaderPtr _shader;

            /*! non instanced data
            */
            std::vector<iRegularPackage> _regular;

            /*! optional instancing buffers per mesh that is using the same material
             */
            std::unordered_map<iMeshPtr, iInstaningPackage> _instancing;
        };

        /*! render nodes
         */
        std::vector<iMaterialGroup> _materialGroups;

        /*! flag if bounding boxes are drawn
         */
        bool _showBoundingBoxes = false;

        /*! flag if sky boxes are drawn
         */
        bool _showSkyBoxes = true;

        /*! flag if octree is drawn
         */
        bool _showOctree = false;

        /*! if true physics colliders are shown
         */
        bool _showPhysicsColliders = false;

        /*! recursively draws octree nodes

        \param node the current octree node
        */
        void renderOctreeNode(const std::shared_ptr<iOctreed::iOctreeNode> &node);        

        /*! renders all mesh material groups
         */
        void renderMaterialGroups();

        /*! renders bounding boxes
        */
        void renderBoundingBoxes();
    };
} // namespace igor

#endif // IGOR_RENDER_ENGINE_H