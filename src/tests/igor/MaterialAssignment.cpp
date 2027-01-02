// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/entities/iEntity.h>
#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/iMaterialAssignment.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iParticleSystemComponent.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/project/iProject.h>
#include <igor/system/iTimer.h>
#include <igor/ui/actions/iActionManager.h>

#include <filesystem>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>

using namespace igor;

namespace
{
    // flushQueues is private, explicit instantiation lets us take its address
    struct MaterialAssignmentTestFlushQueues
    {
        typedef void (iEntityScene::*type)();
        friend type getMaterialAssignmentTestAccess(MaterialAssignmentTestFlushQueues);
    };

    template <typename Tag, typename Tag::type Member>
    struct MaterialAssignmentTestAccess
    {
        friend typename Tag::type getMaterialAssignmentTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct MaterialAssignmentTestAccess<MaterialAssignmentTestFlushQueues, &iEntityScene::flushQueues>;

    void flushMaterialAssignmentScene()
    {
        auto scene = iProject::getInstance().getRootScene();
        for (int32 i = 0; i < 3; ++i)
        {
            (scene->*getMaterialAssignmentTestAccess(MaterialAssignmentTestFlushQueues()))();
        }
    }

    void createMaterialAssignmentModules()
    {
        if (!iTimer::isInstantiated())
        {
            iTimer::createInstance();
        }
        if (!iConfig::isInstantiated())
        {
            iConfig::createInstance();
        }
        if (!iResourceManager::isInstantiated())
        {
            iResourceManager::createInstance();
        }
        if (!iEntitySystemModule::isInstantiated())
        {
            iEntitySystemModule::createInstance();
        }
        if (!iProject::isInstantiated())
        {
            iProject::createInstance();
        }
        if (!iActionManager::isInstantiated())
        {
            iActionManager::createInstance();
        }
    }

    iEntityPtr findMaterialAssignmentEntity(iEntityPtr entity, const iaString &name)
    {
        if (entity->getName() == name)
        {
            return entity;
        }
        for (auto child : entity->getChildren())
        {
            if (auto found = findMaterialAssignmentEntity(child, name))
            {
                return found;
            }
        }
        return nullptr;
    }

    iaString getMaterialAssignmentDataPath()
    {
        std::filesystem::path buildDir = std::filesystem::canonical("/proc/self/exe").parent_path();
        while (!buildDir.empty() && !std::filesystem::exists(buildDir / "data" / "igor_resource_dictionary.json"))
        {
            if (buildDir == buildDir.parent_path())
            {
                break;
            }
            buildDir = buildDir.parent_path();
        }
        return iaString(std::filesystem::weakly_canonical(buildDir / "data").string().c_str());
    }

    void finishMaterialAssignmentTest(const std::filesystem::path &folder)
    {
        iProject::getInstance().unload();
        iResourceManager::getInstance().removeSearchPath(getMaterialAssignmentDataPath());
        std::filesystem::remove_all(folder);
    }

