// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iPrefabComponent.h>

#include <igor/entities/iEntitySystemModule.h>

namespace igor
{
    iPrefabComponent::iPrefabComponent(iPrefabPtr prefab)
        : _prefab(prefab)
    {
    }

    iEntityComponentPtr iPrefabComponent::createInstance()
    {
        return new iPrefabComponent();
    }

    const iaString &iPrefabComponent::getTypeName()
    {
        static const iaString name("igor_prefab_component");
        return name;
    }

    const iaString &iPrefabComponent::getDisplayName()
    {
        static const iaString name("Prefab");
        return name;
    }

    const iaString &iPrefabComponent::getCategory()
    {
        static const iaString category("Logic");
        return category;
    }

    iEntityComponentPtr iPrefabComponent::getCopy()
    {
        iPrefabComponent *component = new iPrefabComponent();
        component->_prefab = _prefab;
        return component;
    }

    bool iPrefabComponent::onLoad(iEntityPtr entity, bool &asyncLoad)
    {
        asyncLoad = false; // stop trying

        if (_prefab == nullptr)
        {
            asyncLoad = true; // keep trying
            return false;
        }

        if (!_prefab->isValid())
        {
            asyncLoad = true; // keep trying
            return false;
        }

        iEntitySystemModule::getInstance().insert(_prefab, entity);
        return true;
    }

    void iPrefabComponent::setPrefab(iPrefabPtr prefab)
    {
        con_assert(getState() == iEntityComponentState::Unloaded, "invalid state");
        _prefab = prefab;
        increaseVersion();
    }

    iPrefabPtr iPrefabComponent::getPrefab() const
    {
        return _prefab;
    }

    std::vector<iaString> iPrefabComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        result.push_back(iaString("Pfb: ") + _prefab->getID().toString());

        return result;
    }
}