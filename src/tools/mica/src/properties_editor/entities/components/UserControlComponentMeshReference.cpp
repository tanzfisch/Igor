// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentMeshReference.h"

#include <igor/entities/components/iMeshReferenceComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>

UserControlComponentMeshReference::UserControlComponentMeshReference(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iMeshReferenceComponent::getDisplayName(), parent)
{
}

void UserControlComponentMeshReference::onInit()
{
    UserControlComponent::onInit();

    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetBoxLayoutPtr meshRefLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    meshRefLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    meshRefLayout->setStretchIndex(1);
    iWidgetLabelPtr labelMeshRef = new iWidgetLabel(meshRefLayout);
    labelMeshRef->setText("Mesh Ref.");
    labelMeshRef->setTooltip("Selects the model and the meshes within it to use for this entity. If no individual meshes are selected, all meshes of the model are used; changing this reloads the entity's Mesh Renderer.");
    labelMeshRef->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelMeshRef->setVerticalAlignment(iVerticalAlignment::Top);
    labelMeshRef->setHorizontalAlignment(iHorizontalAlignment::Left);

    _meshReference = new iUserControlMeshReference(meshRefLayout);
    _meshReference->setTooltip("Selects the model and the meshes within it to use for this entity. If no individual meshes are selected, all meshes of the model are used; changing this reloads the entity's Mesh Renderer.");
    _meshReference->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _meshReference->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentMeshReference::onValueChanged));
}

void UserControlComponentMeshReference::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentMeshReference::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iMeshReferenceComponent *component = entity->getComponent<iMeshReferenceComponent>();
    if (component == nullptr)
    {
        return;
    }

    _ignoreUpdate = true;

    if (component->getModel() != nullptr)
    {
        _meshReference->setReference(component->getModel()->getID(), component->getMeshPaths());
    }
    else
    {
        _meshReference->setReference(iResourceID::getInvalid(), {});
    }

    _ignoreUpdate = false;
}

void UserControlComponentMeshReference::onUpdateComponent()
{
    if (_ignoreUpdate)
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iMeshReferenceComponentPtr component = entity->getComponent<iMeshReferenceComponent>();
    if (component == nullptr)
    {
        return;
    }

    iModelPtr model = iResourceManager::getInstance().requestResource<iModel>(_meshReference->getModelID());
    component->setModel(model);
    component->setMeshPaths(_meshReference->getMeshPaths());

    iMeshRenderComponentPtr meshRenderComponent = entity->getComponent<iMeshRenderComponent>();
    if (meshRenderComponent != nullptr)
    {
        entity->reloadComponent<iMeshRenderComponent>();
    }
}

void UserControlComponentMeshReference::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");
    
    entity->destroyComponent<iMeshReferenceComponent>();
}