    void loadMaterialAssignmentProject(const std::filesystem::path &folder)
    {
        auto &resources = iResourceManager::getInstance();
        resources.setLoadMode(iResourceManagerLoadMode::Synchronized);
        resources.addSearchPath(getMaterialAssignmentDataPath());
        resources.clearResourceDictionary();
        iProject::getInstance().load(iaString((folder / "example_3d.project").string().c_str()), iProject::iMode::Edit);
        flushMaterialAssignmentScene();
    }
    int runMaterialAssignmentTestSubprocess(const char *filter)
    {
        if (std::getenv("IGOR_MATERIAL_ASSIGNMENT_TEST_SUBPROCESS") != nullptr)
        {
            return -1;
        }

        fflush(nullptr);
        const pid_t pid = fork();
        if (pid == 0)
        {
            setenv("IGOR_MATERIAL_ASSIGNMENT_TEST_SUBPROCESS", "1", 1);
            execl("/proc/self/exe", "igorTest", "--filter", filter, static_cast<char *>(nullptr));
            _exit(127);
        }
        if (pid < 0)
        {
            return 1;
        }

        int status = 0;
        while (waitpid(pid, &status, 0) < 0)
        {
            if (errno != EINTR)
            {
                return 1;
            }
        }
        return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    }

}

IAUX_TEST(MaterialAssignmentTests, AssignsMaterialsAndRejectsEntitiesWithoutMaterialSlot)
{
    const int subprocessResult = runMaterialAssignmentTestSubprocess("MaterialAssignmentTests.AssignsMaterialsAndRejectsEntitiesWithoutMaterialSlot");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    createMaterialAssignmentModules();
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "igor_material_assignment";
    std::filesystem::remove_all(folder);
    const auto example = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "examples" / "04_3D" / "project";
    std::filesystem::copy(example, folder, std::filesystem::copy_options::recursive);
    loadMaterialAssignmentProject(folder);

    auto &resources = iResourceManager::getInstance();
    auto root = iProject::getInstance().getRootScene()->getRootEntity();
    iEntityPtr cat = findMaterialAssignmentEntity(root, "cat");
    iEntityPtr camera = findMaterialAssignmentEntity(root, "camera");
    IAUX_EXPECT_TRUE(cat != nullptr && camera != nullptr);

    const iResourceID materialID = iResourceID("21a3-3ada-c7bb-0d6a");
    IAUX_EXPECT_TRUE(materialID.isValid());

    if (cat != nullptr && camera != nullptr)
    {
        auto renderer = cat->getComponent<iMeshRenderComponent>();
        IAUX_EXPECT_TRUE(renderer != nullptr);
        IAUX_EXPECT_TRUE(iMaterialAssignment::canAssign(cat));
        IAUX_EXPECT_FALSE(iMaterialAssignment::canAssign(camera));
        IAUX_EXPECT_FALSE(iMaterialAssignment::canAssign(nullptr));
        IAUX_EXPECT_FALSE(iMaterialAssignment::assign(camera, materialID));
        IAUX_EXPECT_FALSE(iMaterialAssignment::assign(cat, iResourceID::getInvalid()));
        IAUX_EXPECT_FALSE(iMaterialAssignment::assign(cat, iResourceID("26a3-1adf-c7eb-0e6d")));
        IAUX_EXPECT_FALSE(iMaterialAssignment::assign(cat, iMaterialPtr()));

        if (renderer != nullptr)
        {
            IAUX_EXPECT_TRUE(renderer->getMaterialOverride() == nullptr);
            IAUX_EXPECT_FALSE(renderer->getMeshReferences().empty());
            IAUX_EXPECT_TRUE(iMaterialAssignment::assign(cat, materialID));
            iMaterialPtr material = resources.getResource<iMaterial>(materialID);
            IAUX_EXPECT_TRUE(material != nullptr && renderer->getMaterialOverride() == material);
            for (const auto &reference : renderer->getMeshReferences())
            {
                IAUX_EXPECT_TRUE(reference._material == material);
            }

            cat->reloadComponent<iMeshRenderComponent>();
            flushMaterialAssignmentScene();
            renderer = cat->getComponent<iMeshRenderComponent>();
            IAUX_EXPECT_TRUE(!renderer->getMeshReferences().empty());
            for (const auto &reference : renderer->getMeshReferences())
            {
                IAUX_EXPECT_TRUE(reference._material != nullptr && reference._material->getID() == materialID);
            }
        }

        iEntityPtr particles = cat->getScene()->createEntity("particles");
        particles->setParent(cat->getParent());
        auto particleSystem = new iParticleSystemComponent();
        particles->addComponent(particleSystem);
        IAUX_EXPECT_TRUE(iMaterialAssignment::assign(particles, materialID));
        IAUX_EXPECT_TRUE(particleSystem->getMaterial() != nullptr && particleSystem->getMaterial()->getID() == materialID);
    }

    finishMaterialAssignmentTest(folder);
}

IAUX_TEST(MaterialAssignmentTests, AssignedMaterialMarksProjectModifiedAndSurvivesSaving)
{
    const int subprocessResult = runMaterialAssignmentTestSubprocess("MaterialAssignmentTests.AssignedMaterialMarksProjectModifiedAndSurvivesSaving");
    if (subprocessResult >= 0)
    {
        IAUX_EXPECT_EQUAL(subprocessResult, 0);
        return;
    }

    createMaterialAssignmentModules();
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "igor_material_assignment_save";
    std::filesystem::remove_all(folder);
    const auto example = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path().parent_path() / "examples" / "04_3D" / "project";
    std::filesystem::copy(example, folder, std::filesystem::copy_options::recursive);
    loadMaterialAssignmentProject(folder);

    auto &project = iProject::getInstance();
    iEntityPtr cat = findMaterialAssignmentEntity(project.getRootScene()->getRootEntity(), "cat");
    const iResourceID materialID = iResourceID("d6f2-62b1-6fb8-cba8");

    IAUX_EXPECT_TRUE(cat != nullptr);
    if (cat != nullptr)
    {
        const bool modifiedBefore = project.isModified();
        iEntityPtr camera = findMaterialAssignmentEntity(project.getRootScene()->getRootEntity(), "camera");
        IAUX_EXPECT_FALSE(iMaterialAssignment::assign(camera, materialID));
        IAUX_EXPECT_EQUAL(project.isModified(), modifiedBefore);

        IAUX_EXPECT_TRUE(iMaterialAssignment::assign(cat, materialID));
        IAUX_EXPECT_TRUE(project.isModified());

        project.save();
        IAUX_EXPECT_FALSE(project.isModified());
        project.unload();

        loadMaterialAssignmentProject(folder);
        cat = findMaterialAssignmentEntity(project.getRootScene()->getRootEntity(), "cat");
        IAUX_EXPECT_TRUE(cat != nullptr);
        if (cat != nullptr)
        {
            auto renderer = cat->getComponent<iMeshRenderComponent>();
            IAUX_EXPECT_TRUE(renderer != nullptr);
            if (renderer != nullptr)
            {
                IAUX_EXPECT_TRUE(renderer->getMaterialOverride() != nullptr && renderer->getMaterialOverride()->getID() == materialID);
                IAUX_EXPECT_FALSE(renderer->getMeshReferences().empty());
                for (const auto &reference : renderer->getMeshReferences())
                {
                    IAUX_EXPECT_TRUE(reference._material != nullptr && reference._material->getID() == materialID);
                }
            }
        }

        if (cat != nullptr)
        {
            auto renderer = cat->getComponent<iMeshRenderComponent>();
            if (renderer != nullptr)
            {
                renderer->setMaterial(nullptr);
                IAUX_EXPECT_TRUE(project.isModified());
                project.discardChanges();
                flushMaterialAssignmentScene();
                iEntityPtr restored = findMaterialAssignmentEntity(project.getRootScene()->getRootEntity(), "cat");
                IAUX_EXPECT_TRUE(restored != nullptr);
                if (restored != nullptr && restored->getComponent<iMeshRenderComponent>() != nullptr)
                {
                    auto material = restored->getComponent<iMeshRenderComponent>()->getMaterialOverride();
                    IAUX_EXPECT_TRUE(material != nullptr && material->getID() == materialID);
                }
            }
        }
    }

    finishMaterialAssignmentTest(folder);
}
