// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iMeshRenderSystem.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iOctreeComponent.h>
#include <igor/renderer/iRenderEngine.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

namespace igor
{
	iMeshRenderSystem::iMeshRenderSystem()
	{
		_componentMask = iEntity::calcComponentMask({typeid(iTransformComponent), typeid(iMeshRenderComponent)});
		_view = createView<iTransformComponent, iMeshRenderComponent>();
	}

    iEntitySystemPtr iMeshRenderSystem::createInstance()
    {
        return new iMeshRenderSystem();
    }

    const iaString &iMeshRenderSystem::getTypeName()
    {
        static const iaString typeName("igor_mesh_render_system");
        return typeName;
    }	

	iEntitySystemStage iMeshRenderSystem::getStage() const
	{
		return iEntitySystemStage::PreRender;
	}

	void iMeshRenderSystem::onUpdate(const iEntitySceneUpdateContext &context)
	{
		auto scene = context._scene;

		for (auto entity : _view->getEntities())
		{
			if (entity->getComponent<iOctreeComponent>() == nullptr)
			{
				context._renderEngine->addMesh(entity);
			}
		}
		if (!scene->hasOctree())
		{
			return;
		}

		auto renderEngine = context._renderEngine;
		const auto &frustum = renderEngine->getFrustum();

		// frustum culling
		auto &octree = scene->getOctree();
		iOctreed::Objects objects;
		octree.query(frustum, objects);

		for (const auto &object : objects)
		{
			auto entityID = std::any_cast<iEntityID>(object->_userData);
			auto entity = scene->getEntity(entityID);
			
			if ((_componentMask & entity->getComponentMask()) == _componentMask)
			{
				renderEngine->addMesh(entity);
			}
		}
	}

} // igor