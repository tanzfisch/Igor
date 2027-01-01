// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentLODTrigger.h"

#include <igor/entities/components/iLODTriggerComponent.h>

UserControlComponentLODTrigger::UserControlComponentLODTrigger(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iLODTriggerComponent::getDisplayName(), parent)
{
}

void UserControlComponentLODTrigger::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    iWidgetLabelPtr info = new iWidgetLabel(_layout);
    info->setText("Drives distance-based LOD switches from this entity's world position.");
    info->setTooltip("Any entity with an LOD Trigger component acts as a distance reference point for LOD Switch components in the scene.");
    info->setHorizontalAlignment(iHorizontalAlignment::Left);
}

void UserControlComponentLODTrigger::onUpdateUI()
{
}

void UserControlComponentLODTrigger::onUpdateComponent()
{
}

void UserControlComponentLODTrigger::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iLODTriggerComponent>();
}
