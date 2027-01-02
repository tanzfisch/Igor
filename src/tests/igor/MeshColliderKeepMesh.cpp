// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/igor.h>
using namespace igor;

#include <igor/physics/iPhysicsCollisionConfig.h>
#include <igor/resources/config/iConfig.h>

#include <iaux/test/iaTest.h>
using namespace iaux;

#include <cstring>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include <vector>

namespace
{
    const std::string keepMeshOBJ =
        "o first\n"
        "v -1.0 0.0 -1.0\n"
        "v -1.0 0.0 1.0\n"
        "v 1.0 0.0 1.0\n"
        "f 1 2 3\n"
        "o second\n"
        "v 2.0 0.0 -1.0\n"
        "v 2.0 0.0 1.0\n"
        "v 3.0 0.0 1.0\n"
        "f 4 5 6\n";

    void collectKeepMeshMeshes(iEntityPtr entity, std::vector<iMeshPtr> &meshes)
    {
        if (entity == nullptr)
        {
            return;
        }
        auto *render = entity->getComponent<iMeshRenderComponent>();
        if (render != nullptr)
        {
            for (const auto &ref : render->getMeshReferences())
            {
                meshes.push_back(ref._mesh);
            }
        }
        for (auto child : entity->getChildren())
        {
            collectKeepMeshMeshes(child, meshes);
        }
    }

    std::vector<uint8> keepMeshBytes(iMeshPtr mesh)
    {
        std::vector<uint8> result;
        if (mesh->hasRawData())
        {
            void *indexData = nullptr;
            void *vertexData = nullptr;
            uint32 indexSize = 0;
            uint32 vertexSize = 0;
            mesh->getRawData(indexData, indexSize, vertexData, vertexSize);
            result.insert(result.end(), static_cast<uint8 *>(indexData), static_cast<uint8 *>(indexData) + indexSize);
            result.insert(result.end(), static_cast<uint8 *>(vertexData), static_cast<uint8 *>(vertexData) + vertexSize);
        }
        return result;
    }

    struct iKeepMeshTest
    {
        bool _createdConfig = false;
        bool _createdTimer = false;
        bool _createdRenderer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;
        bool _createdPhysics = false;
        std::filesystem::path _directory;
        std::vector<iModelPtr> _models;

        iKeepMeshTest()
        {
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
                _createdConfig = true;
            }
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
                _createdTimer = true;
            }
            if (!iRenderer::isInstantiated())
            {
                iRenderer::createInstance();
                _createdRenderer = true;
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
                _createdResourceManager = true;
            }
            if (!iPhysics::isInstantiated())
            {
                iPhysics::createInstance();
                _createdPhysics = true;
            }
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }

            _directory = std::filesystem::temp_directory_path() / ("igor_keep_mesh_test_" + std::to_string(getpid()));
            std::filesystem::create_directories(_directory);
            std::ofstream out(_directory / "model.obj");
            out << keepMeshOBJ;
        }

        ~iKeepMeshTest()
        {
            _models.clear();
            std::filesystem::remove_all(_directory);
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdPhysics)
            {
                iPhysics::destroyInstance();
            }
            if (_createdResourceManager)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdRenderer)
            {
                iRenderer::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
            if (_createdConfig)
            {
                iConfig::destroyInstance();
            }
        }

        std::vector<iMeshPtr> load(const std::string &filename, bool joinVertices = true)
        {
            iParameters params({{IGOR_RESOURCE_PARAM_SOURCE, iaString((_directory / filename).string().c_str())},
                                {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                                {IGOR_RESOURCE_PARAM_JOIN_VERTICES, joinVertices},
                                {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});
            iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(params);
            std::vector<iMeshPtr> meshes;
            if (model != nullptr)
            {
                _models.push_back(model);
                collectKeepMeshMeshes(model->getRootEntity(), meshes);
            }
            return meshes;
        }

        void exportOMPF()
        {
            auto meshes = load("model.obj");
            if (!meshes.empty())
            {
                iModelFactory::exportToFile(iaString((_directory / "model.ompf").string().c_str()), _models.back()->getRootEntity(), iSaveMode::EmbedExternals, "ompf");
            }
        }

        bool createCollision(iMeshPtr mesh)
        {
            auto &physics = iPhysics::getInstance();
            auto *config = physics.createCollisionConfig();
            config->addMesh(mesh, 0, iaMatrixd());
            config->finalize(physics.getDefaultWorldID());
            const uint64 id = config->getID();
            const bool created = config->getCollisionID() != iPhysicsCollision::INVALID_PHYSICSCOLLISION_ID;
            physics.releaseCollisionConfig(id);
            return created;
        }
    };
}

IAUX_TEST(MeshColliderKeepMeshTests, DefaultModelLoadDropsDataWithoutCollider)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    for (auto mesh : meshes)
    {
        IAUX_EXPECT_TRUE(mesh->hasRawData());
        mesh->getVertexArray();
        IAUX_EXPECT_FALSE(mesh->hasRawData());
        IAUX_EXPECT_FALSE(mesh->isKeepingRawData());
    }
}

