// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentQuadtree.h"

#include <igor/entities/components/iQuadtreeComponent.h>

UserControlComponentQuadtree::UserControlComponentQuadtree(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iQuadtreeComponent::getDisplayName(), parent)
{
}

void UserControlComponentQuadtree::onInit()
{
    UserControlComponent::onInit();

    iWidgetLabelPtr label = new iWidgetLabel(_layout);
    label->setText("There is a reference to this entity in the Quadtree");
    label->setTooltip("Registers this entity in the scene's 2D quadtree for fast spatial queries on the X and Y axes. It uses the entity's Circle component as its bounds, or a point if the entity has no Circle.");
    label->setHorizontalAlignment(iHorizontalAlignment::Left);  
}

void UserControlComponentQuadtree::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");
    
    entity->destroyComponent<iQuadtreeComponent>();
}