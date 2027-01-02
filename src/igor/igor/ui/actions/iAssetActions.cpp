#include <igor/ui/actions/iAssetActions.h>

#include <igor/ui/actions/context/iFilesystemActionContext.h>
#include <iaux/system/iaFile.h>

#include <igor/resources/iResourceManager.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/shader/iShader.h>
#include <igor/resources/project/iProject.h>
#include <igor/resources/sprite/iSprite.h>

namespace igor
{

    static iaString generateUniqueResourceFilename(const iaString &filename)
    {
        const iaFile file(filename);
        const iaString extension = file.getExtension();
        const iaString stem = file.getStem();
        const iaString path = file.getParentPath();

        iaString result = filename;
        int index = 1;
        while (iaPath::exists(result) ||
               iResourceManager::getInstance().getResourceID(iaPath::getRelativePath(iProject::getInstance().getProjectPath(), result)) != iResourceID(IGOR_INVALID_ID))
        {
            result = path + IGOR_PATHSEPARATOR + stem + iaString::toString(index) + '.' + extension;
            ++index;
        }

        return result;
    }


    iActionCreateScene::iActionCreateScene()
        : iAction("igor:create_scene")
    {
        setIcon("igor_icon_scene");
        setDescription("Create Scene", "Create a new scene");
    }

    bool iActionCreateScene::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }        

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            return false;
        }

        return true;
    }

    void iActionCreateScene::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            con_warn("can't create asset in read-only engine data folder " << actionContext->getPath());
            return;
        }

        iPrefabPtr resource = iResourceManager::getInstance().createResource<iPrefab>();
        auto path = actionContext->getPath() + IGOR_PATHSEPARATOR + "scene.scene";
        path = generateUniqueResourceFilename(path);
        path = iaPath::getRelativePath(iProject::getInstance().getProjectPath(), path);
        iResourceManager::getInstance().addToDictionary(path, "", resource->getID());
    }    

    iActionCreateMaterial::iActionCreateMaterial()
        : iAction("igor:create_material")
    {
        setIcon("igor_icon_material");
        setDescription("Create material", "Create a new material");
    }

    bool iActionCreateMaterial::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            return false;
        }

        return true;
    }

    void iActionCreateMaterial::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            con_warn("can't create asset in read-only engine data folder " << actionContext->getPath());
            return;
        }

        iMaterialPtr resource = iResourceManager::getInstance().createResource<iMaterial>();
        auto path = actionContext->getPath() + IGOR_PATHSEPARATOR + "material.mat";
        path = generateUniqueResourceFilename(path);
        path = iaPath::getRelativePath(iProject::getInstance().getProjectPath(), path);
        iResourceManager::getInstance().addToDictionary(path, "", resource->getID());
    }    
    
    iActionCreateShader::iActionCreateShader()
        : iAction("igor:create_shader")
    {
        setIcon("igor_icon_shader");
        setDescription("Create shader", "Create a new shader");
    }

    bool iActionCreateShader::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            return false;
        }

        return true;
    }

    void iActionCreateShader::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            con_warn("can't create asset in read-only engine data folder " << actionContext->getPath());
            return;
        }

        iShaderPtr resource = iResourceManager::getInstance().createResource<iShader>();
        auto path = actionContext->getPath() + IGOR_PATHSEPARATOR + "shader.shader";
        path = generateUniqueResourceFilename(path);
        path = iaPath::getRelativePath(iProject::getInstance().getProjectPath(), path);
        iResourceManager::getInstance().addToDictionary(path, "", resource->getID());
    }        

    iActionLoadProject::iActionLoadProject()
        : iAction("igor:load_project")
    {
        setDescription("...", "Loads given project");
    }

    bool iActionLoadProject::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }

        setDescription(actionContext->getPath());

        return true;
    }

    void iActionLoadProject::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);
        iProject::getInstance().load(actionContext->getPath(), iProject::iMode::Edit);
    }   

   iActionCreateSprite::iActionCreateSprite()
        : iAction("igor:create_sprite")
    {
        setIcon("igor_icon_sprite");
        setDescription("Create sprite", "Create a new sprite");
    }

    bool iActionCreateSprite::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            return false;
        }

        return true;
    }

    void iActionCreateSprite::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            con_warn("can't create asset in read-only engine data folder " << actionContext->getPath());
            return;
        }

        iSpritePtr resource = iResourceManager::getInstance().createResource<iSprite>();
        auto path = actionContext->getPath() + IGOR_PATHSEPARATOR + "sprite.sprite";
        path = generateUniqueResourceFilename(path);
        path = iaPath::getRelativePath(iProject::getInstance().getProjectPath(), path);
        iResourceManager::getInstance().addToDictionary(path, "", resource->getID());
    }        

    iActionCreateScript::iActionCreateScript()
        : iAction("igor:create_script")
    {
        setIcon("igor_icon_script");
        setDescription("Create script", "Create a new script");
    }

    bool iActionCreateScript::isCompatible(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = dynamic_cast<const iFilesystemActionContext *>(&context);
        if (actionContext == nullptr)
        {
            return false;
        }

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            return false;
        }

        return true;
    }

    void iActionCreateScript::execute(const iActionContext &context)
    {
        const iFilesystemActionContext *actionContext = static_cast<const iFilesystemActionContext *>(&context);

        if (iResourceManager::getInstance().isInEngineDataFolder(actionContext->getPath()))
        {
            con_warn("can't create asset in read-only engine data folder " << actionContext->getPath());
            return;
        }

        iScriptPtr resource = iResourceManager::getInstance().createResource<iScript>();
        auto path = actionContext->getPath() + IGOR_PATHSEPARATOR + "script.lua";
        path = generateUniqueResourceFilename(path);
        path = iaPath::getRelativePath(iProject::getInstance().getProjectPath(), path);
        iResourceManager::getInstance().addToDictionary(path, "", resource->getID());
    }       

} // namespace igor