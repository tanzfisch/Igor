// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/renderer/iRenderEngine.h>

#include <igor/renderer/iRenderer.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/resources/iResourceManager.h>

#include <iaux/data/iaConvert.h>

namespace igor
{
    void iRenderEngine::addMesh(iEntityPtr meshEntity)
    {
        con_assert(meshEntity != nullptr, "zero pointer");

        auto transformComponent = meshEntity->getComponent<iTransformComponent>();
        auto meshRenderComponent = meshEntity->getComponent<iMeshRenderComponent>();
        con_assert(meshRenderComponent != nullptr && transformComponent != nullptr, "missing components");

        const auto &meshReferences = meshRenderComponent->getMeshReferences();

        for (const auto &reference : meshReferences)
        {
            const auto mesh = reference._mesh;
            const auto material = reference._material;

            iShaderPtr shader = material->getShader();
            if (shader == nullptr ||
                !shader->isValid())
            {
                continue;
            }

            auto iterMaterialGroup = std::find_if(_materialGroups.begin(), _materialGroups.end(),
                                                  [&shader](const iMaterialGroup &materialGroup)
                                                  { return materialGroup._shader == shader; });

            iMaterialGroup *materialGroup;

            if (iterMaterialGroup == _materialGroups.end())
            {
                iMaterialGroup group;
                group._shader = shader;
                _materialGroups.push_back(group);
                materialGroup = &_materialGroups.back();
            }
            else
            {
                materialGroup = &(*iterMaterialGroup);
            }

            if (shader->getRenderState(iRenderState::Instanced) == iRenderStateValue::Off)
            {
                iaMatrixd matrix = transformComponent->getWorldMatrix();
                matrix *= reference._offset;
                materialGroup->_regular.emplace_back(mesh, matrix, material);
            }
            else
            {
                iaMatrixd src = transformComponent->getWorldMatrix();
                src *= reference._offset;
                iaMatrixf matrix;
                iaConvert::convert(src, matrix);

                if (materialGroup->_instancing[mesh]._buffer == nullptr)
                {
                    materialGroup->_instancing[mesh]._buffer = iInstancingBuffer::create(std::vector<iBufferLayoutEntry>{{iShaderDataType::Matrix4x4}});
                    materialGroup->_instancing[mesh]._material = material;
                }
                materialGroup->_instancing[mesh]._buffer->addInstance(sizeof(iaMatrixf), matrix.getData());
            }
        }
    }

    void iRenderEngine::renderMaterialGroups()
    {
        std::sort(_materialGroups.begin(), _materialGroups.end(), [](const iMaterialGroup a, const iMaterialGroup b) -> bool
                  { return a._shader->getOrder() < b._shader->getOrder(); });

        for (const auto &materialGroup : _materialGroups)
        {
            if (materialGroup._shader->needsSceneCopy() && !iRenderer::getInstance().hasValidSceneCopy())
            {
                iRenderer::getInstance().captureSceneCopy();
            }

            iRenderer::getInstance().setShader(materialGroup._shader);

            if (materialGroup._shader->getRenderState(iRenderState::Instanced) == iRenderStateValue::On)
            {
                for (const auto &pair : materialGroup._instancing)
                {
                    const iMeshPtr mesh = pair.first;
                    const iInstancingBufferPtr instancingBuffer = pair.second._buffer;
                    const iMaterialPtr material = pair.second._material;

                    iRenderer::getInstance().drawMeshInstanced(mesh, instancingBuffer, material);
                }
            }
            else
            {
                for (const auto &regular : materialGroup._regular)
                {
                    iRenderer::getInstance().setModelMatrix(regular._matrix);
                    iRenderer::getInstance().drawMesh(regular._mesh, regular._material);
                }
            }
        }
    }

