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

#ifndef IGOR_MODEL_DATA_IO_OMPF_H
#define IGOR_MODEL_DATA_IO_OMPF_H

#include <igor/resources/model/loader/iModelDataIO.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/mesh/iMesh.h>

#include <iaux/data/iaString.h>
using namespace iaux;

#include <unordered_map>
#include <vector>

namespace OMPF
{
    class OMPF;
    class ompfTransformChunk;
    class ompfExternalReferenceChunk;
    class ompfMeshChunk;
    class ompfEmitterChunk;
    class ompfMaterialReferenceChunk;
    class ompfBaseChunk;
    class ompfParticleSystemChunk;
} // namespace OMPF

namespace igor
{
    class iTransformComponent;
    class iMeshRenderComponent;
    class iMeshReferenceComponent;
    class iParticleEmitterComponent;
    class iParticleSystemComponent;

    /*! entity-based OMPF model loader and exporter

    Uses ompf library to load and save ompf models as entity hierarchies
    */
    class iModelDataIOOMPF : public iModelDataIO
    {
    public:
        /*! init members
         */
        iModelDataIOOMPF();

        /*! clean up
         */
        virtual ~iModelDataIOOMPF();

        /*! creates instance of this class

        \returns new instance
        */
        static iModelDataIO *createInstance();

        /*! loads OMPF file into a new entity scene

        \param parameters key value pairs determining what to load
        \returns entity scene id containing imported entities or invalid id on failure
        */
        iEntitySceneID importData(const iParameters &parameters) override;

        /*! saves entity and underlying hierarchy to an OMPF file

        \param parameters export parameters
        */
        void exportData(const iParameters &parameters) override;

    private:
        /*! the ompf serializer instance
         */
        OMPF::OMPF *_ompf = nullptr;

        /*! mode to use while exporting model data
         */
        iSaveMode _saveMode = iSaveMode::KeepExternals;

        /*! file name in use while exporting
         */
        iaString _filename;

        /*! maps chunk material id to material resource id
         */
        std::unordered_map<uint32, iMaterialID> _materialMapping;

        /*! maps ompf chunk id to imported or exported entity
         */
        std::unordered_map<uint32, iEntityPtr> _chunkToEntity;

        /*! maps entity id to ompf chunk id
         */
        std::unordered_map<iEntityID, uint32> _entityToChunk;

        /*! map of reference materials in use during export
         */
        std::unordered_map<iMaterialID, OMPF::ompfMaterialReferenceChunk *> _materialReferencesInUse;

        /*! additional input parameters
         */
        iParameters _parameters;

        /*! creates materials based on ompf material reference chunks
         */
        void createMaterials();

        /*! creates material from a material reference chunk

        \param materialReferenceChunk the chunk to load material from
        */
        void createMaterial(OMPF::ompfMaterialReferenceChunk *materialReferenceChunk);

        /*! recursively builds entity hierarchy from ompf chunks

        \param scene destination entity scene
        \param parent parent entity or nullptr for root
        \param currentChunk current ompf chunk
        \returns created entity
        */
        iEntityPtr createEntityTree(iEntityScenePtr scene, iEntityPtr parent, OMPF::ompfBaseChunk *currentChunk);

        /*! populates mesh render component on entity from mesh chunk

        \param entity destination entity
        \param chunk source mesh chunk
        */
        void populateMeshEntity(iEntityPtr entity, OMPF::ompfBaseChunk *chunk);

        /*! populates particle system component on entity from particle system chunk

        \param entity destination entity
        \param chunk source particle system chunk
        */
        void populateParticleSystemEntity(iEntityPtr entity, OMPF::ompfBaseChunk *chunk);

        /*! links entity cross-references after import (e.g. particle system to emitter)

        \param currentChunk current ompf chunk
        */
        void linkEntities(OMPF::ompfBaseChunk *currentChunk);

        /*! recursively exports entity hierarchy into ompf chunks

        \param entity current entity to export
        \param parentChunk parent ompf chunk
        */
        void exportEntityTree(iEntityPtr entity, OMPF::ompfBaseChunk *parentChunk);

        /*! links chunk cross-references after export (e.g. particle system to emitter)

        \param currentChunk current ompf chunk
        */
        void linkChunks(OMPF::ompfBaseChunk *currentChunk);

        /*! creates transform chunk from transform component

        \param component source transform component
        \returns created transform chunk
        */
        OMPF::ompfTransformChunk *createTransformChunk(iTransformComponent *component);

        /*! creates external reference chunk from mesh reference component

        \param component source mesh reference component
        \returns created external reference chunk
        */
        OMPF::ompfExternalReferenceChunk *createExternalReferenceChunk(iMeshReferenceComponent *component);

        /*! creates mesh chunk from mesh and material

        \param mesh source mesh
        \param material source material
        \returns created mesh chunk or nullptr if mesh has no raw data
        */
        OMPF::ompfMeshChunk *createMeshChunk(const iMeshPtr &mesh, const iMaterialPtr &material);

        /*! creates emitter chunk from particle emitter component

        \param component source particle emitter component
        \returns created emitter chunk
        */
        OMPF::ompfEmitterChunk *createEmitterChunk(iParticleEmitterComponent *component);

        /*! creates particle system chunk from particle system component

        \param component source particle system component
        \returns created particle system chunk
        */
        OMPF::ompfParticleSystemChunk *createParticleSystemChunk(iParticleSystemComponent *component);

        /*! creates material reference chunk

        \param material source material
        \returns created material reference chunk
        */
        OMPF::ompfMaterialReferenceChunk *createMaterialReferenceChunk(iMaterialPtr material);

        /*! \returns material chunk id for given material resource id
         */
        uint32 getMaterialChunkID(const iMaterialID &materialID);

        /*! \returns material resource id for given material chunk id
         */
        iMaterialID getMaterialID(uint32 materialChunkID);

        /*! \returns entity for given chunk id or nullptr
         */
        iEntityPtr getEntityByChunkID(uint32 chunkID);

        /*! \returns chunk id for given entity id or 0
         */
        uint32 getChunkIDByEntityID(const iEntityID &entityID);

        /*! clears material cache
         */
        void clearMaterials();
    };

} // namespace igor

#endif // IGOR_MODEL_DATA_IO_OMPF_H
