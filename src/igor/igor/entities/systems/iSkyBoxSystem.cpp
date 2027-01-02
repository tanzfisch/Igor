// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iSkyBoxSystem.h>

#include <igor/entities/components/iSkyBoxComponent.h>
#include <igor/entities/iEntityScene.h>
#include <igor/renderer/iRenderEngine.h>

namespace igor
{
    iSkyBoxSystem::iSkyBoxSystem()
    {
        _view = createView<iSkyBoxComponent>();
    }

    iEntitySystemPtr iSkyBoxSystem::createInstance()
    {
        return new iSkyBoxSystem();
    }

    const iaString &iSkyBoxSystem::getTypeName()
    {
        static const iaString typeName("igor_skybox_system");
        return typeName;
    }

    iEntitySystemStage iSkyBoxSystem::getStage() const
    {
        return iEntitySystemStage::PreRender;
    }

    iTexturePtr iSkyBoxSystem::getActiveTexture() const
    {
        const auto &entities = _view->getEntities();
        for (auto iter = entities.rbegin(); iter != entities.rend(); ++iter)
        {
            if ((*iter)->isActive())
            {
                iTexturePtr texture = (*iter)->getComponent<iSkyBoxComponent>()->getTexture();
                if (texture != nullptr && !texture->useFallback())
                {
                    return texture;
                }
            }
        }
        return nullptr;
    }

    void iSkyBoxSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        if (context._renderEngine != nullptr && !context._renderEngine->isSkyBoxVisible())
        {
            return;
        }

        for (auto entity : _view->getEntities())
        {
            auto skyBox = entity->getComponent<iSkyBoxComponent>();
            skyBox->render();
        }
    }
}
