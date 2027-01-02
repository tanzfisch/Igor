// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iMeshRenderComponent.h>

#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/resources/iResourceManager.h>

#include <stack>

namespace igor
{

    iMeshRenderComponent::iMeshRenderComponent()
    {
    }

    iEntityComponentPtr iMeshRenderComponent::createInstance()
    {
        return new iMeshRenderComponent();
    }

    const iaString& iMeshRenderComponent::getTypeName()
    {
        static const iaString name("igor_mesh_render_component");
        return name;
    }    

    const iaString& iMeshRenderComponent::getDisplayName()
    {
        static const iaString name("Mesh Renderer");
        return name;
    }

    const iaString& iMeshRenderComponent::getCategory()
    {
        static const iaString category("Rendering");
        return category;
    }

    iEntityComponentPtr iMeshRenderComponent::getCopy()
    {
        iMeshRenderComponent *component = new iMeshRenderComponent();
        component->_meshReferences = _meshReferences;
        component->_materialOverride = _materialOverride;
        return component;
    }

    void iMeshRenderComponent::addMesh(iMeshPtr mesh, iMaterialPtr material, const iaMatrixd &offset)
    {
        _meshReferences.emplace_back(mesh, material, offset);
        increaseVersion();
    }

    void iMeshRenderComponent::clearMeshes()
    {
        _meshReferences.clear();
        increaseVersion();
    }

    void iMeshRenderComponent::onUnLoad(iEntityPtr entity)
    {
        _meshReferences.clear();
        increaseVersion();
    }

    void iMeshRenderComponent::findAndAddMeshes(iEntityPtr entity, const iaMatrixd &parentMatrix)
    {
        if (entity == nullptr)
        {
            return;
        }

        iaMatrixd worldMatrix = parentMatrix;
        if (auto *transform = entity->getComponent<iTransformComponent>())
        {
            worldMatrix *= transform->getTransform().getMatrix();
        }

        if (auto *meshComp = entity->getComponent<iMeshRenderComponent>())
        {
            for (const auto &ref : meshComp->getMeshReferences())
            {
                iaMatrixd offset = worldMatrix;
                offset *= ref._offset;
                _meshReferences.emplace_back(ref._mesh, ref._material, offset);
            }
        }

        for (const auto child : entity->getChildren())
        {
            findAndAddMeshes(child, worldMatrix);
        }

        increaseVersion();
    }

    bool iMeshRenderComponent::loadMeshes(iEntityPtr entity, bool &asyncLoad)
    {
        asyncLoad = false; // stop trying

        if (!_meshReferences.empty())
        {
            return true;
        }

        auto reference = entity->getComponent<iMeshReferenceComponent>();
        if (reference == nullptr ||
            reference->getModel() == nullptr)
        {
            con_err("no model reference");
            return false;
        }

        if (!reference->getModel()->isValid())
        {
            asyncLoad = true; // keep trying
            return false;
        }

        auto model = reference->getModel();
        iEntityPtr root = model->getRootEntity();
        if (root == nullptr)
        {
            return false;
        }

        const auto &meshPaths = reference->getMeshPaths();
        if (meshPaths.empty())
        {
            findAndAddMeshes(root, iaMatrixd());
        }
        else
        {
            for (const auto &meshPath : meshPaths)
            {
                std::vector<iaString> tokens;
                meshPath.split('/', tokens);

                if (tokens.empty())
                {
                    con_err("invalid mesh path "" << meshPath << """);
                    continue;
                }

                if (root->getName() != tokens[0])
                {
                    continue;
                }

                iEntityPtr current = root;
                iaMatrixd worldMatrix;
                if (auto *rootTransform = current->getComponent<iTransformComponent>())
                {
                    worldMatrix *= rootTransform->getTransform().getMatrix();
                }

                bool fail = false;
                for (size_t i = 1; i < tokens.size(); ++i)
                {
                    iEntityPtr next = nullptr;
                    for (const auto child : current->getChildren())
                    {
                        if (child->getName() == tokens[i])
                        {
                            next = child;
                            break;
                        }
                    }

                    if (next == nullptr)
                    {
                        fail = true;
                        break;
                    }

                    current = next;
                    if (auto *transform = current->getComponent<iTransformComponent>())
                    {
                        worldMatrix *= transform->getTransform().getMatrix();
                    }
                }

                auto *meshComp = (!fail && current != nullptr) ? current->getComponent<iMeshRenderComponent>() : nullptr;
                if (meshComp == nullptr)
                {
                    continue;
                }

                for (const auto &ref : meshComp->getMeshReferences())
                {
                    iaMatrixd offset = worldMatrix;
                    offset *= ref._offset;
                    _meshReferences.emplace_back(ref._mesh, ref._material, offset);
                }
            }
        }

        return !_meshReferences.empty();
    }

