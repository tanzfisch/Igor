// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentOctree.h"

#include <igor/entities/components/iOctreeComponent.h>

UserControlComponentOctree::UserControlComponentOctree(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iOctreeComponent::getDisplayName(), parent)
{
}

void UserControlComponentOctree::onInit()
{
    UserControlComponent::onInit();

    iWidgetLabelPtr label = new iWidgetLabel(_layout);
    label->setText("There is a reference to this entity in the Octree");
    label->setTooltip("Registers this entity in the scene's 3D octree for fast spatial queries. It uses the entity's Sphere component as its bounds when positioned within the octree's volume, and otherwise starts as a point.");
    label->setHorizontalAlignment(iHorizontalAlignment::Left);  
}

void UserControlComponentOctree::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");
    
    entity->destroyComponent<iOctreeComponent>();
}