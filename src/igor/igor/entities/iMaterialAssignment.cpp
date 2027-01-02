// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/iMaterialAssignment.h>

#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/resources/iResourceManager.h>

namespace igor
{
    bool iMaterialAssignment::canAssign(iEntityPtr entity)
    {
        if (entity == nullptr)
        {
            return false;
        }

        return entity->getComponent<iMeshRenderComponent>() != nullptr ||
               entity->getComponent<iParticleSystemComponent>() != nullptr ||
               entity->getComponent<iVoxelTerrainComponent>() != nullptr;
    }

    bool iMaterialAssignment::assign(iEntityPtr entity, iMaterialPtr material)
    {
        if (material == nullptr || !canAssign(entity))
        {
            return false;
        }

        if (auto *mesh = entity->getComponent<iMeshRenderComponent>())
        {
            mesh->setMaterial(material);
        }
        if (auto *particles = entity->getComponent<iParticleSystemComponent>())
        {
            particles->setMaterial(material);
        }
        if (auto *terrain = entity->getComponent<iVoxelTerrainComponent>())
        {
            terrain->setMaterial(material);
        }
        return true;
    }

    bool iMaterialAssignment::assign(iEntityPtr entity, const iResourceID &materialID)
    {
        if (!canAssign(entity) || !materialID.isValid())
        {
            return false;
        }

        auto &resources = iResourceManager::getInstance();
        if (resources.getType(materialID) != IGOR_RESOURCE_MATERIAL)
        {
            return false;
        }

        iMaterialPtr material = resources.getResource<iMaterial>(materialID);
        if (material == nullptr)
        {
            material = resources.loadResource<iMaterial>(materialID);
        }
        if (material == nullptr || !material->isValid())
        {
            return false;
        }
        return assign(entity, material);
    }
} // namespace igor
