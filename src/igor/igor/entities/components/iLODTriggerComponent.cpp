// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iLODTriggerComponent.h>

namespace igor
{
    iEntityComponentPtr iLODTriggerComponent::createInstance()
    {
        return new iLODTriggerComponent();
    }

    const iaString &iLODTriggerComponent::getTypeName()
    {
        static const iaString name("igor_lod_trigger_component");
        return name;
    }

    const iaString &iLODTriggerComponent::getDisplayName()
    {
        static const iaString name("LOD Trigger");
        return name;
    }

    const iaString &iLODTriggerComponent::getCategory()
    {
        static const iaString category("Spatial");
        return category;
    }

    iEntityComponentPtr iLODTriggerComponent::getCopy()
    {
        return new iLODTriggerComponent();
    }
}