    void iRenderEngine::renderBoundingBoxes()
    {
        iaMatrixf srcMatrix;
        iaMatrixd dstMatrix;

        for (const auto &materialGroup : _materialGroups)
        {
            for (const auto &regular : materialGroup._regular)
            {
                iRenderer::getInstance().setModelMatrix(regular._matrix);
                const iAABoxd &bbox = regular._mesh->getBoundingBox();
                iRenderer::getInstance().drawBox(bbox, iaColor4f(1.0, 1.0, 1.0, 0.5));
            }

            for (const auto &pair : materialGroup._instancing)
            {
                const iMeshPtr mesh = pair.first;
                const iInstancingBufferPtr instancingBuffer = pair.second._buffer;

                for (int i = 0; i < instancingBuffer->getInstanceCount(); ++i)
                {
                    instancingBuffer->getInstance(i, sizeof(iaMatrixf), (void *)&srcMatrix);
                    iaConvert::convert(srcMatrix, dstMatrix);
                    iRenderer::getInstance().setModelMatrix(dstMatrix);

                    const iAABoxd &bbox = mesh->getBoundingBox();
                    iRenderer::getInstance().drawBox(bbox, iaColor4f(1.0, 1.0, 1.0, 0.5));
                }
            }
        }
    }

    void iRenderEngine::render()
    {
        renderMaterialGroups();

        if (_showBoundingBoxes)
        {
            renderBoundingBoxes();
        }

        // reset buffers ... TODO check how slow this is
        for (auto &materialGroup : _materialGroups)
        {
            materialGroup._regular.clear();
            for (const auto &pair : materialGroup._instancing)
            {
                pair.second._buffer->clear();
            }
        }
    }

    const iFrustumd &iRenderEngine::getFrustum() const
    {
        return _frustum;
    }

    void iRenderEngine::setFrustum(const iFrustumd &frustum)
    {
        _frustum = frustum;
    }

    void iRenderEngine::setFrustum(const iaMatrixd &matrix)
    {
        _frustum.set(matrix);
    }

    void iRenderEngine::setBoundingBoxVisible(bool boundingBox)
    {
        _showBoundingBoxes = boundingBox;
    }

    bool iRenderEngine::isBoundingBoxVisible() const
    {
        return _showBoundingBoxes;
    }

    void iRenderEngine::setSkyBoxVisible(bool skyBox)
    {
        _showSkyBoxes = skyBox;
    }

    bool iRenderEngine::isSkyBoxVisible() const
    {
        return _showSkyBoxes;
    }

    void iRenderEngine::setOctreeVisible(bool octree)
    {
        _showOctree = octree;
    }

    bool iRenderEngine::isOctreeVisible() const
    {
        return _showOctree;
    }

    void iRenderEngine::setPhysicsCollidersVisible(bool colliders)
    {
        _showPhysicsColliders = colliders;
    }

    bool iRenderEngine::isPhysicsCollidersVisible() const
    {
        return _showPhysicsColliders;
    }

    void iRenderEngine::renderOctree(const iOctreed &octree)
    {
        if (!_showOctree || octree.getRoot() == nullptr)
        {
            return;
        }

        iaMatrixd identity;
        iRenderer::getInstance().setModelMatrix(identity);
        renderOctreeNode(octree.getRoot());
    }

    void iRenderEngine::renderOctreeNode(const std::shared_ptr<iOctreed::iOctreeNode> &node)
    {
        if (node == nullptr)
        {
            return;
        }

        const iaVector3d halfWidths(node->_cube._halfEdgeLength, node->_cube._halfEdgeLength, node->_cube._halfEdgeLength);
        const iAABoxd box(node->_cube._center, halfWidths);
        const iaColor4f color = node->_objects.empty() ? iaColor4f(0.3f, 0.6f, 1.0f, 0.25f) : iaColor4f(0.2f, 1.0f, 0.4f, 0.5f);
        iRenderer::getInstance().drawBox(box, color);

        for (int i = 0; i < 8; ++i)
        {
            if (node->_children[i] != nullptr)
            {
                renderOctreeNode(node->_children[i]);
            }
        }
    }

} // namespace igor