    const std::vector<iMeshReference> &iMeshRenderComponent::getMeshReferences() const
    {
        return _meshReferences;
    }

    bool iMeshRenderComponent::onLoad(iEntityPtr entity, bool &asyncLoad)
    {
        const bool loaded = loadMeshes(entity, asyncLoad);
        if (_materialOverride != nullptr)
        {
            for (auto &reference : _meshReferences)
            {
                reference._material = _materialOverride;
            }
        }
        return loaded;
    }

    void iMeshRenderComponent::setMaterial(iMaterialPtr material)
    {
        _materialOverride = material;
        for (auto &reference : _meshReferences)
        {
            reference._material = material;
        }
        increaseVersion();
    }

    iMaterialPtr iMeshRenderComponent::getMaterialOverride() const
    {
        return _materialOverride;
    }

    iAABoxd iMeshRenderComponent::getBoundingBox() const
    {
        iAABoxd result;
        bool hasAny = false;

        for (const auto &reference : _meshReferences)
        {
            if (reference._mesh == nullptr)
            {
                continue;
            }

            const iAABoxd &meshBox = reference._mesh->getBoundingBox();
            iaVector3d corners[8];
            const iaVector3d &c = meshBox._center;
            const iaVector3d &h = meshBox._halfWidths;

            corners[0] = reference._offset * iaVector3d(c._x - h._x, c._y - h._y, c._z - h._z);
            corners[1] = reference._offset * iaVector3d(c._x + h._x, c._y - h._y, c._z - h._z);
            corners[2] = reference._offset * iaVector3d(c._x - h._x, c._y + h._y, c._z - h._z);
            corners[3] = reference._offset * iaVector3d(c._x + h._x, c._y + h._y, c._z - h._z);
            corners[4] = reference._offset * iaVector3d(c._x - h._x, c._y - h._y, c._z + h._z);
            corners[5] = reference._offset * iaVector3d(c._x + h._x, c._y - h._y, c._z + h._z);
            corners[6] = reference._offset * iaVector3d(c._x - h._x, c._y + h._y, c._z + h._z);
            corners[7] = reference._offset * iaVector3d(c._x + h._x, c._y + h._y, c._z + h._z);

            iaVector3d minPt = corners[0];
            iaVector3d maxPt = corners[0];
            for (int i = 1; i < 8; ++i)
            {
                minPt._x = std::min(minPt._x, corners[i]._x);
                minPt._y = std::min(minPt._y, corners[i]._y);
                minPt._z = std::min(minPt._z, corners[i]._z);
                maxPt._x = std::max(maxPt._x, corners[i]._x);
                maxPt._y = std::max(maxPt._y, corners[i]._y);
                maxPt._z = std::max(maxPt._z, corners[i]._z);
            }

            if (!hasAny)
            {
                result._center = (minPt + maxPt) * 0.5;
                result._halfWidths = (maxPt - minPt) * 0.5;
                hasAny = true;
            }
            else
            {
                const iaVector3d curMin = result._center - result._halfWidths;
                const iaVector3d curMax = result._center + result._halfWidths;
                const iaVector3d mergedMin(std::min(curMin._x, minPt._x), std::min(curMin._y, minPt._y), std::min(curMin._z, minPt._z));
                const iaVector3d mergedMax(std::max(curMax._x, maxPt._x), std::max(curMax._y, maxPt._y), std::max(curMax._z, maxPt._z));
                result._center = (mergedMin + mergedMax) * 0.5;
                result._halfWidths = (mergedMax - mergedMin) * 0.5;
            }
        }

        return result;
    }

    std::vector<iaString> iMeshRenderComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        if(_meshReferences.empty())
        {
            result.push_back(iaString("no references"));
        }
        else
        {
            for(const auto &ref : _meshReferences)
            {
                result.push_back(iaString("Mat: ") + ref._material->getID().toString() + " Tri:" + iaString::toString(ref._mesh->getTrianglesCount()));
            }
        }

        return result;
    }         
}