// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/igor.h>
using namespace igor;

#include <iaux/test/iaTest.h>
using namespace iaux;

#include <fstream>

namespace
{
    struct iModelTestGuard
    {
        bool _createdTimer = false;
        bool _createdRenderer = false;
        bool _createdResourceManager = false;
        bool _createdEntityModule = false;

        iModelTestGuard()
        {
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
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
                _createdEntityModule = true;
            }
        }

        ~iModelTestGuard()
        {
            if (_createdResourceManager)
            {
                iResourceManager::destroyInstance();
            }
            if (_createdEntityModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdRenderer)
            {
                iRenderer::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }
    };
}

IAUX_TEST(ModelAndOMPF, OBJImportAndMeshPaths)
{
    iModelTestGuard guard;
    const iaString objPath = "/tmp/igor_test_model_import.obj";
    {
        std::ofstream out("/tmp/igor_test_model_import.obj");
        out << "o test_tri\n";
        out << "v 0.0 0.0 0.0\n";
        out << "v 1.0 0.0 0.0\n";
        out << "v 0.0 1.0 0.0\n";
        out << "vn 0.0 0.0 1.0\n";
        out << "f 1//1 2//1 3//1\n";
    }

    iParameters params({{IGOR_RESOURCE_PARAM_SOURCE, objPath},
                        {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                        {IGOR_RESOURCE_PARAM_JOIN_VERTICES, true},
                        {IGOR_RESOURCE_PARAM_GENERATE, true},
                        {IGOR_RESOURCE_PARAM_KEEP_MESH, true},
                        {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});

    {
    iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(params);
    IAUX_EXPECT_TRUE(model != nullptr);
    IAUX_EXPECT_TRUE(model->isValid());
    IAUX_EXPECT_TRUE(model->getSceneID().isValid());

    iEntityPtr root = model->getRootEntity();
    IAUX_EXPECT_TRUE(root != nullptr);
    IAUX_EXPECT_EQUAL(root->getName(), iaString("obj_root"));

    std::vector<iaString> paths;
    model->findMeshPaths(paths);
    IAUX_EXPECT_EQUAL(paths.size(), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(paths[0], iaString("obj_root/test_tri"));
    }
}

IAUX_TEST(ModelAndOMPF, OMPFEntityExportAndImportRoundTrip)
{
    iModelTestGuard guard;
    {
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().createScene("OMPFSourceScene", iEntitySceneID::getInvalid(), false);
    iEntityPtr root = srcScene->createEntity("root_group");

    iEntityPtr xformEnt = srcScene->createEntity("moved_group");
    xformEnt->setParent(root);
    auto *xform = xformEnt->addComponent(new iTransformComponent(iaVector3d(3.0, 4.0, 5.0)));

    iEntityPtr meshEnt = srcScene->createEntity("tri_mesh");
    meshEnt->setParent(xformEnt);
    iMeshBuilder builder;
    builder.setKeepRawData(true);
    uint32 v0 = builder.addVertex(iaVector3f(0.0f, 0.0f, 0.0f));
    uint32 v1 = builder.addVertex(iaVector3f(1.0f, 0.0f, 0.0f));
    uint32 v2 = builder.addVertex(iaVector3f(0.0f, 1.0f, 0.0f));
    builder.setNormal(v0, iaVector3f(0.0f, 0.0f, 1.0f));
    builder.setNormal(v1, iaVector3f(0.0f, 0.0f, 1.0f));
    builder.setNormal(v2, iaVector3f(0.0f, 0.0f, 1.0f));
    builder.addTriangle(v0, v1, v2);
    iMeshPtr mesh = builder.createMesh();
    iMaterialPtr mat = iResourceManager::getInstance().loadResource<iMaterial>("igor_material_default");
    auto *meshComp = meshEnt->addComponent(new iMeshRenderComponent());
    meshComp->addMesh(mesh, mat);

    iEntityPtr emitterEnt = srcScene->createEntity("smoke_emitter");
    emitterEnt->setParent(root);
    auto *emitterComp = emitterEnt->addComponent(new iParticleEmitterComponent());
    emitterComp->setEmitterType(iEmitterType::Sphere);
    emitterComp->setSize(2.5f);

    iEntityPtr psEnt = srcScene->createEntity("smoke_particles");
    psEnt->setParent(root);
    auto *psComp = psEnt->addComponent(new iParticleSystemComponent());
    psComp->setMaxParticleCount(256);
    psComp->setLoop(false);
    psComp->getParticleSystem().setAirDrag(0.85f);
    psComp->getParticleSystem().setPeriodTime(3.0f);
    psComp->setMaterial(mat);
    psComp->setEmitter(emitterEnt->getID());

    const iaString ompfPath = "/tmp/igor_test_entity_roundtrip.ompf";
    iModelFactory::exportToFile(ompfPath, root, iSaveMode::EmbedExternals, "ompf");

    iParameters loadParams({{IGOR_RESOURCE_PARAM_SOURCE, ompfPath},
                            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                            {IGOR_RESOURCE_PARAM_KEEP_MESH, true},
                            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});
    iModelPtr imported = iResourceManager::getInstance().loadResource<iModel>(loadParams);
    IAUX_EXPECT_TRUE(imported != nullptr);
    IAUX_EXPECT_TRUE(imported->isValid());

    iEntityPtr importedRoot = imported->getRootEntity();
    IAUX_EXPECT_TRUE(importedRoot != nullptr);
    IAUX_EXPECT_EQUAL(importedRoot->getName(), iaString("root_group"));

    iEntityPtr importedXform = nullptr;
    iEntityPtr importedEmitter = nullptr;
    iEntityPtr importedPS = nullptr;
    for (auto child : importedRoot->getChildren())
    {
        if (child->getName() == "moved_group")
        {
            importedXform = child;
        }
        else if (child->getName() == "smoke_emitter")
        {
            importedEmitter = child;
        }
        else if (child->getName() == "smoke_particles")
        {
            importedPS = child;
        }
    }

    IAUX_EXPECT_TRUE(importedXform != nullptr);
    IAUX_EXPECT_TRUE(importedEmitter != nullptr);
    IAUX_EXPECT_TRUE(importedPS != nullptr);

    auto *ix = importedXform->getComponent<iTransformComponent>();
    IAUX_EXPECT_TRUE(ix != nullptr);
    IAUX_EXPECT_NEAR(ix->getPosition()._x, 3.0, 1e-5);
    IAUX_EXPECT_NEAR(ix->getPosition()._y, 4.0, 1e-5);
    IAUX_EXPECT_NEAR(ix->getPosition()._z, 5.0, 1e-5);

    IAUX_EXPECT_EQUAL(importedXform->getChildren().size(), static_cast<size_t>(1));
    iEntityPtr importedMesh = importedXform->getChildren()[0];
    IAUX_EXPECT_EQUAL(importedMesh->getName(), iaString("tri_mesh"));
    auto *im = importedMesh->getComponent<iMeshRenderComponent>();
    IAUX_EXPECT_TRUE(im != nullptr);
    IAUX_EXPECT_EQUAL(im->getMeshReferences().size(), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(im->getMeshReferences()[0]._mesh->getTrianglesCount(), static_cast<uint32>(1));

    auto *ie = importedEmitter->getComponent<iParticleEmitterComponent>();
    IAUX_EXPECT_TRUE(ie != nullptr);
    IAUX_EXPECT_TRUE(ie->getEmitterType() == iEmitterType::Sphere);
    IAUX_EXPECT_NEAR(ie->getSize(), 2.5f, 1e-4f);

    auto *ips = importedPS->getComponent<iParticleSystemComponent>();
    IAUX_EXPECT_TRUE(ips != nullptr);
    IAUX_EXPECT_EQUAL(ips->getMaxParticleCount(), static_cast<uint16>(256));
    IAUX_EXPECT_FALSE(ips->isLooped());
    IAUX_EXPECT_NEAR(ips->getParticleSystem().getAirDrag(), 0.85f, 1e-4f);
    IAUX_EXPECT_NEAR(ips->getParticleSystem().getPeriodTime(), 3.0f, 1e-4f);
    IAUX_EXPECT_EQUAL(ips->getEmitter(), importedEmitter->getID());

    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    }
}

IAUX_TEST(ModelAndOMPF, OBJImportLoadsMaterialLibraryAndDiffuseTexture)
{
    iModelTestGuard guard;

    const iaString dir("/tmp/igor_test_obj_materials");
    iaPath::makeDirectory(dir);
    iaPath::makeDirectory(dir + "/maps");
    {
        iPixmapPtr pixmap = iPixmap::createPixmap(4, 4, iColorFormat::RGBA);
        for (uint32 y = 0; y < 4; ++y)
        {
            for (uint32 x = 0; x < 4; ++x)
            {
                pixmap->setPixel(x, y, iaColor4c(255, 0, 0, 255));
            }
        }
        IAUX_EXPECT_TRUE(iTextureFactory::writePixmap(pixmap, dir + "/maps/albedo.png"));
    }
    {
        std::ofstream mtl("/tmp/igor_test_obj_materials/maps/harbour.mtl");
        mtl << "newmtl pier\n";
        mtl << "Ka 0.1 0.2 0.3\n";
        mtl << "Kd 0.6 0.5 0.4\n";
        mtl << "Ks 0.2 0.2 0.2\n";
        mtl << "Ns 12.0\n";
        mtl << "map_Kd albedo.png\n";
        mtl << "newmtl plain\n";
        mtl << "Kd 0.2 0.3 0.4\n";
    }
    {
        std::ofstream obj("/tmp/igor_test_obj_materials/harbour.obj");
        obj << "mtllib maps/harbour.mtl\n";
        obj << "v 0.0 0.0 0.0\n";
        obj << "v 1.0 0.0 0.0\n";
        obj << "v 0.0 1.0 0.0\n";
        obj << "v 1.0 1.0 0.0\n";
        obj << "usemtl pier\n";
        obj << "f 1 2 3\n";
        obj << "usemtl plain\n";
        obj << "f 2 4 3\n";
    }

    iParameters params({{IGOR_RESOURCE_PARAM_SOURCE, dir + "/harbour.obj"},
                        {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                        {IGOR_RESOURCE_PARAM_GENERATE, true},
                        {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});
    iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(params);
    IAUX_EXPECT_TRUE(model != nullptr && model->isValid());
    if (model == nullptr || !model->isValid())
    {
        return;
    }

    iEntityPtr root = model->getRootEntity();
    IAUX_EXPECT_TRUE(root != nullptr);
    if (root == nullptr)
    {
        return;
    }

    iMeshRenderComponent *pier = nullptr;
    iMeshRenderComponent *plain = nullptr;
    for (auto child : root->getChildren())
    {
        auto *meshComp = child->getComponent<iMeshRenderComponent>();
        if (meshComp == nullptr || meshComp->getMeshReferences().empty())
        {
            continue;
        }
        if (child->getName() == "pier" || meshComp->getMeshReferences()[0]._material->getTexture(0) != nullptr)
        {
            pier = meshComp;
        }
        else
        {
            plain = meshComp;
        }
    }

    IAUX_EXPECT_TRUE(pier != nullptr);
    IAUX_EXPECT_TRUE(plain != nullptr);
    if (pier == nullptr || plain == nullptr)
    {
        return;
    }

    iMaterialPtr pierMaterial = pier->getMeshReferences()[0]._material;
    iMaterialPtr plainMaterial = plain->getMeshReferences()[0]._material;
    IAUX_EXPECT_NEAR(pierMaterial->getDiffuse()._r, 0.6, 1e-5);
    IAUX_EXPECT_NEAR(pierMaterial->getAmbient()._g, 0.2, 1e-5);

    iTexturePtr texture = pierMaterial->getTexture(0);
    IAUX_EXPECT_TRUE(texture != nullptr);
    if (texture != nullptr)
    {
        const iaString source = texture->getSource();
        IAUX_EXPECT_TRUE(source.find("albedo.png") != iaString::INVALID_POSITION);
        IAUX_EXPECT_TRUE(source.find("maps") != iaString::INVALID_POSITION);
    }

    IAUX_EXPECT_TRUE(pierMaterial->getShader() != nullptr);
    IAUX_EXPECT_TRUE(plainMaterial->getShader() != nullptr);
    if (pierMaterial->getShader() != nullptr)
    {
        IAUX_EXPECT_TRUE(pierMaterial->getShader() == iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_default_textured"));
    }
    if (plainMaterial->getShader() != nullptr)
    {
        IAUX_EXPECT_TRUE(plainMaterial->getShader() == iResourceManager::getInstance().loadResource<iShader>("igor_shader_material_default"));
    }
}


namespace
{
    struct OBJTestVertex
    {
        iaVector3f _position;
        iaVector3f _normal;
        iaVector2f _texCoord;
    };

    struct OBJTestMesh
    {
        bool _valid = false;
        uint32 _vertexCount = 0;
        std::vector<OBJTestVertex> _corners;
    };

    OBJTestMesh importOBJTestMesh(const std::string &name, const std::string &data, int join = -1)
    {
        OBJTestMesh result;
        const std::string path = "/tmp/" + name + ".obj";
        {
            std::ofstream out(path);
            out << data;
        }

        iParameters params({{IGOR_RESOURCE_PARAM_SOURCE, iaString(path.c_str())},
                            {IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_MODEL},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {IGOR_RESOURCE_PARAM_KEEP_MESH, true},
                            {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});
        if (join >= 0)
        {
            params.setParameter(IGOR_RESOURCE_PARAM_JOIN_VERTICES, join == 1);
        }

        iModelPtr model = iResourceManager::getInstance().loadResource<iModel>(params);
        if (model == nullptr || !model->isValid() || model->getRootEntity() == nullptr)
        {
            return result;
        }

        iMeshPtr mesh = nullptr;
        for (auto child : model->getRootEntity()->getChildren())
        {
            auto *component = child->getComponent<iMeshRenderComponent>();
            if (component != nullptr && !component->getMeshReferences().empty())
            {
                mesh = component->getMeshReferences()[0]._mesh;
                break;
            }
        }
        if (mesh == nullptr)
        {
            return result;
        }

        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexDataSize = 0;
        uint32 vertexDataSize = 0;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);
        const uint32 stride = mesh->getLayout().getStride();
        if (indexData == nullptr || vertexData == nullptr || stride != 8 * sizeof(float32))
        {
            return result;
        }

        const uint32 *indices = static_cast<const uint32 *>(indexData);
        const uint8 *vertices = static_cast<const uint8 *>(vertexData);
        for (uint32 i = 0; i < indexDataSize / sizeof(uint32); ++i)
        {
            float32 v[8];
            memcpy(v, vertices + indices[i] * stride, sizeof(v));
            result._corners.push_back({iaVector3f(v[0], v[1], v[2]), iaVector3f(v[3], v[4], v[5]), iaVector2f(v[6], v[7])});
        }
        result._vertexCount = mesh->getVertexCount();
        result._valid = true;
        return result;
    }
}

IAUX_TEST(ModelAndOMPF, OBJImportFlipsTextureVCoordinate)
{
    iModelTestGuard guard;
    const std::string data =
        "v 0.0 0.0 0.0\n"
        "v 1.0 0.0 0.0\n"
        "v 0.0 1.0 0.0\n"
        "vt 0.1 0.0\n"
        "vt 0.8 0.25\n"
        "vt 0.3 1.0\n"
        "vn 0.0 0.0 1.0\n"
        "f 1/1/1 2/2/1 3/3/1\n";

    const OBJTestMesh mesh = importOBJTestMesh("igor_test_obj_flip_v", data);
    IAUX_EXPECT_TRUE(mesh._valid);
    if (!mesh._valid)
    {
        return;
    }
    IAUX_EXPECT_EQUAL(mesh._corners.size(), static_cast<size_t>(3));
    if (mesh._corners.size() != 3)
    {
        return;
    }

    IAUX_EXPECT_NEAR(mesh._corners[0]._texCoord._x, 0.1f, 1e-6);
    IAUX_EXPECT_NEAR(mesh._corners[0]._texCoord._y, 1.0f, 1e-6);
    IAUX_EXPECT_NEAR(mesh._corners[1]._texCoord._x, 0.8f, 1e-6);
    IAUX_EXPECT_NEAR(mesh._corners[1]._texCoord._y, 0.75f, 1e-6);
    IAUX_EXPECT_NEAR(mesh._corners[2]._texCoord._x, 0.3f, 1e-6);
    IAUX_EXPECT_NEAR(mesh._corners[2]._texCoord._y, 0.0f, 1e-6);
}

IAUX_TEST(ModelAndOMPF, OBJImportJoinsOnlyVerticesWithMatchingAttributes)
{
    iModelTestGuard guard;
    const std::string prefix =
        "v 0 0 0\n"
        "v 1 0 0\n"
        "v 0 1 0\n"
        "v 1 1 0\n"
        "v -1 0 0\n"
        "v 0 -1 0\n"
        "vt 0.0 0.25\n"
        "vt 1.0 0.25\n"
        "vt 0.0 0.25\n"
        "vt 0.6 0.75\n"
        "vn 0 0 1\n"
        "vn 0 0 1\n"
        "vn 0 1 0\n";

    const std::string identical = prefix +
        "f 1/1/1 2/2/1 3/3/1\n"
        "f 2/2/2 4/4/2 3/3/2\n";

    const OBJTestMesh joined = importOBJTestMesh("igor_test_obj_join_identical", identical);
    IAUX_EXPECT_TRUE(joined._valid);
    IAUX_EXPECT_EQUAL(joined._vertexCount, static_cast<uint32>(4));
    IAUX_EXPECT_EQUAL(joined._corners.size(), static_cast<size_t>(6));

    const OBJTestMesh separate = importOBJTestMesh("igor_test_obj_join_disabled", identical, 0);
    IAUX_EXPECT_TRUE(separate._valid);
    IAUX_EXPECT_EQUAL(separate._vertexCount, static_cast<uint32>(6));

    const std::string uvSeam = prefix +
        "f 1/1/1 2/2/1 3/3/1\n"
        "f 1/4/1 2/2/1 5/3/1\n";
    const OBJTestMesh uv = importOBJTestMesh("igor_test_obj_join_uv", uvSeam, 1);
    IAUX_EXPECT_TRUE(uv._valid);
    IAUX_EXPECT_EQUAL(uv._vertexCount, static_cast<uint32>(5));
    if (uv._corners.size() == 6)
    {
        IAUX_EXPECT_NEAR(uv._corners[0]._texCoord._x, 0.0f, 1e-6);
        IAUX_EXPECT_NEAR(uv._corners[3]._texCoord._x, 0.6f, 1e-6);
        IAUX_EXPECT_TRUE(uv._corners[0]._texCoord != uv._corners[3]._texCoord);
    }
    else
    {
        IAUX_EXPECT_EQUAL(uv._corners.size(), static_cast<size_t>(6));
    }

    const std::string hardEdge = prefix +
        "f 1/1/1 2/2/1 3/3/1\n"
        "f 1/1/3 2/2/3 6/4/3\n";
    const OBJTestMesh hard = importOBJTestMesh("igor_test_obj_join_normals", hardEdge, 1);
    IAUX_EXPECT_TRUE(hard._valid);
    IAUX_EXPECT_EQUAL(hard._vertexCount, static_cast<uint32>(6));
    if (hard._corners.size() == 6)
    {
        IAUX_EXPECT_NEAR(hard._corners[0]._normal._z, 1.0f, 1e-6);
        IAUX_EXPECT_NEAR(hard._corners[1]._normal._z, 1.0f, 1e-6);
        IAUX_EXPECT_NEAR(hard._corners[3]._normal._y, 1.0f, 1e-6);
        IAUX_EXPECT_NEAR(hard._corners[4]._normal._y, 1.0f, 1e-6);
    }
    else
    {
        IAUX_EXPECT_EQUAL(hard._corners.size(), static_cast<size_t>(6));
    }
}