IAUX_TEST(MeshColliderKeepMeshTests, ColliderBeforeUploadKeepsMeshData)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.size() != 2)
    {
        return;
    }

    const auto original = keepMeshBytes(meshes[0]);
    IAUX_EXPECT_TRUE(test.createCollision(meshes[0]));
    meshes[0]->getVertexArray();
    meshes[1]->getVertexArray();

    IAUX_EXPECT_TRUE(meshes[0]->isKeepingRawData());
    IAUX_EXPECT_TRUE(meshes[0]->hasRawData());
    IAUX_EXPECT_TRUE(keepMeshBytes(meshes[0]) == original);
    IAUX_EXPECT_FALSE(meshes[1]->hasRawData());
}

IAUX_TEST(MeshColliderKeepMeshTests, ColliderAfterUploadRestoresOBJData)
{
    iKeepMeshTest test;
    for (bool joinVertices : {true, false})
    {
        auto meshes = test.load("model.obj", joinVertices);
        IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
        if (meshes.size() != 2)
        {
            return;
        }

        const auto original = keepMeshBytes(meshes[1]);
        meshes[0]->getVertexArray();
        meshes[1]->getVertexArray();
        IAUX_EXPECT_FALSE(meshes[1]->hasRawData());

        IAUX_EXPECT_TRUE(test.createCollision(meshes[1]));
        IAUX_EXPECT_TRUE(meshes[1]->hasRawData());
        IAUX_EXPECT_TRUE(meshes[1]->isKeepingRawData());
        IAUX_EXPECT_TRUE(keepMeshBytes(meshes[1]) == original);
        IAUX_EXPECT_FALSE(meshes[0]->hasRawData());
        IAUX_EXPECT_TRUE(test.createCollision(meshes[1]));
    }
}

IAUX_TEST(MeshColliderKeepMeshTests, ColliderAfterUploadRestoresOMPFData)
{
    iKeepMeshTest test;
    test.exportOMPF();
    auto meshes = test.load("model.ompf");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.size() != 2)
    {
        return;
    }

    const auto original = keepMeshBytes(meshes[0]);
    meshes[0]->getVertexArray();
    IAUX_EXPECT_FALSE(meshes[0]->hasRawData());

    IAUX_EXPECT_TRUE(test.createCollision(meshes[0]));
    IAUX_EXPECT_TRUE(meshes[0]->hasRawData());
    IAUX_EXPECT_TRUE(keepMeshBytes(meshes[0]) == original);
}

IAUX_TEST(MeshColliderKeepMeshTests, PhysicsBodyComponentKeepsAndRestoresMeshData)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.size() != 2)
    {
        return;
    }
    meshes[1]->getVertexArray();

    {
        iPhysicsBodyComponent body;
        body.addMesh(meshes[0]);
        body.addMesh(meshes[1]);
        meshes[0]->getVertexArray();
        IAUX_EXPECT_TRUE(meshes[0]->hasRawData());
        IAUX_EXPECT_TRUE(meshes[1]->hasRawData());
        if (meshes[0]->hasRawData() && meshes[1]->hasRawData())
        {
            body.finalizeCollision(false);
        }
    }

}

IAUX_TEST(MeshColliderKeepMeshTests, DirectMeshCollisionKeepsMeshData)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.size() != 2)
    {
        return;
    }

    auto &physics = iPhysics::getInstance();
    iPhysicsCollision *first = physics.createMesh(meshes[0], 0, iaMatrixd());
    IAUX_EXPECT_TRUE(first != nullptr);
    if (first != nullptr)
    {
        physics.destroyCollision(first);
    }
    meshes[0]->getVertexArray();
    IAUX_EXPECT_TRUE(meshes[0]->hasRawData());

    meshes[1]->getVertexArray();
    IAUX_EXPECT_TRUE(test.createCollision(meshes[1]));
}

IAUX_TEST(MeshColliderKeepMeshTests, MissingSourceFailsWithoutCreatingCollision)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.empty())
    {
        return;
    }
    meshes[0]->getVertexArray();
    std::filesystem::remove(test._directory / "model.obj");

    const iaLogLevel previousLogLevel = iaConsole::getInstance().getLogLevel();
    iaConsole::getInstance().setLogLevel(iaLogLevel::Fatal);
    const bool created = test.createCollision(meshes[0]);
    iaConsole::getInstance().setLogLevel(previousLogLevel);

    IAUX_EXPECT_FALSE(created);
    IAUX_EXPECT_FALSE(meshes[0]->hasRawData());
}

IAUX_TEST(MeshColliderKeepMeshDirectRestoreTests, DirectMeshCollisionRestoresMeshData)
{
    iKeepMeshTest test;
    auto meshes = test.load("model.obj");
    IAUX_EXPECT_EQUAL(meshes.size(), static_cast<size_t>(2));
    if (meshes.empty())
    {
        return;
    }

    const auto original = keepMeshBytes(meshes[0]);
    meshes[0]->getVertexArray();
    auto &physics = iPhysics::getInstance();
    iPhysicsCollision *collision = physics.createMesh(meshes[0], 0, iaMatrixd());
    IAUX_EXPECT_TRUE(collision != nullptr);
    if (collision != nullptr)
    {
        physics.destroyCollision(collision);
    }
    IAUX_EXPECT_TRUE(meshes[0]->hasRawData());
    IAUX_EXPECT_TRUE(keepMeshBytes(meshes[0]) == original);
}
