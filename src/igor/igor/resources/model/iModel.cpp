// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/resources/model/iModel.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/components/iMeshRenderComponent.h>

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{
    iModel::iModel(const iParameters &parameters)
        : iResource(parameters)
    {
    }

    iModel::~iModel()
    {
    }

    void iModel::setSceneID(const iEntitySceneID &sceneID)
    {
        con_assert(sceneID.isValid(), "invalid scene id");
        con_assert(!_sceneID.isValid(), "can't override data");

        if (sceneID.isValid() && !_sceneID.isValid())
        {
            _sceneID = sceneID;
        }
    }

    iEntitySceneID iModel::getSceneID() const
    {
        return _sceneID;
    }

    iEntityScenePtr iModel::getScene() const
    {
        if (!_sceneID.isValid())
        {
            return nullptr;
        }

        return iEntitySystemModule::getInstance().getScene(_sceneID);
    }

    iEntityPtr iModel::getRootEntity() const
    {
        iEntityScenePtr scene = getScene();
        if (scene == nullptr)
        {
            return nullptr;
        }

        iEntityPtr sceneRoot = scene->getRootEntity();
        if (sceneRoot == nullptr)
        {
            return nullptr;
        }

        const auto &children = sceneRoot->getChildren();
        if (children.size() == 1)
        {
            return children[0];
        }

        return sceneRoot;
    }

    void iModel::collectMeshPaths(iEntityPtr entity, const iaString &parentPath, std::vector<iaString> &meshPaths)
    {
        if (entity == nullptr)
        {
            return;
        }

        iaString path = parentPath;
        if (!path.isEmpty())
        {
            path += "/";
        }
        path += entity->getName();

        if (entity->getComponent<iMeshRenderComponent>() != nullptr)
        {
            meshPaths.push_back(path);
        }

        for (const auto child : entity->getChildren())
        {
            collectMeshPaths(child, path, meshPaths);
        }
    }

    void iModel::findMeshPaths(std::vector<iaString> &meshPaths) const
    {
        iEntityPtr root = getRootEntity();
        if (root == nullptr)
        {
            return;
        }

        collectMeshPaths(root, "", meshPaths);
    }

} // namespace igor
